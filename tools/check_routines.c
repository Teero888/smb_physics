/* Checks the reference's routines one by one. While the console plays a movie,
   each routine it enters also runs as C on a copy, and both must leave the same
   RAM and registers after the same number of cycles.

     smb_check_routines ROM TRACE... */
#include "../src/reference/code.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { A = 1, X = 2, Y = 4, C = 8, Zero = 16, N = 32 };

#define DO(name, address, live, ...)                                                                                   \
  static void try_##name(G *g, u8 a, u8 x, u8 y, bool carry) {                                                         \
    (void)a, (void)x, (void)y, (void)carry;                                                                            \
    __VA_ARGS__;                                                                                                       \
  }
#include "routines.h"
#undef DO

typedef struct {
  const char *name;
  u16 pc;
  int live;
  void (*run)(G *g, u8 a, u8 x, u8 y, bool carry);
  long calls, checked, left, bad;
} routine;

static routine routines[] = {
#define DO(name, address, live, ...) {#name, address, live, try_##name, 0, 0, 0, 0},
#include "routines.h"
#undef DO
};
enum { COUNT = sizeof routines / sizeof routines[0], END = 0x8178, MAX_BAD = 3 };

static short at[0x10000];
static const smb_rom *rom;
static const char *movie;
static long tick;

static void check(routine *r, const smb_world *start) {
  bool whole = r->pc == 0x8082;
  static smb_world c, o;
  c = o = *start;
  G g = {.w = &c, .rom = rom};
  if (setjmp(g.leave)) {
    r->left++;
    return;
  }
  r->run(&g, c.a, c.x, c.y, c.p & 1);
  c.sp += whole ? 0 : 2;
  smb_console_elapse(&c, rom, g.cycles);
  if (c.polled) return;
  u8 sp = o.sp + 2;
  for (long steps = 0; whole ? o.pc != END : o.sp != sp; steps++) {
    if (o.polled || o.jammed || steps > 200000) return;
    smb_console_step(&o, rom);
  }
  r->checked++;
  bool same = !memcmp(c.ram, o.ram, sizeof c.ram) && c.cycles == o.cycles && c.dot == o.dot && !memcmp(c.vram, o.vram, sizeof c.vram) &&
              c.hit == o.hit && c.v == o.v && c.control == o.control && (!(r->live & A) || c.a == o.a) &&
              (!(r->live & X) || c.x == o.x) && (!(r->live & Y) || c.y == o.y) && (!(r->live & C) || !((c.p ^ o.p) & 1)) &&
              (!(r->live & Zero) || !((c.p ^ o.p) & 2)) && (!(r->live & N) || !((c.p ^ o.p) & 0x80));
  if (same || r->bad++ >= MAX_BAD) return;
  printf("%s tick %ld: %s (a %02x x %02x y %02x): cycles %+d", movie, tick, r->name, start->a, start->x, start->y,
         (int)(c.cycles - o.cycles));
  if (r->live & A && c.a != o.a) printf(" a %02x/%02x", c.a, o.a);
  if (r->live & X && c.x != o.x) printf(" x %02x/%02x", c.x, o.x);
  if (r->live & Y && c.y != o.y) printf(" y %02x/%02x", c.y, o.y);
  if (r->live & (C | Zero | N) && c.p != o.p) printf(" p %02x/%02x", c.p, o.p);
  for (int i = 0, n = 0; i < 0x800 && n < 10; i++)
    if (c.ram[i] != o.ram[i]) printf(" %03x:%02x/%02x", i, c.ram[i], o.ram[i]), n++;
  printf("\n");
}

int main(int argc, char **argv) {
  static smb_rom loaded;
  static uint8_t file[1 << 16];
  FILE *f = argc < 3 ? NULL : fopen(argv[1], "rb");
  if (!f || !smb_rom_load(&loaded, file, fread(file, 1, sizeof file, f))) return fprintf(stderr, "usage: smb_check_routines ROM TRACE...\n"), 2;
  fclose(f);
  rom = &loaded;
  for (int i = 0; i < COUNT; i++) at[routines[i].pc] = (short)(i + 1);
  for (int i = 2; i < argc; i++) {
    f = fopen(argv[i], "rb");
    if (!f) return perror(argv[i]), 1;
    uint8_t header[12 + 0x800], record[16];
    if (fread(header, 1, sizeof header, f) != sizeof header) return 1;
    movie = strrchr(argv[i], '/') ? strrchr(argv[i], '/') + 1 : argv[i];
    static smb_world w;
    smb_console_init(&w, rom, header + 12);
    for (tick = 0; fread(record, 1, 16, f) == 16; tick++) {
      fseek(f, 3 * (record[12] | record[13] << 8), SEEK_CUR);
      smb_input input = {{record[9], record[10]}, record[8] == 1};
      const bool *flag = smb_console_begin(&w, rom, input);
      while (!*flag) {
        if (at[w.pc] && !w.nmi_ready) {
          routine *r = &routines[at[w.pc] - 1];
          /* every call at first, then some */
          if (r->calls++ < 3000 || r->calls % 61 == 0) check(r, &w);
        }
        smb_console_step(&w, rom);
      }
      smb_console_end(&w, rom, input);
      if (record[8] & 2) smb_console_init(&w, rom, header + 12);
    }
    fclose(f);
  }
  int bad = 0, unseen = 0;
  for (int i = 0; i < COUNT; i++) {
    routine *r = &routines[i];
    if (r->bad) printf("BAD %s: %ld of %ld\n", r->name, r->bad, r->checked), bad++;
    if (!r->checked) printf("unseen %s\n", r->name), unseen++;
    if (r->left) printf("left %s: %ld of %ld\n", r->name, r->left, r->left + r->checked);
  }
  printf("%d routines, %d bad, %d unseen\n", COUNT, bad, unseen);
  return bad != 0;
}
