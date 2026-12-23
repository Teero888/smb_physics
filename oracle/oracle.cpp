// Plays controller inputs on Mesen2's NES core and records the console's RAM
// at every vertical blank.
//
//   smb_oracle ROM INPUT.inp OUTPUT.trace [--offset N] [--ram FILE] [--frames N]
//   [--reads FILE] [--video FILE]
//
// The formats are described in README.md.
#include "pch.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#define private public // the alignment is not to be had otherwise
#include "NES/NesCpu.h"
#include "NES/NesMemoryManager.h"
#undef private
#include "NES/APU/NesApu.h"
#include "NES/BaseNesPpu.h"
#include "NES/Input/NesController.h"
#include "NES/NesConsole.h"
#include "NES/NesControlManager.h"
#include "NES/NesTypes.h"
#include "Shared/BaseControlManager.h"
#include "Shared/EmuSettings.h"
#include "Shared/Emulator.h"
#include "Shared/Interfaces/IInputProvider.h"
#include "Shared/Interfaces/INotificationListener.h"
#include "Shared/KeyManager.h"
#include "Shared/MemoryType.h"
#include "Shared/NotificationManager.h"
#include "Shared/SystemActionManager.h"
#include "Utilities/FolderUtilities.h"
#include "Utilities/VirtualFile.h"

namespace {

constexpr size_t kRam = 0x800;

struct Frame {
  uint8_t command, pad[2];
};

struct Recorder : IInputProvider, INotificationListener, INesMemoryHandler {
  Emulator *emu = nullptr;
  FILE *out = nullptr;
  std::vector<Frame> frames;
  long offset = 0; // movie frame of the first vertical blank
  long poll = -1;  // vertical blanks seen so far, minus one
  long polls = 0;  // how many to record
  uint8_t power_on[kRam] = {}, last[kRam] = {};
  uint64_t last_cycle = 0;
  uint32_t last_lag = 0;
  long lags = 0, busy = 0, victories = 0;
  uint8_t last_mode = 0;
  int best = 0;

  // A movie with one input for each time the pads are taken, not for each frame
  bool latches = false, strobe = false;
  int alignment = 0;
  std::vector<uint8_t> pads, taken;
  size_t next = 0;
  BaseControlDevice *device = nullptr;
  NesControlManager *control = nullptr;

  // What every read of a register gave, for finding out why traces differ
  FILE *reads = nullptr;
  NesConsole *console = nullptr;

  // Digests of what is drawn and heard, for each frame
  FILE *video = nullptr;
  INesMemoryHandler *sound[0x18] = {};
  uint32_t heard = kSeed;
  uint16_t heard_count = 0;
  uint32_t seen = 0;
  static constexpr uint32_t kSeed = 2166136261u;
  static uint32_t digest(uint32_t hash, const void *data, size_t size) {
    for (size_t i = 0; i < size; i++) hash = (hash ^ ((const uint8_t *)data)[i]) * 16777619u;
    return hash;
  }
  void hear(uint16_t address, uint8_t value) {
    uint32_t cycle = (uint32_t)console->GetCpu()->GetCycleCount();
    uint8_t bytes[6] = {(uint8_t)cycle, (uint8_t)(cycle >> 8), (uint8_t)(cycle >> 16), (uint8_t)(cycle >> 24), (uint8_t)address, value};
    heard = digest(heard, bytes, 6), heard_count++;
  }
  void record_video(const NesPpuState &p) {
    uint8_t row[24];
    uint32_t hashes[4] = {digest(kSeed, emu->GetMemory(MemoryType::NesNametableRam).Memory, 0x800),
                          digest(kSeed, emu->GetMemory(MemoryType::NesPaletteRam).Memory, 0x20),
                          digest(kSeed, emu->GetMemory(MemoryType::NesSpriteRam).Memory, 0x100), heard};
    memcpy(row, hashes, 16);
    uint16_t t = p.TmpVideoRamAddr;
    memcpy(row + 16, &t, 2);
    row[18] = (uint8_t)(p.ScrollX | p.Control.BackgroundPatternAddr >> 12 << 3 | p.Control.SpritePatternAddr >> 12 << 4 |
                        p.Control.LargeSprites << 5 | p.Mask.BackgroundEnabled << 6 | p.Mask.SpritesEnabled << 7);
    row[19] = (uint8_t)heard_count;
    memcpy(row + 20, &seen, 4);
    fwrite(row, 1, sizeof row, video);
    heard = kSeed, heard_count = 0;
  }

  void GetMemoryRanges(MemoryRanges &) override {}
  uint8_t ReadRam(uint16_t address) override {
    NesPpuState ppu = {};
    if (reads) console->GetPpu()->GetState(ppu);
    uint8_t value = address < 0x4000    ? ((INesMemoryHandler *)console->GetPpu())->ReadRam(address)
                    : address == 0x4015 ? console->GetApu()->ReadRam(address)
                                        : control->ReadRam(address);
    if (reads) fprintf(reads, "%llu %04x %02x v %04x t %04x sprite %02x hit %d overflow %d at %04x buffer %02x\n",
                       (unsigned long long)console->GetCpu()->GetCycleCount(), address, value, ppu.VideoRamAddr, ppu.TmpVideoRamAddr,
                       ppu.SpriteRamAddr, ppu.StatusFlags.Sprite0Hit, ppu.StatusFlags.SpriteOverflow, ppu.BusAddress & 0x3fff, ppu.MemoryReadBuffer);
    return value;
  }
  void WriteRam(uint16_t address, uint8_t value) override {
    if (address != 0x4016) {
      hear(address, value);
      return sound[address & 0x1f]->WriteRam(address, value);
    }
    bool high = value & 1;
    if (high && !strobe && device) hold(device, next < pads.size() ? pads[next] : 0);
    if (!high && strobe) taken.push_back(next < pads.size() ? pads[next] : 0), next++;
    strobe = high;
    control->WriteRam(address, value);
  }

  std::mutex mutex;
  std::condition_variable wake;
  bool done = false;

  void ProcessNotification(ConsoleNotificationType type, void *data) override {
    if (type == ConsoleNotificationType::PpuFrameDone && video) seen = digest(kSeed, data, 256 * 240 * 2);
    // The console is new after a load or a power cycle, and has not run yet.
    if (type != ConsoleNotificationType::GameLoaded) return;
    emu->RegisterInputProvider(this);
    memcpy(emu->GetMemory(MemoryType::NesInternalRam).Memory, power_on, kRam);
    console = (NesConsole *)emu->GetConsoleUnsafe();
    console->GetCpu()->_masterClock += 4 * alignment;
    control = (NesControlManager *)console->GetControlManager();
    if (video) {
      for (int address = 0x4000; address < 0x4018; address++) {
        if (address == 0x4014 || address == 0x4016) continue;
        sound[address & 0x1f] = console->GetMemoryManager()->_ramWriteHandlers[address];
        console->GetMemoryManager()->_ramWriteHandlers[address] = this;
      }
      heard = kSeed, heard_count = 0;
    }
    if (reads) {
      for (int address = 0x2000; address < 0x4000; address++) console->GetMemoryManager()->RegisterReadHandler(this, address, address);
      console->GetMemoryManager()->RegisterReadHandler(this, 0x4015, 0x4017);
    }
    if (latches) {
      console->GetMemoryManager()->RegisterWriteHandler(this, 0x4016, 0x4016);
    }
  }

  Frame at(long index) const {
    index += offset;
    return index >= 0 && index < (long)frames.size() ? frames[index] : Frame{};
  }

  void record(const NesState &state) {
    const uint8_t *ram = (const uint8_t *)emu->GetMemory(MemoryType::NesInternalRam).Memory;
    uint8_t buffer[16 + kRam * 3];
    uint16_t changes = 0;
    uint8_t *p = buffer + 16;
    for (size_t i = 0; i < kRam; i++) {
      if (ram[i] == last[i]) continue;
      p[0] = (uint8_t)i, p[1] = (uint8_t)(i >> 8), p[2] = ram[i];
      p += 3, changes++;
    }
    memcpy(last, ram, kRam);
    uint32_t lag = emu->GetLagCounter();
    uint8_t flags = lag != last_lag;
    last_lag = lag;
    uint32_t cycles = (uint32_t)(state.Cpu.CycleCount - last_cycle);
    last_cycle = state.Cpu.CycleCount;
    Frame input = at(poll);
    uint16_t pc = state.Cpu.PC;
    // The endless loop the console waits in between two frames.
    if (pc < 0x8057 || pc > 0x805a) flags |= 2, busy++;
    lags += flags & 1;
    memcpy(buffer, &cycles, 4);
    memcpy(buffer + 4, &pc, 2);
    buffer[6] = flags, buffer[7] = state.Cpu.SP;
    buffer[8] = input.command, buffer[9] = input.pad[0], buffer[10] = input.pad[1], buffer[11] = 0;
    memcpy(buffer + 12, &changes, 2);
    uint16_t count = (uint16_t)taken.size();
    memcpy(buffer + 14, &count, 2);
    fwrite(buffer, 1, p - buffer, out);
    fwrite(taken.data(), 1, count, out);
    taken.clear();
    if (video) record_video(state.Ppu);

    uint8_t mode = ram[0x770];
    if (mode == 2 && last_mode != 2) victories++;
    last_mode = mode;
    if (mode == 1) best = std::max(best, ram[0x75f] * 4 + ram[0x75c]);
  }

  bool SetInput(BaseControlDevice *device) override {
    NesState state;
    if (device->GetPort() == BaseControlDevice::ConsoleInputPort) {
      emu->GetConsoleUnsafe()->GetConsoleState((BaseState &)state, ConsoleType::Nes);
      if (state.Ppu.Scanline != 241) return false; // a load's or a reset's own update
      if (poll + 1 >= polls) {
        std::lock_guard<std::mutex> lock(mutex);
        done = true;
        wake.notify_all();
        return false;
      }
      poll++;
      record(state);
      // Mesen acts on these when this frame ends.
      uint8_t command = at(poll).command;
      if (command & 1) device->SetBit(SystemActionManager::ResetButton);
      if (command & 2) device->SetBit(SystemActionManager::PowerButton);
      return true;
    }
    if (device->GetPort() > 1) return false;
    uint8_t pad = at(poll).pad[device->GetPort()];
    if (latches) {
      if (device->GetPort()) return true;
      this->device = device;
      pad = next < pads.size() ? pads[next] : 0;
    }
    hold(device, pad);
    return true;
  }

  static void hold(BaseControlDevice *device, uint8_t pad) {
    using B = NesController::Buttons;
    static const uint8_t buttons[8] = {B::Right, B::Left, B::Down, B::Up, B::Start, B::Select, B::B, B::A};
    for (int i = 0; i < 8; i++) device->SetBitValue(buttons[i], pad >> i & 1);
  }
};

std::vector<uint8_t> read_file(const char *path) {
  std::vector<uint8_t> data;
  FILE *f = fopen(path, "rb");
  if (!f) return data;
  uint8_t chunk[65536];
  for (size_t n; (n = fread(chunk, 1, sizeof chunk, f)) > 0;) data.insert(data.end(), chunk, chunk + n);
  fclose(f);
  return data;
}

} // namespace

int main(int argc, char **argv) {
  if (argc < 4) return fprintf(stderr, "usage: smb_oracle ROM INPUT.inp OUTPUT.trace [--offset N] [--ram FILE] [--frames N]\n"), 2;
  auto recorder = std::make_shared<Recorder>();
  long limit = -1;
  for (int i = 4; i + 1 < argc; i += 2) {
    if (!strcmp(argv[i], "--offset")) recorder->offset = atol(argv[i + 1]);
    else if (!strcmp(argv[i], "--frames")) limit = atol(argv[i + 1]);
    else if (!strcmp(argv[i], "--video")) recorder->video = fopen(argv[i + 1], "wb");
    else if (!strcmp(argv[i], "--reads")) recorder->reads = fopen(argv[i + 1], "w");
    else if (!strcmp(argv[i], "--ram")) {
      std::vector<uint8_t> ram = read_file(argv[i + 1]);
      if (ram.size() != kRam) return fprintf(stderr, "%s: not 2048 bytes\n", argv[i + 1]), 1;
      memcpy(recorder->power_on, ram.data(), kRam);
    }
    else return fprintf(stderr, "unknown option %s\n", argv[i]), 2;
  }

  std::vector<uint8_t> input = read_file(argv[2]);
  if (input.size() >= 9 && !memcmp(input.data(), "SMBL", 4)) {
    recorder->latches = true;
    recorder->alignment = input[8];
    recorder->pads.assign(input.begin() + 9, input.end());
    if (limit < 0) return fprintf(stderr, "%s: needs --frames\n", argv[2]), 2;
  } else if (input.size() < 8 || memcmp(input.data(), "SMBI", 4)) return fprintf(stderr, "%s: not an input file\n", argv[2]), 1;
  uint32_t count;
  memcpy(&count, input.data() + 4, 4);
  if (recorder->latches) count = 0;
  if (input.size() < 8 + (size_t)count * 3) return fprintf(stderr, "%s: cut short\n", argv[2]), 1;
  for (uint32_t i = 0; i < count; i++) {
    const uint8_t *f = &input[8 + i * 3];
    recorder->frames.push_back({f[0], {f[1], f[2]}});
  }
  recorder->polls = std::max(0L, (long)count - recorder->offset);
  if (recorder->latches) recorder->polls = limit;
  else if (limit >= 0) recorder->polls = std::min(recorder->polls, limit);

  recorder->out = fopen(argv[3], "wb");
  if (!recorder->out) return perror(argv[3]), 1;
  uint32_t polls = (uint32_t)recorder->polls;
  memcpy(recorder->last, recorder->power_on, kRam);
  uint8_t header[12] = {'S', 'M', 'B', 'T', (uint8_t)(recorder->latches ? 2 : 1), (uint8_t)recorder->alignment};
  memcpy(header + 8, &polls, 4);
  fwrite(header, 1, sizeof header, recorder->out);
  fwrite(recorder->power_on, 1, kRam, recorder->out);

  char home[] = "/tmp/smb_oracle.XXXXXX";
  if (!mkdtemp(home)) return perror("mkdtemp"), 1;
  FolderUtilities::SetHomeFolder(home);

  auto emu = std::make_unique<Emulator>();
  recorder->emu = emu.get();
  emu->Initialize(false);
  KeyManager::SetSettings(emu->GetSettings());
  EmulationConfig speed = {};
  speed.EmulationSpeed = 0;
  emu->GetSettings()->SetEmulationConfig(speed);
  PreferencesConfig preferences = {};
  preferences.RewindBufferSize = 0; // its snapshots, twice a second, shift samples by a cycle
  emu->GetSettings()->SetPreferences(preferences);
  NesConfig nes = {};
  nes.Port1.Type = nes.Port2.Type = ControllerType::NesController;
  nes.AutoConfigureInput = false;
  nes.EnableHdPacks = false;
  nes.DisableGameDatabase = true;
  nes.AllowInvalidInput = true;
  nes.Region = ConsoleRegion::Ntsc;
  nes.RamPowerOnState = RamState::AllZeros;
  emu->GetSettings()->SetNesConfig(nes);
  emu->GetNotificationManager()->RegisterNotificationListener(recorder);

  auto start = std::chrono::steady_clock::now();
  // Old headers cannot tell what memory a cartridge has, and Mesen assumes some
  // at 0x6000. This one has none: say so in a new header.
  std::vector<uint8_t> rom = read_file(argv[1]);
  if (rom.size() > 0xa000) rom.erase(rom.begin(), rom.end() - 0xa000);
  const uint8_t cartridge[16] = {'N', 'E', 'S', 0x1a, 2, 1, 1, 8};
  rom.insert(rom.begin(), cartridge, cartridge + 16);
  if (!emu->LoadRom(VirtualFile(rom.data(), rom.size(), "smb.nes"), VirtualFile())) return fprintf(stderr, "%s: cannot load\n", argv[1]), 1;
  {
    std::unique_lock<std::mutex> lock(recorder->mutex);
    recorder->wake.wait(lock, [&] { return recorder->done; });
  }
  double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
  emu->Stop(false, true, false);
  fclose(recorder->out);
  if (recorder->reads) fclose(recorder->reads);
  if (recorder->video) fclose(recorder->video);
  printf("frames %ld lag %ld busy %ld victories %ld best %d-%d fps %.0f\n", recorder->poll + 1, recorder->lags, recorder->busy,
         recorder->victories, recorder->best / 4 + 1, recorder->best % 4 + 1, (recorder->poll + 1) / seconds);
  fflush(stdout);
  std::error_code ignored;
  std::filesystem::remove_all(home, ignored);
  _Exit(0); // the emulator's worker threads have nothing left to do
}
