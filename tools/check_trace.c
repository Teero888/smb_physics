/* Runs the console on a recorded movie and compares every tick with what the
   emulator recorded.

     smb_check_trace ROM TRACE... */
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

static int check(const smb_rom *rom, const char *path) {
  size_t size;
  uint8_t *trace = read_file(path, &size);
  if (!trace) return 1;
  if (size < 12 + 0x800 || memcmp(trace, "SMBT\1", 5)) return printf("%s: not a trace\n", path), 1;
  const uint8_t *p = trace + 12, *end = trace + size;
  static uint8_t expected[0x800], actual[0x800];
  memcpy(expected, p, 0x800);
  static smb_console console;
  console.snapshot = actual;
  smb_console_init(&console, rom, p);
  p += 0x800;
  long tick = 0, bad = 0;
  uint32_t cycles = 0;
  for (; end - p >= 16; tick++) {
    uint32_t delta;
    uint16_t pc, changes;
    memcpy(&delta, p, 4), memcpy(&pc, p + 4, 2), memcpy(&changes, p + 12, 2);
    uint8_t sp = p[7], pad1 = p[9], pad2 = p[10], command = p[8];
    if (end - p < 16 + changes * 3) break;
    p += 16;
    for (int i = 0; i < changes; i++, p += 3) expected[p[0] | p[1] << 8] = p[2];
    cycles += delta;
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
       the interrupt that comes with it. */
    if ((uint32_t)console.cycles - cycles > 16) {
      printf("%s: tick %ld: %d cycles apart (emulator pc %04x, console pc %04x)\n", path, tick,
             (int32_t)((uint32_t)console.cycles - cycles), pc, console.pc);
      bad = 1;
      break;
    }
    if (command == 1) smb_console_tick_reset(&console, rom, pad1, pad2);
    else smb_console_tick(&console, rom, pad1, pad2);
    if (command & 2) smb_console_init(&console, rom, trace + 12);
  }
  if (!bad) printf("%s: %ld ticks match", path, tick);
  if (console.missing) printf("%s: missing %x", bad ? path : "", console.missing);
  printf("\n");
  free(trace);
  return (int)bad;
}

int main(int argc, char **argv) {
  if (argc < 3) return fprintf(stderr, "usage: smb_check_trace ROM TRACE...\n"), 2;
  size_t size;
  uint8_t *file = read_file(argv[1], &size);
  static smb_rom rom;
  if (!file || size != 16 + sizeof rom) return fprintf(stderr, "%s: not the ROM\n", argv[1]), 1;
  memcpy(&rom, file + 16, sizeof rom);
  free(file);
  int bad = 0;
  struct timespec a, b;
  clock_gettime(CLOCK_MONOTONIC, &a);
  for (int i = 2; i < argc; i++) bad += check(&rom, argv[i]);
  clock_gettime(CLOCK_MONOTONIC, &b);
  printf("%d of %d differ, %.2f s\n", bad, argc - 2, (double)(b.tv_sec - a.tv_sec) + (double)(b.tv_nsec - a.tv_nsec) / 1e9);
  return bad != 0;
}
