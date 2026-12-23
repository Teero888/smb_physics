// Plays a movie on FCEUX's core, without a window. Writes RAM (0x800 bytes) at
// power-on, then for each frame a byte (1 if the pads were not read) and RAM,
// for smb_follow.
//
//   smb_fceux ROM MOVIE.inp [--new-ppu] [--ram N] > FRAMES
//
// Built against a checkout of FCEUX; see oracle/README.md.
#include "types.h"
#include "git.h"
#include "file.h"
#include "driver.h"
#include "emufile.h"
#include "fceu.h"
#include "input.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

extern int RAMInitOption;
extern uint8 *RAM;

// What FCEUX expects of its windows.
FILE *FCEUD_UTF8fopen(const char *name, const char *mode) { return fopen(name, mode); }
EMUFILE_FILE *FCEUD_UTF8_fstream(const char *name, const char *mode) { return new EMUFILE_FILE(name, mode); }
FCEUFILE *FCEUD_OpenArchiveIndex(ArchiveScanRecord &, std::string &, int) { return nullptr; }
FCEUFILE *FCEUD_OpenArchiveIndex(ArchiveScanRecord &, std::string &, int, int *) { return nullptr; }
FCEUFILE *FCEUD_OpenArchive(ArchiveScanRecord &, std::string &, std::string *) { return nullptr; }
FCEUFILE *FCEUD_OpenArchive(ArchiveScanRecord &, std::string &, std::string *, int *) { return nullptr; }
ArchiveScanRecord FCEUD_ScanArchive(std::string) { return ArchiveScanRecord(); }
const char *FCEUD_GetCompilerString() { return ""; }
void FCEUD_PrintError(const char *text) { fprintf(stderr, "%s\n", text); }
void FCEUD_Message(const char *) {}
void FCEUD_SetPalette(uint8, uint8, uint8, uint8) {}
void FCEUD_GetPalette(uint8, uint8 *r, uint8 *g, uint8 *b) { *r = *g = *b = 0; }
int FCEUD_SendData(void *, uint32) { return 0; }
int FCEUD_RecvData(void *, uint32) { return 0; }
void FCEUD_NetworkClose() {}
void FCEUD_NetplayText(uint8 *) {}
void FCEUD_SoundToggle() {}
void FCEUD_SoundVolumeAdjust(int) {}
void FCEUD_SaveStateAs() {}
void FCEUD_LoadStateFrom() {}
void FCEUD_SetInput(bool, bool, ESI, ESI, ESIFC) {}
void FCEUD_MovieRecordTo() {}
void FCEUD_MovieReplayFrom() {}
void FCEUD_LuaRunFrom() {}
void FCEUD_AviRecordTo() {}
void FCEUD_AviStop() {}
void FCEUD_SetEmulationSpeed(int) {}
void FCEUD_TurboOn() {}
void FCEUD_TurboOff() {}
void FCEUD_TurboToggle() {}
int FCEUD_ShowStatusIcon() { return 0; }
void FCEUD_ToggleStatusIcon() {}
void FCEUD_HideMenuToggle() {}
void FCEUD_CmdOpen() {}
void FCEUD_DebugBreakpoint(int) {}
void FCEUD_TraceInstruction(uint8 *, int) {}
void FCEUD_FlushTrace() {}
void FCEUD_UpdateNTView(int, bool) {}
void FCEUD_UpdatePPUView(int, int) {}
bool FCEUD_PauseAfterPlayback() { return false; }
bool FCEUD_ShouldDrawInputAids() { return false; }
void FCEUD_VideoChanged() {}
void FCEUD_OnCloseGame() {}
void FCEUI_AviVideoUpdate(const unsigned char *) {}
bool FCEUI_AviIsRecording() { return false; }
bool FCEUI_AviEnableHUDrecording() { return false; }
bool FCEUI_AviDisableMovieMessages() { return true; }
void FCEUI_UseInputPreset(int) {}
void GetMouseData(uint32 (&)[3]) {}
unsigned int *GetKeyboard() { return nullptr; }
uint64 FCEUD_GetTime() { return 0; }
uint64 FCEUD_GetTimeFreq() { return 1000; }
bool turbo;
int eoptions, closeFinishedMovie, pal_emulation, dendy, KillFCEUXonFrame;
bool swapDuty;
void RefreshThrottleFPS() {}

static uint32_t pads;

static uint8_t reversed(uint8_t b) {
  uint8_t r = 0;
  for (int i = 0; i < 8; i++) r |= (uint8_t)((b >> i & 1) << (7 - i));
  return r;
}

int main(int argc, char **argv) {
  if (argc < 3) return fprintf(stderr, "usage: smb_fceux ROM MOVIE.inp [--new-ppu] [--ram N] > FRAMES\n"), 2;
  for (int i = 3; i < argc; i++) {
    if (!strcmp(argv[i], "--new-ppu")) newppu = 1;
    if (!strcmp(argv[i], "--ram") && i + 1 < argc) RAMInitOption = atoi(argv[i + 1]);
  }
  FILE *f = fopen(argv[2], "rb");
  if (!f) return perror(argv[2]), 1;
  std::vector<uint8_t> movie(1 << 22);
  movie.resize(fread(movie.data(), 1, movie.size(), f));
  fclose(f);
  if (movie.size() < 8 || memcmp(movie.data(), "SMBI", 4)) return fprintf(stderr, "%s: not an input file\n", argv[2]), 1;
  uint32_t count;
  memcpy(&count, &movie[4], 4);

  if (!FCEUI_Initialize()) return 1;
  FCEUI_SetSoundVolume(0);
  FCEUI_Sound(0);
  if (!FCEUI_LoadGame(argv[1], 1, true)) return fprintf(stderr, "%s: cannot load\n", argv[1]), 1;
  FCEUI_SetInput(0, SI_GAMEPAD, &pads, 0);
  FCEUI_SetInput(1, SI_GAMEPAD, &pads, 0);
  FCEUI_PowerNES();
  fwrite(RAM, 1, 0x800, stdout);
  movie.resize(8 + count * 3 + 8 * 3); // a few more, to see a last lag frame through
  for (uint32_t i = 0; i < count + 8; i++) {
    const uint8_t *m = &movie[8 + i * 3];
    if (m[0] & 1) FCEUI_ResetNES();
    if (m[0] & 2) FCEUI_PowerNES();
    pads = reversed(m[1]) | (uint32_t)reversed(m[2]) << 8;
    uint8 *picture;
    int32 *sound, size;
    FCEUI_Emulate(&picture, &sound, &size, 0);
    putchar(lagFlag ? 1 : 0);
    if (fwrite(RAM, 1, 0x800, stdout) != 0x800) return 1;
  }
  fflush(stdout);
  _Exit(0);
}
