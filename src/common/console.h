#ifndef SMB_CONSOLE_H
#define SMB_CONSOLE_H

/*
 * The console itself: a 6502 and as much of the picture unit as the game can
 * observe, exact to the picture dot. It runs the ROM as it is. The backends
 * hand it whatever they have no code for, and are checked against it.
 */

#include "smb_physics/smb_physics.h"

enum {
  SMB_LINE_DOTS = 341,
  SMB_FRAME_DOTS = 262 * SMB_LINE_DOTS,
  SMB_POLL_DOT = 241 * SMB_LINE_DOTS, /* a tick starts and ends here */
};

/* What happens at fixed dots of a frame, in order. */
enum {
  SMB_EV_FRAME,
  SMB_EV_POLL,
  SMB_EV_VBLANK,
  SMB_EV_CLEAR_HIT,
  SMB_EV_CLEAR_VBLANK,
  SMB_EV_SKIP,
  SMB_EV_WRAP,
  SMB_EV_COUNT,
};

void smb_console_init(smb_world *world, const smb_rom *rom, const uint8_t *ram);
void smb_console_tick(smb_world *world, const smb_rom *rom, smb_input input);

/* For a backend's own tick: takes the input; then steps until this flag is
   set; then, for a reset, presses the button and runs to the vertical blank. */
const bool *smb_console_begin(smb_world *world, const smb_rom *rom, smb_input input);
void smb_console_end(smb_world *world, const smb_rom *rom, smb_input input);

/* One instruction, or the entry into the interrupt that is due. */
void smb_console_step(smb_world *world, const smb_rom *rom);

/* For code that stands in for the processor: cycles that touch no register,
   and one that does. */
void smb_console_elapse(smb_world *world, const smb_rom *rom, int cycles);
/* Works out what is only worked out when somebody asks, to compare worlds. */
void smb_console_catch_up(smb_world *world, const smb_rom *rom);

uint8_t smb_console_read(smb_world *world, const smb_rom *rom, uint16_t address);
void smb_console_write(smb_world *world, const smb_rom *rom, uint16_t address, uint8_t value);

#endif
