/* Finds which frame of a movie the console's first vertical blank reads, by
   trying them and keeping the one the run gets furthest with, and writes the
   movie as one input per vertical blank.

     smb_align ROM MOVIE.inp OUT.inp

   Emulators start their first frame at different points, and a movie played
   out of step falls apart within a level or two. MOVIE.ram beside the movie
   is what RAM holds at power-on. In OUT, a command (1 reset, 2 power) comes
   at the end of the tick it is on. */
#include "../src/common/console.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  uint8_t command, pad[2];
} frame;

typedef struct {
  int finished, cleared, best;
  long ticks, lag, last_progress;
} result;

static smb_rom rom;
static frame *movie;
static long movie_length;
static uint8_t power_on[0x800];
static bool has_ram;
static uint32_t missing;

/* The likeliest first: ties go to it. */
static const long kOffsets[] = {2, 3, 1, 4, 0, 5, -1};
enum { OFFSETS = sizeof kOffsets / sizeof kOffsets[0] };

static frame frame_at(long i) {
  return i >= 0 && i < movie_length ? movie[i] : (frame){0, {0, 0}};
}

/* A run under way. */
typedef struct {
  smb_console c;
  result r;
  long i; /* the movie's frame the next tick reads */
  int level, mode;
  uint8_t command;
} run;

/* Ticks that do not use up a frame of the movie. */
enum { MAX_HOLDS = 64 };
static long holds[MAX_HOLDS];
static int hold_count;

static void begin(run *s, long offset) {
  memset(s, 0, sizeof *s);
  smb_console_init(&s->c, &rom, has_ram ? power_on : NULL);
  s->i = offset, s->level = -1;
}

static void advance(run *s, long offset, bool hold, FILE *out) {
  smb_console *c = &s->c;
  result *r = &s->r;
  frame f = frame_at(s->i);
  uint8_t command = hold ? 0 : frame_at(s->i + 1).command;
  uint8_t record[3] = {command, f.pad[0], f.pad[1]};
  if (out) fwrite(record, 1, 3, out);
  if (command == 1) smb_console_tick_reset(c, &rom, f.pad[0], f.pad[1]);
  else smb_console_tick(c, &rom, f.pad[0], f.pad[1]);
  if (!c->read_pads) r->lag++;
  if (command) {
    if (command & 2) smb_console_init(c, &rom, has_ram ? power_on : NULL);
    s->i += 1 + (offset > 0 ? offset : 0);
    s->level = -1, s->mode = 0;
  } else if (!hold) {
    s->i++;
  }
  int now = c->ram[0x75f] * 4 + c->ram[0x75c];
  if (c->ram[0x770] == 1 && c->ram[0x772] == 3) {
    if (s->level >= 0 && now > s->level) r->cleared++, r->last_progress = r->ticks;
    if (now > r->best && now < 32) r->best = now;
    s->level = now;
  }
  if (c->ram[0x770] == 2 && s->mode != 2) {
    r->cleared++, r->last_progress = r->ticks;
    if (c->ram[0x75f] == 7) r->finished++;
  }
  s->mode = c->ram[0x770];
  r->ticks++;
}

static bool held(long tick) {
  for (int h = 0; h < hold_count; h++)
    if (holds[h] == tick) return true;
  return false;
}

static result finish(run *s, long offset, long limit, FILE *out) {
  while (s->i < movie_length && s->r.ticks < limit) advance(s, offset, held(s->r.ticks), out);
  missing |= s->c.missing;
  return s->r;
}

static result play(long offset, long limit, FILE *out) {
  static run s;
  begin(&s, offset);
  return finish(&s, offset, limit, out);
}

static bool better(result a, result b) {
  if ((a.finished > 0) != (b.finished > 0)) return a.finished > 0;
  if (a.cleared != b.cleared) return a.cleared > b.cleared;
  if (a.best != b.best) return a.best > b.best;
  return false;
}

/* FCEUX's default picture unit misses a lag frame the console has, on the
   title screen. Movies made on it need a frame more there: tries one at each
   lag frame before the run gets stuck, and keeps what gets it further. */
static result hold_lags(long offset, result best) {
  enum { MAX_LAGS = 512, AHEAD = 9000 };
  static run lags[MAX_LAGS], s;
  while (!best.finished && hold_count < MAX_HOLDS) {
    int count = 0, found = -1;
    begin(&s, offset);
    while (s.i < movie_length && s.r.ticks <= best.last_progress + AHEAD && count < MAX_LAGS) {
      lags[count] = s;
      long lag = s.r.lag;
      advance(&s, offset, held(s.r.ticks), NULL);
      if (s.r.lag > lag && lags[count].r.ticks > 8 && !held(lags[count].r.ticks)) count++;
    }
    long limit = best.last_progress + AHEAD;
    result top = s.r;
    for (int l = 0; l < count; l++) {
      s = lags[l];
      long tick = s.r.ticks;
      advance(&s, offset, true, NULL);
      result r = finish(&s, offset, limit, NULL);
      if (better(r, top)) top = r, found = (int)tick;
    }
    if (found < 0) break;
    holds[hold_count++] = found;
    result full = play(offset, movie_length + MAX_HOLDS, NULL);
    if (!better(full, best)) {
      hold_count--;
      break;
    }
    best = full;
  }
  return best;
}

static uint8_t *read_file(const char *path, size_t *size) {
  FILE *f = fopen(path, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END);
  *size = (size_t)ftell(f);
  rewind(f);
  uint8_t *data = malloc(*size + 1);
  if (fread(data, 1, *size, f) != *size) *size = 0;
  fclose(f);
  return data;
}

int main(int argc, char **argv) {
  if (argc != 4) return fprintf(stderr, "usage: smb_align ROM MOVIE.inp OUT.inp\n"), 2;
  size_t size;
  uint8_t *file = read_file(argv[1], &size);
  if (!file || size != 16 + sizeof rom) return fprintf(stderr, "%s: not the ROM\n", argv[1]), 1;
  memcpy(&rom, file + 16, sizeof rom);
  free(file);
  file = read_file(argv[2], &size);
  if (!file || size < 8 || memcmp(file, "SMBI", 4)) return fprintf(stderr, "%s: not a movie\n", argv[2]), 1;
  uint32_t count;
  memcpy(&count, file + 4, 4);
  movie_length = count;
  movie = (frame *)(file + 8);
  char path[4096];
  snprintf(path, sizeof path, "%.*s.ram", (int)strlen(argv[2]) - 4, argv[2]);
  uint8_t *ram = read_file(path, &size);
  if (ram && size == 0x800) memcpy(power_on, ram, 0x800), has_ram = true;

  /* A start is enough to rule most of them out. */
  result r[OFFSETS], top = {0};
  for (int o = 0; o < OFFSETS; o++) {
    r[o] = play(kOffsets[o], 12000, NULL);
    if (!o || better(r[o], top)) top = r[o];
  }
  long chosen = 0;
  int ties = 0;
  result best = {0};
  for (int o = 0; o < OFFSETS; o++) {
    if (better(top, r[o])) continue;
    result full = movie_length > 12000 ? play(kOffsets[o], movie_length < 400000 ? movie_length : 100000, NULL) : r[o];
    if (!ties || better(full, best)) best = full, chosen = kOffsets[o], ties = 0;
    if (!better(best, full)) ties++;
  }
  if (movie_length < 400000) hold_lags(chosen, best);
  FILE *out = fopen(argv[3], "wb");
  if (!out) return perror(argv[3]), 1;
  fwrite("SMBI\0\0\0\0", 1, 8, out);
  missing = 0;
  best = play(chosen, movie_length + MAX_HOLDS, out);
  uint32_t ticks = (uint32_t)best.ticks;
  fseek(out, 4, SEEK_SET);
  fwrite(&ticks, 4, 1, out);
  fclose(out);
  const char *name = strrchr(argv[2], '/');
  printf("%s\toffset %ld\tties %d\tticks %ld\tlag %ld\tcleared %d\tbest %d-%d\tfinished %d\tlast progress %ld\tmissing %x\theld",
         name ? name + 1 : argv[2], chosen, ties, best.ticks, best.lag, best.cleared, best.best / 4 + 1, best.best % 4 + 1,
         best.finished, best.last_progress, missing);
  for (int h = 0; h < hold_count; h++) printf(" %ld", holds[h]);
  printf("\n");
  return 0;
}
