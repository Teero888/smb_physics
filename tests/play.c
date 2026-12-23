/* Seeded random play in a few worlds, glitch worlds among them: the backend has
   to do what the console does, and both what the emulator did.

     smb_test_play ROM
     smb_test_play --write DIR    the same play as movies for the oracle

   The hashes below stand for traces of those movies recorded on Mesen2 that
   smb_check_trace found no difference in. To renew them, do that again. */
#include "../src/common/console.h"

#include <stdio.h>
#include <string.h>

enum { TICKS = 4000 };

static const struct {
  uint8_t world;
  uint64_t hash; /* of RAM after every tick */
} kPlays[] = {
    {0, 0x1159ce0cba974f18},
    {1, 0x52ca77ea8bf605b0},
    {2, 0x846927a51b5780a7},
    {3, 0x60d044a9e13aca31},
    {4, 0xa5e4a00db5cbfaaa},
    {5, 0x8918ac204c26cb6e},
    {6, 0x4b9f3e9ad81e4fff},
    {7, 0x04e998d674c3dda6},
    {8, 0x1bfe2b27b8772dff},
    {35, 0x37f1c606e2997fb8},
    {120, 0x63c727495600b411},
    {213, 0x6df5669a4711f86e},
};
enum { PLAYS = sizeof kPlays / sizeof kPlays[0] };

static uint32_t next_random(uint32_t *state) {
  uint32_t x = *state;
  x ^= x << 13, x ^= x >> 17, x ^= x << 5;
  return *state = x;
}

/* RAM that passes for that of a console just reset: the title screen then
   offers to go on in the world with A and Start. */
static void warm_ram(uint8_t *ram, uint8_t world) {
  memset(ram, 0, 0x800);
  ram[0x7ff] = 0xa5;
  ram[0x7fd] = world;
}

static smb_input play(int tick, uint32_t *state, uint8_t *held, int *left) {
  static const uint8_t kHeld[16] = {
      SMB_RIGHT, SMB_RIGHT, SMB_RIGHT | SMB_B, SMB_RIGHT | SMB_B, SMB_RIGHT | SMB_B, SMB_RIGHT | SMB_A,
      SMB_RIGHT | SMB_A | SMB_B, SMB_RIGHT | SMB_A | SMB_B, SMB_RIGHT | SMB_A | SMB_B, SMB_LEFT, SMB_A, 0,
      SMB_DOWN, SMB_DOWN | SMB_B, SMB_LEFT | SMB_B, SMB_UP | SMB_RIGHT,
  };
  if (!*left) {
    uint32_t r = next_random(state);
    *held = kHeld[r & 15];
    *left = 2 + (int)(r >> 8) % 34;
  }
  --*left;
  bool start = tick % 500 >= 60 && tick % 500 < 64;
  return (smb_input){{start ? SMB_A | SMB_START : *held, 0}, tick % 1500 == 1499};
}

static int write_movies(const char *directory) {
  for (int i = 0; i < PLAYS; i++) {
    char path[1024];
    uint8_t ram[0x800], held = 0;
    uint32_t state = 1 + (uint32_t)i, count = TICKS + 1; /* a trace has no last tick's end */
    int left = 0;
    warm_ram(ram, kPlays[i].world);
    snprintf(path, sizeof path, "%s/t%03d.ram", directory, kPlays[i].world);
    FILE *f = fopen(path, "wb");
    if (!f) return perror(path), 1;
    fwrite(ram, 1, sizeof ram, f);
    fclose(f);
    snprintf(path, sizeof path, "%s/t%03d.inp", directory, kPlays[i].world);
    f = fopen(path, "wb");
    if (!f) return perror(path), 1;
    fwrite("SMBI", 1, 4, f);
    fwrite(&count, 4, 1, f);
    for (int tick = 0; tick <= TICKS; tick++) {
      smb_input input = play(tick, &state, &held, &left);
      uint8_t frame[3] = {input.reset, input.pad[0], input.pad[1]};
      fwrite(frame, 1, 3, f);
    }
    fclose(f);
  }
  return 0;
}

static bool same(const smb_world *a, const smb_world *b) {
  return !memcmp(a->ram, b->ram, sizeof a->ram) && !memcmp(a->oam, b->oam, sizeof a->oam) &&
         !memcmp(a->vram, b->vram, sizeof a->vram) && !memcmp(a->palette, b->palette, sizeof a->palette) &&
         a->cycles == b->cycles && a->dot == b->dot && a->pc == b->pc && a->sp == b->sp;
}

int main(int argc, char **argv) {
  if (argc == 3 && !strcmp(argv[1], "--write")) return write_movies(argv[2]);
  if (argc != 2) return fprintf(stderr, "usage: smb_test_play ROM\n"), 2;
  static uint8_t file[0x10000];
  static smb_rom rom;
  FILE *f = fopen(argv[1], "rb");
  size_t size = f ? fread(file, 1, sizeof file, f) : 0;
  if (f) fclose(f);
  if (!smb_rom_load(&rom, file, size)) return fprintf(stderr, "%s: not the ROM\n", argv[1]), 1;
  int bad = 0;
  file[size / 2] ^= 1;
  if (smb_rom_load(&(smb_rom){{0}, {0}}, file, size)) bad++, printf("takes a ROM with a wrong byte\n");

  for (int i = 0; i < PLAYS; i++) {
    static smb_world world, console, full;
    uint8_t ram[0x800], held = 0;
    uint32_t state = 1 + (uint32_t)i;
    uint64_t hash = 0xcbf29ce484222325;
    int left = 0;
    warm_ram(ram, kPlays[i].world);
    smb_world_init(&world, &rom, ram);
    smb_console_init(&console, &rom, ram);
    for (int tick = 0; tick < TICKS; tick++) {
      smb_input input = play(tick, &state, &held, &left);
      full = world;
      smb_world_tick(&world, &rom, input);
      smb_console_tick(&console, &rom, input);
      if (tick % 8 == 0) smb_world_tick_full(&full, &rom, &input, 1, NULL, NULL);
      if (!same(&world, &console) || (tick % 8 == 0 && !same(&world, &full))) {
        bad++, printf("world %d: tick %d differs from the console\n", kPlays[i].world + 1, tick);
        break;
      }
      smb_world_ram_at_tick(&world, ram);
      for (int k = 0; k < 0x800; k++) hash = (hash ^ ram[k]) * 0x100000001b3;
    }
    if (hash != kPlays[i].hash) {
      bad++, printf("world %d: {%d, 0x%016llx} is not what the emulator does\n", kPlays[i].world + 1, kPlays[i].world, (unsigned long long)hash);
    }
  }
  printf("%s: %d plays, %d problems\n", smb_backend(), PLAYS, bad);
  return bad != 0;
}
