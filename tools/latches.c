/* Turns a movie of BizHawk's SubNESHawk into one input for each time the game
   takes the state of the pads.

     smb_latches ROM MOVIE.inp RAM OUT.inp

   Such a movie has an input for each of those and one for the end of each
   frame, which only running it tells apart. */
#include "../src/common/console.h"

#include <stdio.h>
#include <stdlib.h>

enum {
  FIRST = 1,      /* the movie's input the first vertical blank reads */
  ALIGNMENT = 2,  /* what BizHawk's console starts with */
  FRAME_END = -6, /* how far from ours, in dots, its frames end */
};

static uint8_t *movie; /* three bytes each, the first pad in the second */
static uint32_t length, at;
static FILE *out;
static long taken;
static bool ended;

static void record(smb_world *world, uint16_t address, uint8_t value) { (void)world, (void)address, (void)value; }

static void take_pads(smb_world *world, bool now) {
  int32_t dot = world->dot - SMB_POLL_DOT;
  if (!ended && dot < 0 && dot >= FRAME_END) ended = true, at++;
  world->pad[0] = at < length ? movie[at * 3 + 1] : 0;
  world->pad[1] = 0;
  if (now) putc(world->pad[0], out), at++, taken++;
}

#define SMB_FULL
#define smb_console_init latches_init
#define smb_console_begin latches_begin
#define smb_console_end latches_end
#define smb_console_tick latches_tick
#define smb_console_catch_up latches_catch_up
#include "../src/common/console.c"

int main(int argc, char **argv) {
  if (argc != 5) return fprintf(stderr, "usage: smb_latches ROM MOVIE.inp RAM OUT.inp\n"), 2;
  static uint8_t file[0x10000], ram[0x800], head[8];
  static smb_rom rom;
  FILE *f = fopen(argv[1], "rb");
  if (!f || !smb_rom_load(&rom, file, fread(file, 1, sizeof file, f))) return fprintf(stderr, "%s: not the ROM\n", argv[1]), 1;
  fclose(f);
  f = fopen(argv[3], "rb");
  if (!f || fread(ram, 1, sizeof ram, f) != sizeof ram) return fprintf(stderr, "%s: not 2048 bytes\n", argv[3]), 1;
  fclose(f);
  f = fopen(argv[2], "rb");
  if (!f || fread(head, 1, 8, f) != 8 || memcmp(head, "SMBI", 4)) return fprintf(stderr, "%s: not a movie\n", argv[2]), 1;
  memcpy(&length, head + 4, 4);
  movie = malloc((size_t)length * 3 + 1);
  if (fread(movie, 3, length, f) != length) return fprintf(stderr, "%s: cut short\n", argv[2]), 1;
  fclose(f);
  out = fopen(argv[4], "wb");
  if (!out) return perror(argv[4]), 1;
  uint8_t header[9] = {'S', 'M', 'B', 'L', 0, 0, 0, 0, ALIGNMENT};
  fwrite(header, 1, sizeof header, out);
  static smb_world world;
  smb_world_init_aligned(&world, &rom, ram, ALIGNMENT);
  long frames = 0;
  for (at = FIRST; at < length && !world.jammed; frames++) {
    ended = false;
    latches_tick(&world, &rom, (smb_input){{0, 0}, false});
    if (!ended) at++;
  }
  fclose(out);
  printf("%ld frames, pads taken %ld times\n", frames, taken);
  return 0;
}
