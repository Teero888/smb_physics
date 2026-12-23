/* Runs recorded movies and compares every tick with what the emulator recorded.
   --console: the console instead of the backend. --any: the same, with a test
   cartridge (oracle/hardware.py). --video: also what smb_oracle --video wrote
   for the trace, background, sprites, colors, picture and sound.

     smb_check_trace [--console | --any] [--video FILE] ROM TRACE... */
#define _POSIX_C_SOURCE 199309L
#include "../src/common/console.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static uint8_t *read_file(const char *path, size_t *size) {
  FILE *f = fopen(path, "rb");
  if (!f) return perror(path), NULL;
  fseek(f, 0, SEEK_END);
  *size = (size_t)ftell(f);
  rewind(f);
  uint8_t *data = malloc(*size ? *size : 1);
  if (fread(data, 1, *size, f) != *size) *size = 0;
  fclose(f);
  return data;
}

static bool use_console, use_any;
extern long smb_stats[2]; /* frames the backend ran, and gave to the console */

/* The digests smb_oracle --video writes. */
static uint32_t digest(uint32_t hash, const void *data, size_t size) {
  for (size_t i = 0; i < size; i++) hash = (hash ^ ((const uint8_t *)data)[i]) * 16777619u;
  return hash;
}
static const char *compare_video(const smb_world *w, const smb_sound *sound, uint32_t start, const smb_picture *picture, const uint8_t *row) {
  uint32_t expected[4], seen, seed = 2166136261u, heard = seed;
  uint16_t t;
  memcpy(expected, row, 16), memcpy(&t, row + 16, 2), memcpy(&seen, row + 20, 4);
  for (int i = 0; i < sound->count; i++) {
    uint32_t cycle = start + sound->writes[i].cycle;
    uint8_t bytes[6] = {(uint8_t)cycle, (uint8_t)(cycle >> 8), (uint8_t)(cycle >> 16), (uint8_t)(cycle >> 24), sound->writes[i].reg, sound->writes[i].value};
    heard = digest(heard, bytes, 6);
  }
  uint8_t flags = (uint8_t)(w->fine_x | (w->control >> 4 & 1) << 3 | (w->control >> 3 & 1) << 4 | (w->control & 0x20) | (w->mask & 0x18) << 3);
  if (expected[0] != digest(seed, w->vram, 0x800)) return "the background";
  uint8_t colors[0x20];
  for (int i = 0; i < 0x20; i++) colors[i] = w->palette[i & 3 ? i : i & 0xf];
  if (expected[1] != digest(seed, colors, 0x20)) return "the palette";
  if (expected[2] != digest(seed, w->oam, 0x100)) return "the sprites";
  if (t != w->t) return "the scroll position";
  if (row[18] != flags) return "how it is drawn";
  if (row[19] != (uint8_t)sound->count) return "how much sound";
  if (seen != digest(seed, picture->dots, sizeof picture->dots)) return "the picture";
  if (expected[3] != heard) return "the sound";
  return NULL;
}
static const char *video_path;

static int check(const smb_rom *rom, const char *path) {
  size_t size;
  uint8_t *trace = read_file(path, &size);
  if (!trace) return 1;
  if (size < 12 + 0x800 || memcmp(trace, "SMBT", 4) || trace[4] < 1 || trace[4] > 2) return printf("%s: not a trace\n", path), 1;
  const uint8_t *p = trace + 12, *end = trace + size;
  static uint8_t expected[0x800], actual[0x800];
  memcpy(expected, p, 0x800);
  static smb_world console;
  /* Version 2: the pads may be read any number of times a tick. */
  bool full = trace[4] == 2;
  static smb_input inputs[0x10000];
  smb_world_init_aligned(&console, rom, p, trace[5]);
  p += 0x800;
  long tick = 0, bad = 0;
  size_t video_size = 0;
  uint8_t *video = video_path ? read_file(video_path, &video_size) : NULL;
  static smb_world loud;
  static smb_sound sound;
  static smb_picture picture;
  loud = console;
  sound.count = 0;
  uint32_t loud_start = 0;
  bool restarted = true; /* what was heard and seen while starting is not known */
  uint32_t cycles = 0;
  for (; end - p >= 16; tick++) {
    uint32_t delta;
    uint16_t pc, changes;
    memcpy(&delta, p, 4), memcpy(&pc, p + 4, 2), memcpy(&changes, p + 12, 2);
    uint8_t sp = p[7], pad1 = p[9], pad2 = p[10], command = p[8];
    uint16_t taken;
    memcpy(&taken, p + 14, 2);
    if (end - p < 16 + changes * 3 + taken) break;
    p += 16;
    for (int i = 0; i < changes; i++, p += 3) expected[p[0] | p[1] << 8] = p[2];
    p += taken; /* they are the last tick's */
    cycles += delta;
    smb_world_ram_at_tick(&console, actual);
    if (memcmp(expected, actual, 0x800)) {
      printf("%s: tick %ld: RAM differs (emulator pc %04x sp %02x, console pc %04x sp %02x cycles %d):", path, tick, pc, sp,
             console.pc, console.sp, (int32_t)((uint32_t)console.cycles - cycles));
      for (int i = 0, n = 0; i < 0x800 && n < 12; i++)
        if (expected[i] != actual[i]) printf(" %04x:%02x/%02x", i, expected[i], actual[i]), n++;
      printf("\n");
      bad = 1;
      break;
    }
    /* The tick ends within an instruction; the console finishes it, and enters
       the interrupt that comes with it. Sprites being copied take longer. */
    if ((uint32_t)console.cycles - cycles + (console.held ? 600 : 0) > (use_any ? 1200 : 16)) {
      printf("%s: tick %ld: %d cycles apart (emulator pc %04x, console pc %04x)\n", path, tick,
             (int32_t)((uint32_t)console.cycles - cycles), pc, console.pc);
      bad = 1;
      break;
    }
    smb_input input = {{pad1, pad2}, command == 1};
    if (video && (size_t)tick * 24 + 24 <= video_size) {
      if (restarted) {
        sound.count = video[tick * 24 + 19];
        memset(sound.writes, 0, sizeof sound.writes);
      }
      static smb_world settled;
      settled = console;
      smb_console_catch_up(&settled, rom);
      const char *what = compare_video(&settled, &sound, loud_start, &picture, video + tick * 24);
      if (what && !(restarted && (!strcmp(what, "the sound") || !strcmp(what, "the picture")))) {
        printf("%s: tick %ld: %s differs\n", path, tick, what);
        bad = 1;
        break;
      }
      loud_start = (uint32_t)loud.cycles;
      smb_world_tick_full(&loud, rom, &input, 1, &sound, &picture);
      restarted = input.reset || command & 2;
    }
    if (full) {
      if (end - p < 16) break;
      memcpy(&changes, p + 12, 2), memcpy(&taken, p + 14, 2);
      if (end - p < 16 + changes * 3 + taken) break;
      for (int i = 0; i < taken; i++) inputs[i].pad[0] = p[16 + changes * 3 + i];
      int used = smb_world_tick_full(&console, rom, inputs, taken ? taken : 1, NULL, NULL);
      if (used != taken) {
        printf("%s: tick %ld: takes the pads %d times, not %d\n", path, tick, used, taken);
        bad = 1;
        break;
      }
    } else if (use_console) smb_console_tick(&console, rom, input);
    else smb_world_tick(&console, rom, input);
    if (command & 2) smb_world_init(&console, rom, trace + 12), loud = console;
  }
  if (!bad) printf("%s: %ld ticks match", path, tick);
  if (!use_console) printf(" (%ld frames, %ld by the console)", smb_stats[0], smb_stats[1]);
  smb_stats[0] = smb_stats[1] = 0;
  printf("\n");
  free(trace);
  free(video);
  return (int)bad;
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "--console")) use_console = true, argv++, argc--;
  if (argc > 1 && !strcmp(argv[1], "--any")) use_console = use_any = true, argv++, argc--;
  if (argc > 2 && !strcmp(argv[1], "--video")) video_path = argv[2], argv += 2, argc -= 2;
  if (argc < 3) return fprintf(stderr, "usage: smb_check_trace [--console | --any] [--video FILE] ROM TRACE...\n"), 2;
  size_t size;
  uint8_t *file = read_file(argv[1], &size);
  static smb_rom rom;
  if (file && use_any && size == 16 + sizeof rom.prg + sizeof rom.chr) {
    memcpy(rom.prg, file + 16, sizeof rom.prg);
    memcpy(rom.chr, file + 16 + sizeof rom.prg, sizeof rom.chr);
  } else if (!file || !smb_rom_load(&rom, file, size)) return fprintf(stderr, "%s: not the ROM\n", argv[1]), 1;
  free(file);
  int bad = 0;
  struct timespec a, b;
  clock_gettime(CLOCK_MONOTONIC, &a);
  for (int i = 2; i < argc; i++) bad += check(&rom, argv[i]);
  clock_gettime(CLOCK_MONOTONIC, &b);
  printf("%d of %d differ, %.2f s\n", bad, argc - 2, (double)(b.tv_sec - a.tv_sec) + (double)(b.tv_nsec - a.tv_nsec) / 1e9);
  return bad != 0;
}
