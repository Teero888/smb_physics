#ifndef SMB_CONSOLE_H
#define SMB_CONSOLE_H

/*
 * The console itself: a 6502 and as much of the picture unit as the game can
 * observe, exact to the picture dot. It runs the ROM as it is. The backends
 * hand it the frames in which the game leaves its own code, and are checked
 * against it.
 *
 * It draws and plays nothing.
 */

#include <stdbool.h>
#include <stdint.h>

enum {
  SMB_PRG_SIZE = 0x8000,
  SMB_CHR_SIZE = 0x2000,
  SMB_LINE_DOTS = 341,
  SMB_FRAME_DOTS = 262 * SMB_LINE_DOTS,
  SMB_POLL_DOT = 241 * SMB_LINE_DOTS, /* a tick starts and ends here */
};

/* What the ROM file holds, without its header. */
typedef struct smb_rom {
  uint8_t prg[SMB_PRG_SIZE]; /* the processor's 0x8000 to 0xffff */
  uint8_t chr[SMB_CHR_SIZE]; /* the tiles */
} smb_rom;

/* Things a program could do that this console does not have. The game does
   none of them; a sticky record, so that a run that needs one is noticed. */
enum {
  SMB_MISSING_DMC = 1 << 0,       /* plays a sample, which takes cycles */
  SMB_MISSING_APU_READ = 1 << 1,  /* reads the sound unit's status */
  SMB_MISSING_IRQ = 1 << 2,       /* lets interrupts through */
  SMB_MISSING_PPU_ACCESS = 1 << 3, /* uses picture memory while drawing */
  SMB_MISSING_DMA_SOURCE = 1 << 4, /* copies sprites from registers */
};

typedef struct smb_console {
  uint8_t ram[0x800];
  uint8_t oam[0x100];
  uint8_t vram[0x800];
  uint8_t palette[0x20];

  uint64_t cycles; /* processor cycles since power-on */
  int32_t dot;     /* the last picture dot done, from line 0 */
  int32_t next;    /* the dot of the next event */
  uint8_t event;   /* which one it is */

  uint16_t pc;
  uint8_t a, x, y, sp, p;
  uint8_t bus; /* what the processor's bus last carried */
  bool jammed; /* a halting instruction ran */

  /* the interrupt line and its way into the processor */
  bool nmi_line, nmi_last, nmi_need, nmi_ready, nmi_active;
  bool dma;
  uint8_t dma_page;

  /* the picture unit */
  bool odd;     /* the frame drops a dot if it draws */
  bool vblank, no_vblank, hit;
  uint8_t control, mask, oam_address, bus_ppu, read_buffer;
  bool second_write;
  uint8_t fine_x;
  uint16_t v, t; /* the address counter and its latch */
  bool rendering, rendering_last;
  int32_t seen; /* the last dot the fields below and v have gone through */
  uint16_t shift_low, shift_high;
  uint8_t tile_low, tile_high;
  uint16_t tile_address;
  bool sprite_next, sprite_now;
  uint8_t sprite_low, sprite_high, sprite_x;

  uint8_t pad[2]; /* the buttons held, as the game stores them */
  uint8_t shift[2];
  bool strobe;

  uint32_t missing; /* SMB_MISSING_* */
  bool drawn;       /* the last line was just drawn */
  bool polled;      /* a tick just ended */
  bool read_pads;   /* the pads were read in this tick */

  /* RAM at the dot the tick ended on; an instruction may still have been
     under way. For comparing with an emulator. NULL: not wanted. */
  uint8_t *snapshot;
} smb_console;

/* Powers the console on, with ram (0x800 bytes) in memory or zeros if NULL,
   and runs it to its first tick. */
void smb_console_init(smb_console *console, const smb_rom *rom, const uint8_t *ram);

/* One video frame, from one vertical blank to the next. */
void smb_console_tick(smb_console *console, const smb_rom *rom, uint8_t pad1, uint8_t pad2);

/* A tick with the reset button pressed at its end, as the last line has been
   drawn. The next one starts at the first vertical blank after that. */
void smb_console_tick_reset(smb_console *console, const smb_rom *rom, uint8_t pad1, uint8_t pad2);

#endif
