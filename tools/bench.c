/* How fast the backend plays a movie, and copies worlds.

     smb_bench ROM TRACE [ROUNDS [FROM TO]] */
#define _POSIX_C_SOURCE 199309L
#include "smb_physics/smb_physics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern long smb_stats[2]; /* frames the backend ran, and gave to the console */

static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

int main(int argc, char **argv) {
  if (argc < 3) return fprintf(stderr, "usage: smb_bench ROM TRACE [ROUNDS [FROM TO]]\n"), 2;
  static uint8_t file[0x10000], head[12 + 0x800];
  static smb_rom rom;
  FILE *f = fopen(argv[1], "rb");
  if (!f || !smb_rom_load(&rom, file, fread(file, 1, sizeof file, f))) return fprintf(stderr, "%s: not the ROM\n", argv[1]), 1;
  fclose(f);
  f = fopen(argv[2], "rb");
  if (!f || fread(head, 1, sizeof head, f) != sizeof head) return perror(argv[2]), 1;
  smb_input *inputs = NULL;
  int ticks = 0, room = 0, rounds = argc > 3 ? atoi(argv[3]) : 5;
  for (uint8_t p[16]; fread(p, 1, 16, f) == 16;) {
    if (ticks == room) inputs = realloc(inputs, sizeof *inputs * (size_t)(room = room * 2 + 4096));
    inputs[ticks++] = (smb_input){{p[9], p[10]}, p[8] == 1};
    fseek(f, (p[12] | p[13] << 8) * 3, SEEK_CUR);
  }
  fclose(f);
  static smb_world start, w, ring[64];
  smb_world_init(&start, &rom, head + 12);
  int from = argc > 5 ? atoi(argv[4]) : 0, to = argc > 5 ? atoi(argv[5]) : ticks;
  if (from < 0 || to > ticks || from >= to) return fprintf(stderr, "the movie has %d ticks\n", ticks), 2;
  for (int i = 0; i < from; i++) smb_world_tick(&start, &rom, inputs[i]);
  inputs += from;
  ticks = to - from;
  double best = 1e9, best_copying = 1e9;
  smb_stats[1] = 0;
  for (int r = 0; r < rounds; r++) {
    w = start;
    double a = now();
    for (int i = 0; i < ticks; i++) smb_world_tick(&w, &rom, inputs[i]);
    double b = now();
    ring[0] = start;
    for (int i = 0; i < ticks; i++) {
      ring[(i + 1) & 63] = ring[i & 63];
      smb_world_tick(&ring[(i + 1) & 63], &rom, inputs[i]);
    }
    double c = now();
    if (memcmp(w.ram, ring[ticks & 63].ram, sizeof w.ram)) return printf("the two runs differ\n"), 1;
    if (b - a < best) best = b - a;
    if (c - b < best_copying) best_copying = c - b;
  }
  printf("%s: %d ticks, %.0f ns a tick (%.0f k/s), %.0f ns with a copy (%.0f k/s); %ld by the console, a world has %zu bytes\n", smb_backend(), ticks,
         best / ticks * 1e9, ticks / best / 1e3, best_copying / ticks * 1e9, ticks / best_copying / 1e3, smb_stats[1] / rounds / 2, sizeof w);
  return 0;
}
