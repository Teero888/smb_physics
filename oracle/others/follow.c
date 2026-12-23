/* Plays a movie on the library beside another emulator and names what they
   disagree on. Reads from stdin what smb_fceux and the like write: RAM at
   power-on, then per frame a byte and RAM.

     smb_follow ROM MOVIE.inp [--say] [--late-reset] < FRAMES

   --late-reset: a reset comes after the frame it is pressed in, as in BizHawk,
   and not before it, as in FCEUX.

   A frame of theirs is one of ours, except for lag: a picture the game was
   not done with in time. It can be there in one emulator and not in the other,
   and then the movie goes on a frame later there. */
#include "smb_physics/smb_physics.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { AHEAD = 12, OFFSETS = 7 };
typedef struct {
  uint8_t lag, ram[0x800];
} frame;

static smb_rom rom;
static smb_input *movie;
static uint8_t *commands;
static long length;
static frame window[AHEAD]; /* theirs, from frame 'first' on */
static long first, got;

static bool have(long k) {
  while (got <= k) {
    if (got - first == AHEAD) {
      memmove(window, window + 1, sizeof window - sizeof *window);
      first++;
    }
    frame *f = &window[got - first];
    if (fread(f, 1, sizeof *f, stdin) != sizeof *f) return false;
    got++;
  }
  return k >= first;
}
static const frame *theirs(long k) { return &window[k - first]; }

static smb_input input_at(long k) {
  smb_input none = {{0, 0}, false};
  return k >= 0 && k < length ? movie[k] : none;
}

static bool same(const smb_world *w, long k) {
  uint8_t ram[0x800];
  smb_world_ram_at_tick(w, ram);
  return !memcmp(ram, theirs(k)->ram, sizeof ram);
}

/* Turns the console on at a frame of theirs and plays until both have the same
   RAM. Returns that frame, or -1. */
static long meet(smb_world *w, const uint8_t *power_on, long from, int *offset) {
  for (long reach = from + 5; reach < from + 60; reach++) {
    if (!have(reach)) break;
    for (*offset = -3; *offset < OFFSETS - 3; ++*offset) {
      smb_world_init(w, &rom, power_on);
      for (long at = from + *offset; at <= reach; at++) smb_world_tick(w, &rom, input_at(at));
      if (w->ram[0x7ff] == 0xa5 && same(w, reach)) return reach;
    }
  }
  return -1;
}

int main(int argc, char **argv) {
  if (argc < 3) return fprintf(stderr, "usage: smb_follow ROM MOVIE.inp [--say] [--late-reset] < FRAMES\n"), 2;
  bool say = false;
  int reset_at = 1; /* ours come at the end of a tick */
  for (int i = 3; i < argc; i++) {
    if (!strcmp(argv[i], "--say")) say = true;
    if (!strcmp(argv[i], "--late-reset")) reset_at = 0;
  }
  static uint8_t file[1 << 24], power_on[0x800];
  FILE *f = fopen(argv[1], "rb");
  if (!f || !smb_rom_load(&rom, file, fread(file, 1, sizeof file, f))) return fprintf(stderr, "%s: not the ROM\n", argv[1]), 1;
  fclose(f);
  f = fopen(argv[2], "rb");
  size_t size = f ? fread(file, 1, sizeof file, f) : 0;
  if (size < 8 || memcmp(file, "SMBI", 4)) return fprintf(stderr, "%s: not an input file\n", argv[2]), 1;
  length = (long)((size - 8) / 3);
  movie = calloc((size_t)length + 1, sizeof *movie);
  commands = calloc((size_t)length + 1, 1);
  for (long i = 0; i < length; i++) {
    const uint8_t *m = file + 8 + i * 3;
    commands[i] = m[0];
    movie[i] = (smb_input){{m[1], m[2]}, false};
  }
  if (fread(power_on, 1, sizeof power_on, stdin) != sizeof power_on) return printf("%s: no frames\n", argv[2]), 1;

  /* Where the two begin. */
  static smb_world w;
  int offset = 0;
  if (!have(5)) return printf("%s: too short\n", argv[2]), 1;
  long k = meet(&w, power_on, 0, &offset);
  if (k < 0) return printf("%s: never the same at the start\n", argv[2]), 1;

  long ours_only = 0, theirs_only = 0, both = 0, ticks = 0;
  long resets = 0;
  for (k++; have(k); ) {
    long pressed = k - 1 + reset_at;
    if (pressed < length && commands[pressed] & 2) { /* off and on again */
      while (pressed + 1 < length && commands[pressed + 1] & 2) pressed++;
      int moved;
      long met = meet(&w, power_on, pressed + 1 - reset_at, &moved);
      if (met < 0) {
        printf("%s: frame %ld of %ld: differs: never the same after power; before that ", argv[2], k, length);
        break;
      }
      printf("  frame %ld: power, the same again from %ld on\n", k, met);
      k = met + 1;
      continue;
    }
    if (commands[k < length ? k : length] & 1) resets++;
    /* The shortest way to the same RAM again, frame by frame if there is one. */
    static smb_world next, tried;
    int n = 0, m = 0;
    for (int way = 2; way <= 4 * AHEAD && !n; way++)
      for (int theirs_n = 1; theirs_n < way && !n; theirs_n++) {
        int sum = way <= 2 * AHEAD ? way : way - 2 * AHEAD, ours_n = sum - theirs_n;
        if (way <= 2 * AHEAD ? ours_n != theirs_n : ours_n < 1) continue;
        if (theirs_n > AHEAD || abs(ours_n - theirs_n) > 2 || !have(k + theirs_n - 1)) continue;
        tried = w;
        for (int i = 0; i < ours_n; i++) {
          long at = k + (i < theirs_n ? i : theirs_n - 1);
          smb_input in = input_at(at);
          if (at + reset_at < length && commands[at + reset_at] & 1 && (i < theirs_n - 1 || i == ours_n - 1)) in.reset = true;
          smb_world_tick(&tried, &rom, in);
        }
        if (same(&tried, k + theirs_n - 1)) n = ours_n, m = theirs_n, next = tried;
      }
    if (!n) {
      tried = w;
      smb_world_tick(&tried, &rom, input_at(k));
      uint8_t ram[0x800];
      smb_world_ram_at_tick(&tried, ram);
      printf("%s: frame %ld of %ld: differs:", argv[2], k, length);
      int shown = 0, count = 0;
      for (int i = 0; i < 0x800; i++)
        if (ram[i] != theirs(k)->ram[i] && ++count && shown < 10) printf(" %04x:%02x/%02x", i, theirs(k)->ram[i], ram[i]), shown++;
      printf(" (%d bytes); before that ", count);
      break;
    }
    if (n > m) {
      ours_only += n - m;
      if (say) printf("  frame %ld: lag in ours only\n", k);
    } else if (m > n) {
      theirs_only += m - n;
      if (say) printf("  frame %ld: lag in theirs only\n", k);
    } else if (n > 1) both++;
    w = next;
    k += m;
    ticks += n;
  }
  bool whole = !have(k);
  if (whole) printf("%s: ", argv[2]);
  printf("%ld frames the same from %d on, %ld lag frames only ours, %ld only theirs, %ld at another moment, %ld resets\n", ticks, offset, ours_only, theirs_only, both, resets);
  return !whole;
}
