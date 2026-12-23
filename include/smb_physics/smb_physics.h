#ifndef SMB_PHYSICS_H
#define SMB_PHYSICS_H

/*
 * Super Mario Bros. (NES, NTSC cartridge) as a library. It plays the game
 * exactly as the console does, frames the console drops included, and draws
 * and plays nothing. The ROM is supplied by the user.
 *
 * There are no globals: worlds may be used from any number of threads, and an
 * smb_rom is only read.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The contents of the ROM file, without its header. */
typedef struct smb_rom {
  uint8_t prg[0x8000]; /* the processor's 0x8000 to 0xffff */
  uint8_t chr[0x2000]; /* the tiles */
} smb_rom;

/* Buttons, as the game itself stores them. */
enum {
  SMB_A = 0x80,
  SMB_B = 0x40,
  SMB_SELECT = 0x20,
  SMB_START = 0x10,
  SMB_UP = 0x08,
  SMB_DOWN = 0x04,
  SMB_LEFT = 0x02,
  SMB_RIGHT = 0x01,
};

typedef struct smb_input {
  uint8_t pad[2]; /* the buttons held on each pad */
  bool reset;     /* the console's reset button, pressed as the frame ends */
} smb_input;

/* Things a program could do that the library does not have. The game does none
   of them; code run through its glitches might. One is not told: the picture
   unit's sign of too many sprites on a line, which the game never looks at,
   always reads as 0. */
enum {
  SMB_MISSING_DMC = 1 << 0,        /* plays a sample, which takes cycles */
  SMB_MISSING_APU_READ = 1 << 1,   /* reads the sound unit's status */
  SMB_MISSING_IRQ = 1 << 2,        /* lets interrupts through */
  SMB_MISSING_PPU_ACCESS = 1 << 3, /* uses sprite memory while drawing */
  SMB_MISSING_DMA_SOURCE = 1 << 4, /* copies sprites from registers */
};

/*
 * The whole state of the console. Plain data: copy it with an assignment.
 *
 * It rests between two instructions, at the first one to end after the picture
 * reached the vertical blank. In a frame the game was too slow for, that is in
 * the middle of its work.
 */
typedef struct smb_world {
  uint8_t ram[0x800]; /* where the game keeps everything; see ram.h */
  uint8_t oam[0x100];
  uint8_t vram[0x800];
  uint8_t palette[0x20];

  uint64_t cycles; /* processor cycles since power-on */
  int32_t dot;     /* the last picture dot done, from line 0 */
  int32_t next;    /* the dot of the next event */
  uint8_t event;   /* which one it is */
  uint8_t alignment; /* see smb_world_init_aligned */

  /* the processor */
  uint16_t pc;
  uint8_t a, x, y, sp, p;
  uint8_t bus; /* what its bus last carried */
  bool jammed; /* a halting instruction ran */
  bool nmi_line, nmi_last, nmi_need, nmi_ready, nmi_active;
  bool dma;
  uint8_t dma_page;

  /* the picture unit */
  bool odd; /* the frame drops a dot if it draws */
  bool vblank, no_vblank, hit;
  uint8_t control, mask, oam_address, bus_ppu, read_buffer;
  bool second_write;
  uint8_t fine_x;
  uint16_t v, t; /* the address counter and its latch */
  uint16_t reaching; /* the address the picture unit is at while it draws */
  uint16_t v_next;
  uint8_t v_delay; /* dots until v becomes v_next */
  bool v_step;     /* v goes on after the next dot */
  uint32_t data_read; /* the cycle picture memory was last read in */
  bool rendering, rendering_last;
  int32_t seen; /* the last dot that v and the fields below have gone through */
  uint16_t shift_low, shift_high;
  uint8_t tile_low, tile_high;
  uint16_t tile_address;
  bool sprite_next, sprite_now;
  uint8_t sprite_low, sprite_high, sprite_x;

  uint8_t pad[2];
  uint8_t shift[2];
  bool strobe;

  uint8_t missing;  /* SMB_MISSING_*, since power-on */
  bool drawn;       /* the last line was just drawn */
  bool polled;      /* a tick just ended */
  bool read_pads;   /* the game read the pads in the last tick: false is a lag frame */

  /* What the instruction under way as the tick ended overwrote after that. */
  uint8_t late_count, late_value[3];
  uint16_t late_address[3];
} smb_world;

/* Takes a ROM file, with or without a header. False if it is not the NTSC
   cartridge's. */
bool smb_rom_load(smb_rom *rom, const void *data, size_t size);

/* Powers the console on and runs it to its first vertical blank. ram (0x800
   bytes) is what memory holds then; NULL for zeros. */
void smb_world_init(smb_world *world, const smb_rom *rom, const uint8_t *ram);

/* A console's picture unit starts 0, 1 or 2 dots ahead of its processor, by
   chance. The above takes 0. The game does not care, but a program run through
   its glitches may. */
void smb_world_init_aligned(smb_world *world, const smb_rom *rom, const uint8_t *ram, int alignment);

/* One video frame. */
void smb_world_tick(smb_world *world, const smb_rom *rom, smb_input input);

/* What the game told the sound unit during a tick. */
typedef struct smb_sound_write {
  uint32_t cycle; /* processor cycles since the tick began */
  uint8_t reg;    /* 0x00 to 0x17: the register at 0x4000 plus this */
  uint8_t value;
} smb_sound_write;

enum { SMB_SOUND_WRITES = 1024 }; /* more are left out; the game makes a few */

typedef struct smb_sound {
  int count;
  smb_sound_write writes[SMB_SOUND_WRITES];
} smb_sound;

/*
 * The same tick with all there is to it. Much slower: for playing, not for
 * searching.
 *
 * The game takes the state of the pads once a frame, but a program run through
 * its glitches may do so any number of times: the first time it gets inputs[0],
 * then inputs[1] and so on, and the last one from there on. Returns how many
 * times it did. sound may be NULL.
 */
int smb_world_tick_full(smb_world *world, const smb_rom *rom, const smb_input *inputs, int count, smb_sound *sound);

/* RAM (0x800 bytes) at the very dot the tick ended on, as emulators show it.
   Differs from world->ram only in the middle of a lag frame. */
void smb_world_ram_at_tick(const smb_world *world, uint8_t *ram);

/* "reference" or "optimized". */
const char *smb_backend(void);

#ifdef __cplusplus
}
#endif

#endif
