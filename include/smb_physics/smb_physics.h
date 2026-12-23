#ifndef SMB_PHYSICS_H
#define SMB_PHYSICS_H

/*
 * Super Mario Bros. (NES, NTSC cartridge) as a library. It plays the game
 * exactly as the console does, frames the console drops included, and hands
 * over the picture and what went to the sound unit if asked. The ROM is
 * supplied by the user.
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

/*
 * The whole state of the console. Plain data: copy it with an assignment.
 *
 * It rests between two instructions, at the first one to end after the picture
 * reached the vertical blank (or before that one, if it needs the next input). In a frame the game was too slow for, that is in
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
  bool interruptible, irq_last, irq_ready;
  bool busy;       /* something has to be looked after every cycle */
  bool dma;        /* the processor is to be halted, for one of these: */
  bool sprite_dma, sample_dma;
  bool dma_dummy, sample_abort;
  uint8_t dma_page;

  /* the picture unit */
  bool odd; /* the frame drops a dot if it draws */
  bool vblank, no_vblank, hit, overflow;
  uint8_t control, mask, oam_address, bus_ppu, read_buffer;
  bool second_write;
  uint8_t fine_x;
  uint16_t v, t; /* the address counter and its latch */
  uint16_t reaching; /* the address the picture unit is at while it draws */
  bool apart; /* it is not at v though nothing is drawn, as after a reset */
  uint16_t v_next, v_before;
  uint32_t v_written; /* the cycle v_before became v_next */
  uint8_t v_delay; /* dots until v becomes v_next */
  bool v_step;     /* v goes on after the next dot */
  uint32_t data_read; /* the cycle picture memory was last read in */
  bool rendering, rendering_last;
  int32_t seen; /* the last dot that v and the fields below have gone through */
  uint16_t shift_low, shift_high;
  uint8_t tile_low, tile_high;
  uint16_t tile_address;
  uint8_t sprite_next, sprite_now; /* where the first sprite shows, on this line and the next */
  uint8_t sprite_low, sprite_high, sprite_x;
  uint32_t frame;      /* since power-on or reset */
  uint32_t bus_age[3]; /* the frame in which bits 0-4, 5 and 6-7 of bus_ppu were set */

  /* the search for the next line's sprites */
  uint8_t second[0x20];
  uint8_t lines_from, lines_to; /* it is yet to be done for these */
  uint8_t crowded; /* the first line that could have too many, plus one: 0 is not known, 255 none */
  int32_t looked;               /* the last dot it has gone through */
  uint8_t copied, found, sprite_at, sprite_byte, sprite_count, sprite_index, overflow_left;
  bool in_range, all_seen, zero_found, zero_visible;

  /* the sound unit: what a program can tell of it */
  uint64_t sound_time, sample_time, sequence_start, frame_flag_end;
  uint8_t step, step_block, sequence_wait, sequence_value;
  bool five_steps, no_frame_irq, frame_flag, frame_irq;
  uint8_t length[4], length_next[4], length_before[4];
  uint8_t enabled, reloads, halted, halted_next;
  uint16_t sample_start, sample_length, sample_address, sample_left, sample_timer;
  uint8_t sample_rate, sample_bits, sample_begins, sample_ends;
  bool sample_wants_irq, sample_loops, sample_irq, sample_ready, sample_on;

  uint8_t pad[2], pad_next[2];
  uint8_t shift[2];
  bool strobe, strobe_next;
  uint8_t strobe_wait; /* cycles until it gets there */
  bool drawn;       /* the last line was just drawn, */
  bool frame_ended; /* and the instruction that was drawn in is done, */
  bool frame_late;  /* but only after the tick */
  bool polled;      /* a tick just ended */
  bool pads_late;   /* the instruction it ended in looked at the pads after that */
  bool held;        /* so it is yet to be done */
  bool read_pads;   /* the game read the pads in the last tick: false is a lag frame */

  /* What the instruction under way as the tick ended overwrote after that. */
  uint8_t late_count, late_value[6];
  uint16_t late_address[6];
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

/* The picture drawn during a tick: for each dot its color, 0x00 to 0x3f as the
   picture unit counts them, and in bits 6 to 8 whether red, green and blue are
   emphasized. It shows what the game had worked out in the tick before. */
typedef struct smb_picture {
  uint16_t dots[240][256];
} smb_picture;

/*
 * The same tick with all there is to it. Much slower: for playing, not for
 * searching.
 *
 * The game takes the state of the pads once a frame, but a program run through
 * its glitches may do so any number of times: the first time it gets inputs[0],
 * then inputs[1] and so on, and the last one from there on. Returns how many
 * times it did. sound and picture may be NULL.
 */
int smb_world_tick_full(smb_world *world, const smb_rom *rom, const smb_input *inputs, int count, smb_sound *sound,
                        smb_picture *picture);

/* RAM (0x800 bytes) at the very dot the tick ended on, as emulators show it.
   Differs from world->ram only in the middle of a lag frame. */
void smb_world_ram_at_tick(const smb_world *world, uint8_t *ram);

/* "reference" or "optimized". */
const char *smb_backend(void);

#ifdef __cplusplus
}
#endif

#endif
