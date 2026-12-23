#include "code.h"

const char *smb_backend(void) { return "reference"; }

void smb_world_init(smb_world *world, const smb_rom *rom, const uint8_t *ram) { smb_console_init(world, rom, ram); }

enum {
  INTERRUPT = 0x8082,
  INTERRUPT_END = 0x8178, /* where run_frame stops */
};

#ifdef SMB_STATS /* for the tools: how many frames ran here, and how many not */
long smb_stats[2];
#define COUNT(which) (smb_stats[which]++)
#else
#define COUNT(which) ((void)0)
#endif

/* A frame as a whole. False, and nothing done, if it does not end before the
   tick does or needs the console. */
static bool try_frame(smb_world *world, const smb_rom *rom, const bool *flag) {
  smb_world before = *world;
  G g = {.w = world, .rom = rom};
  if (!setjmp(g.leave)) {
    run_frame(&g);
    smb_console_elapse(world, rom, g.cycles);
    world->pc = INTERRUPT_END;
    if (!*flag) {
      if (world->drawn) world->drawn = false, world->frame_ended = true;
      return COUNT(0), true;
    }
  }
  *world = before;
  COUNT(1);
  return false;
}

void smb_world_tick(smb_world *world, const smb_rom *rom, smb_input input) {
  const bool *flag = smb_console_begin(world, rom, input);
  while (!*flag) {
    /* A reset keeps the registers, which only the console has right. */
    if (world->pc == INTERRUPT && !world->jammed && !world->busy && !world->frame_late && !input.reset && try_frame(world, rom, flag)) continue;
    smb_console_step(world, rom);
  }
  smb_console_end(world, rom, input);
}
