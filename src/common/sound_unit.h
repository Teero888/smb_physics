#ifndef SMB_SOUND_UNIT_H
#define SMB_SOUND_UNIT_H

/*
 * As much of the sound unit as a program can notice: how long its channels
 * have left, its interrupts, and the cycles samples take. It only goes on when
 * somebody looks, up to the processor's cycle, unless c->busy: then the console
 * calls it every cycle.
 */

#include "smb_physics/smb_physics.h"

static const uint8_t kLengths[32] = {10, 254, 20, 2,  40, 4,  80, 6,  160, 8,  60, 10, 14, 12, 26, 14,
                                     12, 16,  24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30};

/* The frame sequence: when its steps come. The second and the fifth count the
   lengths down; with four steps, the last three ask for an interrupt. */
static const int32_t kSteps[2][6] = {{7457, 14913, 22371, 29828, 29829, 29830}, {7457, 14913, 22371, 29829, 37281, 37282}};
static const uint16_t kRates[16] = {428, 380, 340, 320, 286, 254, 226, 214, 190, 160, 142, 128, 106, 84, 72, 54};

static inline void sound_count_down(smb_world *c, unsigned times) {
  for (int i = 0; i < 4; i++) {
    if (c->halted >> i & 1) continue;
    c->length[i] = c->length[i] > times ? (uint8_t)(c->length[i] - times) : 0;
  }
}

static inline void sound_step(smb_world *c) {
  if (!c->five_steps && c->step >= 3) {
    c->frame_flag = true;
    c->frame_flag_end = 0;
    if (!c->no_frame_irq) c->frame_irq = true;
    else if (c->step == 5) c->frame_flag = false;
  }
  if (c->step != 3 && c->step != 5 && !c->step_block) {
    if (c->step & 1 || c->step == 4) sound_count_down(c, 1);
    c->step_block = 2;
  }
  if (++c->step == 6) c->step = 0, c->sequence_start += (uint64_t)kSteps[c->five_steps][5];
}

/* Up to the present cycle. */
static inline void sound_run(smb_world *c) {
  while (c->sound_time != c->cycles) {
    uint64_t next = c->cycles;
    if (c->sequence_wait || c->step_block || c->reloads || c->halted != c->halted_next) {
      next = c->sound_time + 1;
    } else {
      uint64_t period = (uint64_t)kSteps[c->five_steps][5], rounds = (next - c->sound_time) / period;
      if (rounds > 1) { /* it has been a while: whole rounds, but for the last */
        rounds--;
        sound_count_down(c, rounds > 127 ? 254 : (unsigned)rounds * 2);
        if (!c->five_steps && !c->no_frame_irq) c->frame_flag = c->frame_irq = true, c->frame_flag_end = 0;
        c->sequence_start += rounds * period;
        c->sound_time += rounds * period;
      }
      uint64_t step = c->sequence_start + (uint64_t)kSteps[c->five_steps][c->step];
      if ((int64_t)(next - step) > 0) next = step;
    }
    c->sound_time = next;
    if (next == c->sequence_start + (uint64_t)kSteps[c->five_steps][c->step]) sound_step(c);
    if (c->sequence_wait && !--c->sequence_wait) {
      c->five_steps = c->sequence_value >> 7;
      c->step = 0;
      c->sequence_start = next;
      if (c->five_steps && !c->step_block) sound_count_down(c, 1), c->step_block = 2;
    }
    if (c->step_block) c->step_block--;
    /* What was written the cycle before. A length just counted down stays. */
    for (int i = 0; c->reloads; i++, c->reloads >>= 1)
      if (c->reloads & 1 && c->length[i] == c->length_before[i]) c->length[i] = c->length_next[i];
    c->halted = c->halted_next;
  }
}

/* ---- samples ---- */

static inline void sample_request(smb_world *c) {
  if (c->sample_ready || !c->sample_left) return;
  c->sample_dma = c->dma_dummy = c->dma = true;
}

static inline void sample_rewind(smb_world *c) {
  c->sample_address = c->sample_start;
  c->sample_left = c->sample_length;
  if (c->sample_left) c->sample_on = c->busy = true;
}

/* The timer of the bits, up to the present cycle. */
static inline void sample_run(smb_world *c) {
  uint64_t cycles = c->cycles - c->sample_time;
  c->sample_time = c->cycles;
  uint64_t byte = kRates[c->sample_rate] * 8u;
  if (!c->sample_left && cycles > 2 * (byte + 512)) {
    uint64_t skipped = (cycles - 512) / byte - 1;
    cycles -= skipped * byte;
    c->sample_ready = false;
  }
  while (cycles > c->sample_timer) {
    cycles -= c->sample_timer + 1u;
    c->sample_timer = (uint16_t)(kRates[c->sample_rate] - 1);
    if (--c->sample_bits) continue;
    c->sample_bits = 8;
    if (!c->sample_ready) continue;
    c->sample_ready = false;
    if (!c->sample_begins) sample_request(c);
  }
  c->sample_timer = (uint16_t)(c->sample_timer - cycles);
}

/* What was asked for takes a few cycles to begin or end. */
static inline void sample_tick(smb_world *c) {
  if (c->sample_ends && !--c->sample_ends) {
    c->sample_left = 0;
    if (c->sample_dma) {
      if (c->dma) {
        c->sample_dma = c->dma_dummy = false;
        c->dma = false;
      } else c->sample_abort = true;
    }
  }
  if (c->sample_begins && !--c->sample_begins) sample_request(c);
  c->sample_on = c->sample_ends || c->sample_begins || c->sample_left;
}

/* A byte has arrived. */
static inline void sample_fetched(smb_world *c) {
  if (c->sample_left) {
    c->sample_ready = true;
    if (!++c->sample_address) c->sample_address = 0x8000;
    if (!--c->sample_left) {
      if (c->sample_loops) sample_rewind(c);
      else if (c->sample_wants_irq) c->sample_irq = true;
    }
  }
  /* One byte that comes just before the last one ends begins once more, and
     is called off. */
  if (c->sample_length == 1 && !c->sample_loops && c->sample_bits == 1 && c->sample_timer < 2) {
    c->sample_ready = false;
    sample_rewind(c);
    c->sample_ends = 3;
    c->sample_ready = true;
  }
}

/* ---- registers ---- */

static inline int sound_channel(uint16_t address) { return address >> 2 & 3; }

static inline void sound_write(smb_world *c, uint16_t address, uint8_t value) {
  int i = sound_channel(address);
  switch (address) {
  case 0x4000: case 0x4004: case 0x4008: case 0x400c: {
    sound_run(c);
    uint8_t bit = (uint8_t)(1 << i);
    c->halted_next = (uint8_t)((c->halted_next & ~bit) | (value & (address == 0x4008 ? 0x80 : 0x20) ? bit : 0));
    break;
  }
  case 0x4003: case 0x4007: case 0x400b: case 0x400f:
    sound_run(c);
    if (!(c->enabled >> i & 1)) break;
    c->length_before[i] = c->length[i];
    c->length_next[i] = kLengths[value >> 3];
    c->reloads |= (uint8_t)(1 << i);
    break;
  case 0x4010:
    sample_run(c);
    c->sample_wants_irq = value & 0x80;
    c->sample_loops = value & 0x40;
    c->sample_rate = value & 15;
    if (!c->sample_wants_irq) c->sample_irq = false;
    break;
  case 0x4012: c->sample_start = (uint16_t)(0xc000 | value << 6); break;
  case 0x4013: c->sample_length = (uint16_t)(value << 4 | 1); break;
  case 0x4015:
    sound_run(c);
    sample_run(c);
    c->sample_irq = false;
    c->enabled = value & 15;
    for (int j = 0; j < 4; j++)
      if (!(value >> j & 1)) c->length[j] = 0;
    if (!(value & 0x10)) {
      if (!c->sample_ends) c->sample_ends = c->cycles & 1 ? 3 : 2;
      c->sample_on = c->busy = true;
    } else if (!c->sample_left) {
      sample_rewind(c);
      c->sample_begins = c->cycles & 1 ? 3 : 2;
    }
    break;
  case 0x4017:
    sound_run(c);
    c->sequence_value = value;
    c->sequence_wait = c->cycles & 1 ? 4 : 3;
    c->no_frame_irq = value & 0x40;
    if (c->no_frame_irq) c->frame_irq = c->frame_flag = false, c->frame_flag_end = 0;
    break;
  }
}

static inline uint8_t sound_status(smb_world *c) {
  sound_run(c);
  sample_run(c);
  uint8_t status = 0;
  for (int i = 0; i < 4; i++) status |= (uint8_t)((c->length[i] != 0) << i);
  if (c->sample_left) status |= 0x10;
  if (c->frame_flag) { /* reading it clears it, a cycle or two later */
    if (!c->frame_flag_end) c->frame_flag_end = c->cycles + (c->cycles & 1 ? 2 : 1);
    else if (c->cycles >= c->frame_flag_end) c->frame_flag_end = 0, c->frame_flag = false;
  }
  if (c->frame_flag) status |= 0x40;
  if (c->sample_irq) status |= 0x80;
  c->frame_irq = false;
  return status;
}

/* ---- the game's own use, for the backends ----

   It starts the sequence anew in every frame, and writes to its channels long
   before or after any step. It plays no samples. */

static __attribute__((noinline)) void sound_restart_slowly(smb_world *c, uint64_t cycle, uint8_t value) {
  uint64_t now = c->cycles;
  c->cycles = cycle;
  sound_write(c, 0x4017, value);
  c->cycles += 6;
  sound_run(c);
  c->cycles = now;
}

static inline void sound_restart(smb_world *c, uint64_t cycle, uint8_t value) {
  uint64_t since = cycle - c->sequence_start;
  if (!c->five_steps || since < 22380 || since > 37270 || c->step || c->sequence_wait || c->step_block || c->reloads ||
      c->halted != c->halted_next) {
    sound_restart_slowly(c, cycle, value);
    return;
  }
  sound_count_down(c, 2); /* for the step since, and for starting */
  c->frame_flag = c->frame_irq = false;
  c->no_frame_irq = true;
  c->sequence_value = value;
  c->sequence_start = cycle + (cycle & 1 ? 4 : 3);
  c->sound_time = c->sequence_start + 1;
}

static inline void sound_game_write(smb_world *c, uint16_t address, uint8_t value) {
  int i = sound_channel(address);
  uint8_t bit = (uint8_t)(1 << i);
  switch (address) {
  case 0x4000: case 0x4004: case 0x4008: case 0x400c:
    c->halted = c->halted_next = (uint8_t)((c->halted & ~bit) | (value & (address == 0x4008 ? 0x80 : 0x20) ? bit : 0));
    break;
  case 0x4003: case 0x4007: case 0x400b: case 0x400f:
    if (c->enabled & bit) c->length[i] = kLengths[value >> 3];
    break;
  case 0x4015:
    if (c->reloads || c->sequence_wait) sound_run(c);
    c->sample_irq = false;
    c->enabled = value & 15;
    for (int j = 0; j < 4; j++)
      if (!(value >> j & 1)) c->length[j] = 0;
    break;
  }
}

/* Power, or the reset button, which leaves some of it as it is. */
static inline void sound_reset(smb_world *c, bool power) {
  if (power) c->five_steps = false, c->sample_start = 0xc000, c->sample_length = 1;
  uint8_t kept = power ? 0 : 1 << 2; /* the triangle's */
  for (int i = 0; i < 4; i++)
    if (!(kept >> i & 1)) c->length[i] = 0;
  c->reloads &= kept;
  c->halted &= kept;
  c->halted_next &= kept;
  c->enabled = 0;
  c->sound_time = c->sequence_start = c->sample_time = c->cycles;
  c->step = c->step_block = 0;
  c->frame_flag = c->frame_irq = c->no_frame_irq = false;
  c->frame_flag_end = 0;
  c->sequence_value = c->five_steps ? 0x80 : 0;
  c->sequence_wait = 3;
  c->sample_wants_irq = c->sample_loops = c->sample_irq = false;
  c->sample_ready = c->sample_on = false;
  c->sample_left = c->sample_address = 0;
  c->sample_bits = 8;
  c->sample_begins = c->sample_ends = 0;
  c->sample_rate = 0;
  c->sample_timer = (uint16_t)(kRates[0] - 1);
}

#endif
