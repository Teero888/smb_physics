#include "console.h"

#include <string.h>

#define UNLIKELY(x) __builtin_expect(!!(x), 0)
#define INLINE static inline __attribute__((always_inline))
#define COLD static __attribute__((noinline))

typedef smb_world C;

enum { FC = 1, FZ = 2, FI = 4, FD = 8, FB = 16, FU = 32, FV = 64, FN = 128 };

/* ---- picture unit ---- */

#define DOT(line, dot) ((line) * SMB_LINE_DOTS + (dot))

static const int32_t kEventDot[SMB_EV_COUNT] = {
    DOT(240, 0), SMB_POLL_DOT, DOT(241, 1), DOT(261, 0), DOT(261, 1), DOT(261, 339), SMB_FRAME_DOTS,
};

static uint16_t next_column(uint16_t v) {
  return (v & 0x1f) == 0x1f ? (v & ~0x1f) ^ 0x400 : v + 1;
}

static uint16_t next_row(uint16_t v) {
  if ((v & 0x7000) != 0x7000) return v + 0x1000;
  v &= 0xfff;
  uint16_t y = v >> 5 & 0x1f;
  if (y == 29) return (v & ~0x3e0) ^ 0x800;
  return (v & ~0x3e0) | ((y + 1) & 0x1f) << 5;
}

static uint8_t read_tile(const C *c, const smb_rom *rom, uint16_t address) {
  address &= 0x3fff;
  return address < 0x2000 ? rom->chr[address] : c->vram[address & 0x7ff];
}

static uint8_t *palette_at(C *c, uint16_t address) {
  address &= 0x1f;
  return &c->palette[(address & 0x13) == 0x10 ? address & 0xf : address];
}

static uint16_t name_address(const C *c) { return 0x2000 | (c->v & 0xfff); }
static uint16_t color_address(const C *c) {
  return (uint16_t)(0x23c0 | (c->v & 0xc00) | (c->v >> 4 & 0x38) | (c->v >> 2 & 7));
}

/* Where the tile row of a line's nth sprite is: the first eight on it count,
   and tile 0xff is fetched for what is missing. */
static uint16_t sprite_address(const C *c, int32_t line, int n) {
  int32_t height = c->control & 0x20 ? 16 : 8, row = 0;
  uint8_t tile = 0xff;
  for (int i = 0; i < 256 && line < 240; i += 4) {
    if (line < c->oam[i] || line >= c->oam[i] + height || n--) continue;
    row = line - c->oam[i];
    if (c->oam[i + 2] & 0x80) row = height - 1 - row;
    tile = c->oam[i + 1];
    break;
  }
  if (height == 16) return (uint16_t)(((tile & 1) << 12 | (tile & 0xfe) << 4) + (row >= 8 ? row + 8 : row));
  return (uint16_t)((tile << 4 | (c->control & 8) << 9) + row);
}

/* What the picture unit's address lines carry between two lines. */
static uint16_t idle_address(const C *c) {
  return (uint16_t)(c->vram[c->v & 0x7ff] << 4 | c->v >> 12 | (c->control & 0x10) << 8);
}

INLINE void fetch(C *c, const smb_rom *rom, int32_t dot) {
  if (!c->rendering) return;
  switch (dot & 7) {
  case 1:
    c->reaching = name_address(c);
    c->shift_low |= c->tile_low;
    c->shift_high |= c->tile_high;
    c->tile_address = (uint16_t)(c->vram[c->v & 0x7ff] << 4 | c->v >> 12 | (c->control & 0x10) << 8);
    break;
  case 3: c->reaching = color_address(c); break;
  case 5: c->tile_low = rom->chr[c->reaching = c->tile_address]; break;
  case 7: c->tile_high = rom->chr[c->reaching = c->tile_address + 8]; break;
  }
}

/* One dot of a line that draws, or of the one before the first (261). */
static void draw_dot(C *c, const smb_rom *rom, int32_t line, int32_t dot) {
  if (dot == 0) {
    if (line < 240 && c->rendering_last && (line || !c->odd)) c->reaching = idle_address(c);
    c->sprite_now = line < 240 && c->sprite_next;
    c->sprite_next = false;
  } else if (dot <= 256) {
    fetch(c, rom, dot);
    if (c->rendering_last && !(dot & 7)) {
      c->v = next_column(c->v);
      if (dot == 256) c->v = next_row(c->v);
    }
    if (line == 261 && dot < 9 && c->rendering && c->oam_address >= 8) c->oam[dot - 1] = c->oam[(c->oam_address & 0xf8) + dot - 1];
    if (line < 240) {
      int32_t column = dot - 1 - c->sprite_x;
      if (c->sprite_now && !c->hit && column >= 0 && column < 8 && dot != 256 && (c->mask & 0x18) == 0x18 &&
          (dot > 8 || (c->mask & 6) == 6)) {
        bool sprite = (c->sprite_low | c->sprite_high) << column & 0x80;
        bool background = (c->shift_low | c->shift_high) << c->fine_x & 0x8000;
        c->hit = sprite && background;
      }
      c->shift_low = (uint16_t)(c->shift_low << 1);
      c->shift_high = (uint16_t)(c->shift_high << 1);
    }
  } else if (dot <= 320) {
    if (dot == 257 && c->rendering_last) c->v = (c->v & ~0x41f) | (c->t & 0x41f);
    if (c->rendering) {
      c->oam_address = 0;
      switch ((dot - 257) & 7) {
      case 0: c->reaching = name_address(c); break;
      case 2: c->reaching = color_address(c); break;
      case 4: c->reaching = sprite_address(c, line, (dot - 257) >> 3) + 8; break;
      }
      if (line == 261 && dot >= 280 && dot <= 304) c->v = (c->v & ~0x7be0) | (c->t & 0x7be0);
      int32_t height = c->control & 0x20 ? 16 : 8;
      if (dot == 261 && line < 240 && line >= c->oam[0] && line < c->oam[0] + height) {
        uint8_t attributes = c->oam[2];
        uint16_t address = sprite_address(c, line, 0);
        uint8_t low = rom->chr[address], high = rom->chr[address + 8];
        if (attributes & 0x40) {
          uint8_t l = 0, h = 0;
          for (int i = 0; i < 8; i++) l |= (uint8_t)((low >> i & 1) << (7 - i)), h |= (uint8_t)((high >> i & 1) << (7 - i));
          low = l, high = h;
        }
        c->sprite_low = low, c->sprite_high = high, c->sprite_x = c->oam[3];
        c->sprite_next = true;
      }
    }
  } else if (dot <= 336) {
    fetch(c, rom, dot);
    if (c->rendering_last && (dot == 328 || dot == 336)) {
      c->shift_low = (uint16_t)(c->shift_low << 8);
      c->shift_high = (uint16_t)(c->shift_high << 8);
      c->v = next_column(c->v);
    }
  } else if (c->rendering && dot & 1) {
    c->reaching = name_address(c);
  }
}

/* The game's program moves v: at once if nothing is drawn, late otherwise. */
static bool draws_soon(const C *c) {
  return (c->rendering || c->rendering_last || c->mask & 0x18) && (c->dot < DOT(240, 0) || c->dot >= DOT(261, 0) - 4);
}

static void step_v(C *c, bool drawing) {
  c->v = drawing ? next_row(next_column(c->v)) : (c->v + (c->control & 4 ? 32 : 1)) & 0x7fff;
}

/* Brings the picture unit to the given dot of this frame. */
COLD void draw_to(C *c, const smb_rom *rom, int32_t to) {
  while (c->seen < to) {
    int32_t now = c->seen + 1, line = now / SMB_LINE_DOTS, dot = now - line * SMB_LINE_DOTS;
    bool wanted = (c->mask & 0x18) != 0;
    bool settled = c->rendering == wanted && c->rendering_last == wanted && !c->v_delay && !c->v_step;
    if (settled && (line >= 240 && line < 261)) {
      int32_t end = DOT(261, 0) - 1;
      c->seen = to < end ? to : end;
      continue;
    }
    if (settled && !wanted) {
      int32_t end = line >= 240 ? SMB_FRAME_DOTS - 1 : DOT(240, 0) - 1;
      c->seen = to < end ? to : end;
      c->shift_low = c->shift_high = 0;
      c->sprite_now = c->sprite_next = false;
      continue;
    }
    if (settled && dot == 0 && c->seen + SMB_LINE_DOTS <= to) {
      /* A whole line, unless sprite 0 could be hit on it. */
      int32_t top = c->oam[0];
      if (line == 261 ? c->oam_address < 8 : c->hit || line < top || line > top + (c->control & 0x20 ? 16 : 8)) {
        c->v = line == 261 ? c->t & 0x7fff : (next_row(c->v) & ~0x41f) | (c->t & 0x41f);
        /* The two tiles the next line starts with. */
        for (int i = 0; i < 2; i++) {
          uint16_t address = (uint16_t)(c->vram[c->v & 0x7ff] << 4 | c->v >> 12 | (c->control & 0x10) << 8);
          if (i) c->shift_low = (uint16_t)(c->tile_low << 8), c->shift_high = (uint16_t)(c->tile_high << 8);
          c->tile_low = rom->chr[address], c->tile_high = rom->chr[address + 8];
          c->v = next_column(c->v);
        }
        c->sprite_now = c->sprite_next = false;
        c->reaching = name_address(c);
        c->oam_address = 0;
        c->seen += SMB_LINE_DOTS;
        continue;
      }
    }
    if (line < 240 || line == 261) draw_dot(c, rom, line, dot);
    c->seen = now;
    /* Turning drawing on or off takes a dot to be seen, and one more. */
    if (c->rendering_last && !c->rendering && line < 240 && dot >= 65 && dot <= 256) c->oam_address++;
    c->rendering_last = c->rendering;
    if (wanted && !c->rendering) c->reaching = c->v & 0x3fff;
    c->rendering = wanted;
    if (c->v_delay && !--c->v_delay) c->v = c->t = c->v_next;
    if (c->v_step) c->v_step = false, step_v(c, c->rendering && (line < 240 || line == 261));
  }
}

INLINE void set_nmi(C *c, bool line) {
  c->nmi_line = line;
  c->nmi_active = true;
}

COLD void run_events(C *c, const smb_rom *rom) {
  while (c->dot >= c->next) {
    switch (c->event) {
    case SMB_EV_FRAME:
      c->odd = !c->odd;
      c->drawn = true;
      break;
    case SMB_EV_POLL:
      c->polled = true;
      break;
    case SMB_EV_VBLANK:
      if (!c->no_vblank) {
        c->vblank = true;
        if (c->control & 0x80) set_nmi(c, true);
      }
      c->no_vblank = false;
      break;
    case SMB_EV_CLEAR_HIT:
      draw_to(c, rom, DOT(261, 0) - 1);
      c->hit = false;
      break;
    case SMB_EV_CLEAR_VBLANK:
      c->vblank = false;
      set_nmi(c, false);
      break;
    case SMB_EV_SKIP:
      draw_to(c, rom, DOT(261, 338));
      if (c->odd && c->rendering) {
        draw_to(c, rom, DOT(261, 340));
        c->dot++;
      }
      break;
    case SMB_EV_WRAP:
      draw_to(c, rom, SMB_FRAME_DOTS - 1);
      c->dot -= SMB_FRAME_DOTS;
      c->seen = -1;
      break;
    }
    c->event = (uint8_t)((c->event + 1) % SMB_EV_COUNT);
    c->next = kEventDot[c->event];
  }
}

/* ---- processor cycles ---- */

COLD void sample_nmi(C *c) {
  c->nmi_ready = c->nmi_need;
  if (c->nmi_line && !c->nmi_last) c->nmi_need = true;
  c->nmi_last = c->nmi_line;
  c->nmi_active = c->nmi_need || c->nmi_ready;
}

/* A cycle is three dots: its access sees the first two done. */
INLINE void cycle_begin(C *c, const smb_rom *rom) {
  c->cycles++;
  c->dot += 2;
  if (UNLIKELY(c->dot >= c->next)) run_events(c, rom);
}

INLINE void cycle_end(C *c, const smb_rom *rom) {
  c->dot++;
  if (UNLIKELY(c->dot >= c->next)) run_events(c, rom);
  if (UNLIKELY(c->nmi_active)) sample_nmi(c);
}

/* ---- registers ---- */

static bool draws(C *c, const smb_rom *rom) {
  draw_to(c, rom, c->dot);
  return c->rendering && (c->dot < DOT(240, 0) || c->dot >= DOT(261, 0));
}

COLD uint8_t read_register(C *c, const smb_rom *rom, uint16_t address) {
  if (address < 0x4000) {
    switch (address & 7) {
    case 2: {
      /* Sprite 0 cannot be hit before the line after its first. */
      if (!c->hit && c->dot >= DOT(c->oam[0] + 1, 0)) draw_to(c, rom, c->dot);
      uint8_t value = (uint8_t)(c->vblank << 7 | c->hit << 6 | (c->bus_ppu & 0x1f));
      c->second_write = false;
      c->vblank = false;
      set_nmi(c, false);
      if (c->dot == SMB_POLL_DOT) c->no_vblank = true;
      return c->bus_ppu = value;
    }
    case 4:
      if (draws(c, rom)) c->missing |= SMB_MISSING_PPU_ACCESS;
      return c->bus_ppu = c->oam[c->oam_address];
    case 7: {
      /* The second of two reads in a row is lost. */
      if (c->data_read && (uint32_t)c->cycles - c->data_read < 2) return c->bus_ppu;
      c->data_read = (uint32_t)c->cycles;
      bool drawing = draws(c, rom);
      uint16_t at = drawing ? c->reaching : c->v & 0x3fff;
      uint8_t value = c->read_buffer;
      c->read_buffer = read_tile(c, rom, at);
      if (at >= 0x3f00) value = (uint8_t)((*palette_at(c, at) & (c->mask & 1 ? 0x30 : 0x3f)) | (c->bus_ppu & 0xc0));
      if (draws_soon(c)) c->v_step = true;
      else step_v(c, false);
      return c->bus_ppu = value;
    }
    default: return c->bus_ppu;
    }
  }
  if (address == 0x4016 || address == 0x4017) {
    int i = address & 1;
    if (c->strobe) {
      c->shift[i] = c->pad[i];
    }
    uint8_t bit = c->shift[i] >> 7;
    c->shift[i] = (uint8_t)(c->shift[i] << 1 | 1);
    c->read_pads = true;
    return (c->bus & 0xe0) | bit;
  }
  if (address == 0x4015) c->missing |= SMB_MISSING_APU_READ;
  return c->bus;
}

COLD void write_register(C *c, const smb_rom *rom, uint16_t address, uint8_t value) {
  if (address < 0x4000) {
    c->bus_ppu = value;
    draw_to(c, rom, c->dot);
    switch (address & 7) {
    case 0:
      c->control = value;
      c->t = (uint16_t)((c->t & ~0xc00) | (value & 3) << 10);
      if (!(value & 0x80)) set_nmi(c, false);
      else if (c->vblank) set_nmi(c, true);
      break;
    case 1: c->mask = value; break;
    case 3: c->oam_address = value; break;
    case 4:
      if (draws(c, rom)) c->missing |= SMB_MISSING_PPU_ACCESS;
      if ((c->oam_address & 3) == 2) value &= 0xe3;
      c->oam[c->oam_address++] = value;
      break;
    case 5:
      if (c->second_write) c->t = (uint16_t)((c->t & ~0x73e0) | (value & 0xf8) << 2 | (value & 7) << 12);
      else c->t = (uint16_t)((c->t & ~0x1f) | value >> 3), c->fine_x = value & 7;
      c->second_write = !c->second_write;
      break;
    case 6:
      if (c->second_write) {
        c->t = (uint16_t)((c->t & ~0xff) | value);
        if (draws_soon(c)) c->v_next = c->t, c->v_delay = 3;
        else c->v = c->t;
      } else c->t = (uint16_t)((c->t & 0xff) | (value & 0x3f) << 8);
      c->second_write = !c->second_write;
      break;
    case 7: {
      /* While it draws, the address it is at gets its own low byte. */
      bool drawing = draws(c, rom);
      uint16_t at = drawing ? c->reaching : c->v & 0x3fff;
      if (at >= 0x3f00) *palette_at(c, at) = value & 0x3f;
      else if (at >= 0x2000) c->vram[at & 0x7ff] = drawing ? (uint8_t)at : value;
      if (draws_soon(c)) c->v_step = true;
      else step_v(c, false);
      break;
    }
    }
    return;
  }
#ifdef SMB_FULL
  record(c, address, value);
#endif
  switch (address) {
  case 0x4014:
    c->dma = true;
    c->dma_page = value;
    break;
  case 0x4015:
    if (value & 0x10) c->missing |= SMB_MISSING_DMC;
    break;
  case 0x4016:
#ifdef SMB_FULL
    if (c->strobe || value & 1) take_pads(c, !(value & 1));
#endif
    if (c->strobe && !(value & 1)) c->shift[0] = c->pad[0], c->shift[1] = c->pad[1];
    c->strobe = value & 1;
    break;
  }
}

static uint8_t peek(C *c, const smb_rom *rom, uint16_t address) {
  if (address < 0x2000) return c->ram[address & 0x7ff];
  if (address >= 0x8000) return rom->prg[address & 0x7fff];
  return read_register(c, rom, address);
}

/* Copies a page to the sprites. It waits for the read after the write that
   asked for it, which it holds up for 513 or 514 cycles. */
COLD void run_dma(C *c, const smb_rom *rom, uint16_t address) {
  c->dma = false;
  cycle_begin(c, rom);
  c->bus = peek(c, rom, address);
  cycle_end(c, rom);
  if (c->cycles & 1) {
    cycle_begin(c, rom);
    cycle_end(c, rom);
  }
  if (c->dma_page >= 0x20 && c->dma_page < 0x80) c->missing |= SMB_MISSING_DMA_SOURCE;
  draw_to(c, rom, c->dot);
  for (int i = 0; i < 256; i++) {
    cycle_begin(c, rom);
    c->bus = peek(c, rom, (uint16_t)(c->dma_page << 8 | i));
    cycle_end(c, rom);
    cycle_begin(c, rom);
    uint8_t value = c->bus;
    if ((c->oam_address & 3) == 2) value &= 0xe3;
    c->oam[c->oam_address++] = value;
    cycle_end(c, rom);
  }
  c->bus_ppu = c->bus;
}

/* The processor while it runs: its registers, with the flags apart. Most
   instructions run with nothing due to happen: "fast" counts their cycles in n
   and settles them later, but before a register of the console is touched.
   "room" is how many cycles there are until something may happen. */
typedef struct cpu {
  uint16_t pc;
  uint8_t a, x, y, sp, bus;
  uint8_t p;                /* without the three that follow */
  uint8_t sign, zero, carry; /* bit 7 is N, 0 is Z, 1 is C */
  bool jammed;
  int n, room;
} cpu;

INLINE uint8_t flags(const cpu *r) {
  return (uint8_t)(r->p | (r->sign & FN) | (r->zero ? 0 : FZ) | r->carry);
}
INLINE void set_flags(cpu *r, uint8_t p) {
  r->p = p & (uint8_t)~(FN | FZ | FC);
  r->sign = p & FN;
  r->zero = !(p & FZ);
  r->carry = p & FC;
}
INLINE cpu take(const C *c) {
  cpu r = {.pc = c->pc, .a = c->a, .x = c->x, .y = c->y, .sp = c->sp, .bus = c->bus, .jammed = c->jammed};
  set_flags(&r, c->p);
  return r;
}
INLINE void give(C *c, const cpu *r) {
  c->pc = r->pc, c->a = r->a, c->x = r->x, c->y = r->y, c->sp = r->sp, c->bus = r->bus, c->jammed = r->jammed;
  c->p = flags(r);
}

INLINE void settle(C *c, cpu *r) {
  c->cycles += (uint64_t)r->n;
  c->dot += r->n * 3;
  if (UNLIKELY(c->nmi_active))
    for (int i = 0; i < r->n; i++) sample_nmi(c);
  r->n = 0;
}

INLINE uint8_t rd(C *c, const smb_rom *rom, const bool fast, cpu *r, uint16_t address) {
  uint8_t value;
  if (fast) {
    if (address < 0x2000) value = c->ram[address & 0x7ff];
    else if (address >= 0x8000) value = rom->prg[address & 0x7fff];
    else {
      settle(c, r);
      r->room = 0;
      c->cycles++;
      c->dot += 2;
      c->bus = r->bus;
      value = read_register(c, rom, address);
      r->bus = value;
      c->dot++;
      if (c->nmi_active) sample_nmi(c);
      return value;
    }
    r->n++;
    r->bus = value;
    return value;
  }
  c->bus = r->bus;
  if (UNLIKELY(c->dma)) run_dma(c, rom, address);
  cycle_begin(c, rom);
  value = peek(c, rom, address);
  r->bus = value;
  cycle_end(c, rom);
  return value;
}

INLINE void wr(C *c, const smb_rom *rom, const bool fast, cpu *r, uint16_t address, uint8_t value) {
  r->bus = value;
  if (fast) {
    if (address < 0x2000) {
      c->ram[address & 0x7ff] = value;
    } else if (address < 0x8000) {
      settle(c, r);
      r->room = 0;
      c->cycles++;
      c->dot += 2;
      write_register(c, rom, address, value);
      c->dot++;
      if (c->nmi_active) sample_nmi(c);
      return;
    }
    r->n++;
    return;
  }
  cycle_begin(c, rom);
  if (address < 0x2000) {
    if (UNLIKELY(c->polled) && c->late_count < 3) {
      c->late_address[c->late_count] = address & 0x7ff;
      c->late_value[c->late_count++] = c->ram[address & 0x7ff];
    }
    c->ram[address & 0x7ff] = value;
  } else if (address < 0x8000) {
    write_register(c, rom, address, value);
  }
  cycle_end(c, rom);
}

/* ---- processor ---- */

#define RD(address) rd(c, rom, fast, r, (uint16_t)(address))
#define WR(address, value) wr(c, rom, fast, r, (uint16_t)(address), (uint8_t)(value))
#define NEXT() RD(r->pc++)
#define PUSH(value) (WR(0x100 | r->sp, value), r->sp--)
#define POP() (r->sp++, RD(0x100 | r->sp))

INLINE uint8_t nz(cpu *r, uint8_t value) { return r->sign = r->zero = value; }

INLINE void add(cpu *r, uint8_t value) {
  unsigned sum = r->a + value + r->carry;
  r->p = (uint8_t)((r->p & ~FV) | ((~(r->a ^ value) & (r->a ^ sum) & 0x80) >> 1));
  r->carry = sum > 0xff;
  r->a = nz(r, (uint8_t)sum);
}

INLINE void compare(cpu *r, uint8_t a, uint8_t value) {
  r->carry = a >= value;
  nz(r, (uint8_t)(a - value));
}

INLINE uint8_t asl(cpu *r, uint8_t v) { return r->carry = v >> 7, nz(r, (uint8_t)(v << 1)); }
INLINE uint8_t lsr(cpu *r, uint8_t v) { return r->carry = v & 1, nz(r, v >> 1); }
INLINE uint8_t rol(cpu *r, uint8_t v) {
  uint8_t in = r->carry;
  return r->carry = v >> 7, nz(r, (uint8_t)(v << 1 | in));
}
INLINE uint8_t ror(cpu *r, uint8_t v) {
  uint8_t in = r->carry;
  return r->carry = v & 1, nz(r, (uint8_t)(v >> 1 | in << 7));
}

/* Addressing. "stores" also covers read-modify-write: those always spend the
   cycle that fixes the address up, reads only when it crosses a page. */
INLINE uint16_t at_zero_x(C *c, const smb_rom *rom, const bool fast, cpu *r, uint8_t index) {
  uint8_t base = NEXT();
  RD(base);
  return (uint8_t)(base + index);
}
INLINE uint16_t at_absolute(C *c, const smb_rom *rom, const bool fast, cpu *r) {
  uint8_t low = NEXT();
  return (uint16_t)(NEXT() << 8 | low);
}
INLINE uint16_t indexed(C *c, const smb_rom *rom, const bool fast, cpu *r, uint16_t base, uint8_t index, bool stores) {
  uint16_t address = (uint16_t)(base + index);
  uint16_t wrong = (uint16_t)((base & 0xff00) | (address & 0xff));
  if (stores || wrong != address) RD(wrong);
  return address;
}
INLINE uint16_t pointer(C *c, const smb_rom *rom, const bool fast, cpu *r, uint8_t zero) {
  uint8_t low = RD(zero);
  return (uint16_t)(RD((uint8_t)(zero + 1)) << 8 | low);
}
INLINE uint16_t at_pointer_x(C *c, const smb_rom *rom, const bool fast, cpu *r) {
  uint8_t zero = NEXT();
  RD(zero);
  return pointer(c, rom, fast, r, (uint8_t)(zero + r->x));
}
INLINE uint16_t at_pointer_y(C *c, const smb_rom *rom, const bool fast, cpu *r, bool stores) {
  uint16_t base = pointer(c, rom, fast, r, NEXT());
  return indexed(c, rom, fast, r, base, r->y, stores);
}

INLINE void branch(C *c, const smb_rom *rom, const bool fast, cpu *r, bool taken) {
  int8_t offset = (int8_t)NEXT();
  if (!taken) return;
  RD(r->pc);
  uint16_t target = (uint16_t)(r->pc + offset);
  if ((target ^ r->pc) & 0xff00) RD((r->pc & 0xff00) | (target & 0xff));
  r->pc = target;
}

INLINE void interrupt(C *c, const smb_rom *rom, cpu *r) {
  const bool fast = false;
  RD(r->pc);
  RD(r->pc);
  PUSH(r->pc >> 8);
  PUSH(r->pc);
  c->nmi_need = false;
  PUSH(flags(r) | FU);
  r->p |= FI;
  uint8_t low = RD(0xfffa);
  r->pc = (uint16_t)(RD(0xfffb) << 8 | low);
}

/* The stores that mix the address into the value. */
INLINE void store_masked(C *c, const smb_rom *rom, const bool fast, cpu *r, uint16_t base, uint8_t index, uint8_t value) {
  uint16_t address = (uint16_t)(base + index);
  bool crossed = (address ^ base) & 0xff00;
  RD((base & 0xff00) | (address & 0xff));
  uint8_t high = (uint8_t)(address >> 8), low = (uint8_t)address;
  if (crossed) high &= value;
  WR(high << 8 | low, value & (uint8_t)((base >> 8) + 1));
}

#define ZP NEXT()
#define ZPX at_zero_x(c, rom, fast, r, r->x)
#define ZPY at_zero_x(c, rom, fast, r, r->y)
#define AB at_absolute(c, rom, fast, r)
#define ABX indexed(c, rom, fast, r, at_absolute(c, rom, fast, r), r->x, false)
#define ABY indexed(c, rom, fast, r, at_absolute(c, rom, fast, r), r->y, false)
#define ABXW indexed(c, rom, fast, r, at_absolute(c, rom, fast, r), r->x, true)
#define ABYW indexed(c, rom, fast, r, at_absolute(c, rom, fast, r), r->y, true)
#define IX at_pointer_x(c, rom, fast, r)
#define IY at_pointer_y(c, rom, fast, r, false)
#define IYW at_pointer_y(c, rom, fast, r, true)

#define LOADS(op, zp, zpx, ab, abx, aby, ix, iy, imm)                                                                  \
  case imm: { uint8_t v = NEXT(); op; } break;                                                                         \
  case zp: { uint8_t v = RD(ZP); op; } break;                                                                          \
  case zpx: { uint8_t v = RD(ZPX); op; } break;                                                                        \
  case ab: { uint8_t v = RD(AB); op; } break;                                                                          \
  case abx: { uint8_t v = RD(ABX); op; } break;                                                                        \
  case aby: { uint8_t v = RD(ABY); op; } break;                                                                        \
  case ix: { uint8_t v = RD(IX); op; } break;                                                                          \
  case iy: { uint8_t v = RD(IY); op; } break;
#define MODIFY(mode, op)                                                                                               \
  { uint16_t at = mode; uint8_t v = RD(at); WR(at, v); op; WR(at, v); } break;
#define MODIFIES(op, zp, zpx, ab, abx)                                                                                 \
  case zp: MODIFY(ZP, op) case zpx: MODIFY(ZPX, op) case ab: MODIFY(AB, op) case abx: MODIFY(ABXW, op)
#define MODIFIES_ALL(op, zp, zpx, ab, abx, aby, ix, iy)                                                                \
  MODIFIES(op, zp, zpx, ab, abx) case aby: MODIFY(ABYW, op) case ix: MODIFY(IX, op) case iy: MODIFY(IYW, op)

INLINE void execute(C *c, const smb_rom *rom, const bool fast, cpu *r) {
  uint8_t op = NEXT();
  switch (op) {
  LOADS(r->a = nz(r, v), 0xa5, 0xb5, 0xad, 0xbd, 0xb9, 0xa1, 0xb1, 0xa9)
  LOADS(add(r, v), 0x65, 0x75, 0x6d, 0x7d, 0x79, 0x61, 0x71, 0x69)
  LOADS(add(r, (uint8_t)~v), 0xe5, 0xf5, 0xed, 0xfd, 0xf9, 0xe1, 0xf1, 0xe9)
  LOADS(compare(r, r->a, v), 0xc5, 0xd5, 0xcd, 0xdd, 0xd9, 0xc1, 0xd1, 0xc9)
  LOADS(r->a = nz(r, r->a & v), 0x25, 0x35, 0x2d, 0x3d, 0x39, 0x21, 0x31, 0x29)
  LOADS(r->a = nz(r, r->a | v), 0x05, 0x15, 0x0d, 0x1d, 0x19, 0x01, 0x11, 0x09)
  LOADS(r->a = nz(r, r->a ^ v), 0x45, 0x55, 0x4d, 0x5d, 0x59, 0x41, 0x51, 0x49)
  case 0xa2: r->x = nz(r, NEXT()); break;
  case 0xa6: r->x = nz(r, RD(ZP)); break;
  case 0xb6: r->x = nz(r, RD(ZPY)); break;
  case 0xae: r->x = nz(r, RD(AB)); break;
  case 0xbe: r->x = nz(r, RD(ABY)); break;
  case 0xa0: r->y = nz(r, NEXT()); break;
  case 0xa4: r->y = nz(r, RD(ZP)); break;
  case 0xb4: r->y = nz(r, RD(ZPX)); break;
  case 0xac: r->y = nz(r, RD(AB)); break;
  case 0xbc: r->y = nz(r, RD(ABX)); break;
  case 0xe0: compare(r, r->x, NEXT()); break;
  case 0xe4: compare(r, r->x, RD(ZP)); break;
  case 0xec: compare(r, r->x, RD(AB)); break;
  case 0xc0: compare(r, r->y, NEXT()); break;
  case 0xc4: compare(r, r->y, RD(ZP)); break;
  case 0xcc: compare(r, r->y, RD(AB)); break;
  case 0x24: case 0x2c: {
    uint8_t v = RD(op == 0x24 ? ZP : AB);
    r->p = (uint8_t)((r->p & ~FV) | (v & FV));
    r->sign = v;
    r->zero = v & r->a;
  } break;

  case 0x85: { uint16_t at = ZP; WR(at, r->a); } break;
  case 0x95: { uint16_t at = ZPX; WR(at, r->a); } break;
  case 0x8d: { uint16_t at = AB; WR(at, r->a); } break;
  case 0x9d: { uint16_t at = ABXW; WR(at, r->a); } break;
  case 0x99: { uint16_t at = ABYW; WR(at, r->a); } break;
  case 0x81: { uint16_t at = IX; WR(at, r->a); } break;
  case 0x91: { uint16_t at = IYW; WR(at, r->a); } break;
  case 0x86: { uint16_t at = ZP; WR(at, r->x); } break;
  case 0x96: { uint16_t at = ZPY; WR(at, r->x); } break;
  case 0x8e: { uint16_t at = AB; WR(at, r->x); } break;
  case 0x84: { uint16_t at = ZP; WR(at, r->y); } break;
  case 0x94: { uint16_t at = ZPX; WR(at, r->y); } break;
  case 0x8c: { uint16_t at = AB; WR(at, r->y); } break;

  MODIFIES(v = asl(r, v), 0x06, 0x16, 0x0e, 0x1e)
  MODIFIES(v = lsr(r, v), 0x46, 0x56, 0x4e, 0x5e)
  MODIFIES(v = rol(r, v), 0x26, 0x36, 0x2e, 0x3e)
  MODIFIES(v = ror(r, v), 0x66, 0x76, 0x6e, 0x7e)
  MODIFIES(v = nz(r, (uint8_t)(v + 1)), 0xe6, 0xf6, 0xee, 0xfe)
  MODIFIES(v = nz(r, (uint8_t)(v - 1)), 0xc6, 0xd6, 0xce, 0xde)
  case 0x0a: RD(r->pc); r->a = asl(r, r->a); break;
  case 0x4a: RD(r->pc); r->a = lsr(r, r->a); break;
  case 0x2a: RD(r->pc); r->a = rol(r, r->a); break;
  case 0x6a: RD(r->pc); r->a = ror(r, r->a); break;

  case 0xaa: RD(r->pc); r->x = nz(r, r->a); break;
  case 0xa8: RD(r->pc); r->y = nz(r, r->a); break;
  case 0x8a: RD(r->pc); r->a = nz(r, r->x); break;
  case 0x98: RD(r->pc); r->a = nz(r, r->y); break;
  case 0xba: RD(r->pc); r->x = nz(r, r->sp); break;
  case 0x9a: RD(r->pc); r->sp = r->x; break;
  case 0xe8: RD(r->pc); r->x = nz(r, (uint8_t)(r->x + 1)); break;
  case 0xc8: RD(r->pc); r->y = nz(r, (uint8_t)(r->y + 1)); break;
  case 0xca: RD(r->pc); r->x = nz(r, (uint8_t)(r->x - 1)); break;
  case 0x88: RD(r->pc); r->y = nz(r, (uint8_t)(r->y - 1)); break;
  case 0x18: RD(r->pc); r->carry = 0; break;
  case 0x38: RD(r->pc); r->carry = 1; break;
  case 0x58: RD(r->pc); r->p &= (uint8_t)~FI; c->missing |= SMB_MISSING_IRQ; break;
  case 0x78: RD(r->pc); r->p |= FI; break;
  case 0xb8: RD(r->pc); r->p &= (uint8_t)~FV; break;
  case 0xd8: RD(r->pc); r->p &= (uint8_t)~FD; break;
  case 0xf8: RD(r->pc); r->p |= FD; break;

  case 0x10: branch(c, rom, fast, r, !(r->sign & FN)); break;
  case 0x30: branch(c, rom, fast, r, r->sign & FN); break;
  case 0x50: branch(c, rom, fast, r, !(r->p & FV)); break;
  case 0x70: branch(c, rom, fast, r, r->p & FV); break;
  case 0x90: branch(c, rom, fast, r, !r->carry); break;
  case 0xb0: branch(c, rom, fast, r, r->carry); break;
  case 0xd0: branch(c, rom, fast, r, r->zero); break;
  case 0xf0: branch(c, rom, fast, r, !r->zero); break;

  case 0x4c: {
    uint16_t from = (uint16_t)(r->pc - 1);
    r->pc = AB;
    /* The game waits for the next frame in an instruction that jumps to
       itself: go to the last round of it before anything happens. */
    if (r->pc == from && !c->nmi_active && !c->polled && !c->drawn) {
      if (fast) settle(c, r), r->room = 0;
      int32_t rounds = (c->next - c->dot) / 9 - 1;
      if (rounds > 0) c->dot += rounds * 9, c->cycles += (uint64_t)(rounds * 3);
    }
  } break;
  case 0x6c: {
    uint16_t at = AB;
    uint8_t low = RD(at);
    r->pc = (uint16_t)(RD((at & 0xff00) | ((at + 1) & 0xff)) << 8 | low);
  } break;
  case 0x20: {
    uint8_t low = NEXT();
    RD(0x100 | r->sp);
    PUSH(r->pc >> 8);
    PUSH(r->pc);
    uint8_t high = NEXT();
    r->pc = (uint16_t)(high << 8 | low);
  } break;
  case 0x60: {
    RD(r->pc);
    RD(0x100 | r->sp);
    uint8_t low = POP();
    r->pc = (uint16_t)(POP() << 8 | low);
    RD(r->pc);
    r->pc++;
  } break;
  case 0x40: {
    RD(r->pc);
    RD(0x100 | r->sp);
    set_flags(r, POP() & (uint8_t)~(FB | FU));
    uint8_t low = POP();
    r->pc = (uint16_t)(POP() << 8 | low);
    if (!(r->p & FI)) c->missing |= SMB_MISSING_IRQ;
  } break;
  case 0x00: {
    RD(r->pc);
    r->pc++;
    PUSH(r->pc >> 8);
    PUSH(r->pc);
    bool nmi = c->nmi_need;
    c->nmi_need = false;
    PUSH(flags(r) | FB | FU);
    r->p |= FI;
    uint16_t vector = nmi ? 0xfffa : 0xfffe;
    uint8_t low = RD(vector);
    r->pc = (uint16_t)(RD(vector + 1) << 8 | low);
    c->nmi_ready = false;
  } break;
  case 0x48: RD(r->pc); PUSH(r->a); break;
  case 0x08: RD(r->pc); PUSH(flags(r) | FB | FU); break;
  case 0x68: RD(r->pc); RD(0x100 | r->sp); r->a = nz(r, POP()); break;
  case 0x28:
    RD(r->pc);
    RD(0x100 | r->sp);
    set_flags(r, POP() & (uint8_t)~(FB | FU));
    if (!(r->p & FI)) c->missing |= SMB_MISSING_IRQ;
    break;

  /* The instructions the processor has without meaning to. */
  case 0xea: case 0x1a: case 0x3a: case 0x5a: case 0x7a: case 0xda: case 0xfa: RD(r->pc); break;
  case 0x80: case 0x82: case 0x89: case 0xc2: case 0xe2: NEXT(); break;
  case 0x04: case 0x44: case 0x64: RD(ZP); break;
  case 0x14: case 0x34: case 0x54: case 0x74: case 0xd4: case 0xf4: RD(ZPX); break;
  case 0x0c: RD(AB); break;
  case 0x1c: case 0x3c: case 0x5c: case 0x7c: case 0xdc: case 0xfc: RD(ABX); break;
  MODIFIES_ALL(v = asl(r, v); r->a = nz(r, r->a | v), 0x07, 0x17, 0x0f, 0x1f, 0x1b, 0x03, 0x13)
  MODIFIES_ALL(v = rol(r, v); r->a = nz(r, r->a & v), 0x27, 0x37, 0x2f, 0x3f, 0x3b, 0x23, 0x33)
  MODIFIES_ALL(v = lsr(r, v); r->a = nz(r, r->a ^ v), 0x47, 0x57, 0x4f, 0x5f, 0x5b, 0x43, 0x53)
  MODIFIES_ALL(v = ror(r, v); add(r, v), 0x67, 0x77, 0x6f, 0x7f, 0x7b, 0x63, 0x73)
  MODIFIES_ALL(v--; compare(r, r->a, v), 0xc7, 0xd7, 0xcf, 0xdf, 0xdb, 0xc3, 0xd3)
  MODIFIES_ALL(v++; add(r, (uint8_t)~v), 0xe7, 0xf7, 0xef, 0xff, 0xfb, 0xe3, 0xf3)
  case 0xeb: add(r, (uint8_t)~NEXT()); break;
  case 0xa7: r->a = r->x = nz(r, RD(ZP)); break;
  case 0xb7: r->a = r->x = nz(r, RD(ZPY)); break;
  case 0xaf: r->a = r->x = nz(r, RD(AB)); break;
  case 0xbf: r->a = r->x = nz(r, RD(ABY)); break;
  case 0xa3: r->a = r->x = nz(r, RD(IX)); break;
  case 0xb3: r->a = r->x = nz(r, RD(IY)); break;
  case 0xab: r->a = r->x = nz(r, NEXT()); break;
  case 0x87: { uint16_t at = ZP; WR(at, r->a & r->x); } break;
  case 0x97: { uint16_t at = ZPY; WR(at, r->a & r->x); } break;
  case 0x8f: { uint16_t at = AB; WR(at, r->a & r->x); } break;
  case 0x83: { uint16_t at = IX; WR(at, r->a & r->x); } break;
  case 0x0b: case 0x2b: r->a = nz(r, r->a & NEXT()); r->carry = r->sign >> 7; break;
  case 0x4b: r->a = lsr(r, r->a & NEXT()); break;
  case 0x6b: {
    uint8_t v = r->a & NEXT();
    r->a = nz(r, (uint8_t)(v >> 1 | r->carry << 7));
    r->carry = r->a >> 6 & 1;
    r->p = (uint8_t)((r->p & ~FV) | ((r->a >> 6 ^ r->a >> 5) & 1 ? FV : 0));
  } break;
  case 0xcb: {
    uint8_t v = NEXT(), both = r->a & r->x;
    compare(r, both, v);
    r->x = (uint8_t)(both - v);
  } break;
  case 0x8b: r->a = nz(r, (r->a | 0xee) & r->x & NEXT()); break;
  case 0xbb: r->a = r->x = r->sp = nz(r, RD(ABY) & r->sp); break;
  case 0x9c: { uint16_t base = AB; store_masked(c, rom, fast, r, base, r->x, r->y); } break;
  case 0x9e: { uint16_t base = AB; store_masked(c, rom, fast, r, base, r->y, r->x); } break;
  case 0x9f: { uint16_t base = AB; store_masked(c, rom, fast, r, base, r->y, r->a & r->x); } break;
  case 0x9b: { uint16_t base = AB; store_masked(c, rom, fast, r, base, r->y, r->a & r->x); r->sp = r->a & r->x; } break;
  case 0x93: { uint16_t base = pointer(c, rom, fast, r, NEXT()); store_masked(c, rom, fast, r, base, r->y, r->a & r->x); } break;
  default: /* the rest stop the processor until a reset */
    r->pc--;
    r->jammed = true;
    r->room = 0;
    return;
  }
}

/* The longest an instruction can take, and one more. */
enum { LONGEST = 9 };

/* One instruction, or the entry into the interrupt that is due. */
COLD void step(C *c, const smb_rom *rom) {
  if (UNLIKELY(c->jammed)) {
    cycle_begin(c, rom);
    cycle_end(c, rom);
    return;
  }
  cpu r = take(c);
  if (UNLIKELY(c->nmi_ready)) interrupt(c, rom, &r);
  else execute(c, rom, false, &r);
  give(c, &r);
}

/* Instructions for as long as nothing is due. */
COLD void run_fast(C *c, const smb_rom *rom) {
  cpu r = take(c);
  r.room = (c->next - c->dot - 1) / 3 - LONGEST + 1;
  while (r.n < r.room) execute(c, rom, true, &r);
  settle(c, &r);
  give(c, &r);
}

INLINE bool is_quiet(const C *c) { return !c->nmi_active && !c->dma && !c->jammed && c->dot + LONGEST * 3 < c->next; }

static void run(C *c, const smb_rom *rom, const bool *flag) {
  while (!*flag) {
    if (is_quiet(c)) run_fast(c, rom);
    else step(c, rom);
  }
}

#ifndef SMB_FULL

/* ---- for the backends ---- */

void smb_console_step(C *c, const smb_rom *rom) { step(c, rom); }

void smb_console_elapse(C *c, const smb_rom *rom, int cycles) {
  if (UNLIKELY(c->dma) && cycles) run_dma(c, rom, 0x8000);
  c->cycles += (uint64_t)cycles;
  c->dot += cycles * 3;
  if (UNLIKELY(c->dot >= c->next)) run_events(c, rom);
  for (int i = 0; c->nmi_active && i < cycles && i < 4; i++) sample_nmi(c);
}

uint8_t smb_console_read(C *c, const smb_rom *rom, uint16_t address) {
  cpu r = take(c);
  uint8_t value = rd(c, rom, false, &r, address);
  c->bus = r.bus;
  return value;
}

void smb_console_write(C *c, const smb_rom *rom, uint16_t address, uint8_t value) {
  cpu r = take(c);
  wr(c, rom, false, &r, address, value);
  c->bus = r.bus;
}

#endif

/* ---- power, reset, ticks ---- */

static void start(C *c, const smb_rom *rom) {
  c->pc = (uint16_t)(rom->prg[0x7ffd] << 8 | rom->prg[0x7ffc]);
  c->cycles = (uint64_t)-1;
  c->dot = 1 + c->alignment;
  c->event = SMB_EV_FRAME;
  c->next = kEventDot[SMB_EV_FRAME];
  c->odd = true;
  c->seen = -1;
  c->control = c->mask = c->oam_address = c->bus_ppu = c->read_buffer = 0;
  c->second_write = c->rendering = c->rendering_last = c->no_vblank = false;
  c->fine_x = c->v_delay = 0;
  c->v_step = false;
  c->t = 0;
  c->shift_low = c->shift_high = 0;
  c->tile_low = c->tile_high = 0;
  c->sprite_now = c->sprite_next = false;
  c->nmi_line = c->nmi_last = c->nmi_need = c->nmi_ready = c->nmi_active = false;
  c->dma = c->jammed = false;
  c->polled = false;
  c->late_count = 0;
  for (int i = 0; i < 8; i++) {
    cycle_begin(c, rom);
    cycle_end(c, rom);
  }
}

static void power_on(C *c, const smb_rom *rom, const uint8_t *ram, int alignment) {
  memset(c, 0, sizeof *c);
  c->alignment = (uint8_t)alignment;
  if (ram) memcpy(c->ram, ram, sizeof c->ram);
  c->sp = 0xfd;
  c->p = FI;
  start(c, rom);
  run(c, rom, &c->polled);
}

void smb_console_init(C *c, const smb_rom *rom, const uint8_t *ram) { power_on(c, rom, ram, 0); }

const bool *smb_console_begin(C *c, smb_input input) {
  c->pad[0] = input.pad[0];
  c->pad[1] = input.pad[1];
  c->read_pads = c->drawn = c->polled = false;
  c->late_count = 0;
  return input.reset ? &c->drawn : &c->polled;
}

/* The button takes effect as the last line has been drawn. */
void smb_console_end(C *c, const smb_rom *rom, smb_input input) {
  if (!input.reset) return;
  c->sp -= 3;
  c->p |= FI;
  start(c, rom);
  run(c, rom, &c->polled);
}

void smb_console_tick(C *c, const smb_rom *rom, smb_input input) {
  run(c, rom, smb_console_begin(c, input));
  smb_console_end(c, rom, input);
}

#ifndef SMB_FULL
void smb_world_init_aligned(smb_world *world, const smb_rom *rom, const uint8_t *ram, int alignment) {
  power_on(world, rom, ram, alignment);
}

void smb_world_ram_at_tick(const smb_world *world, uint8_t *ram) {
  memcpy(ram, world->ram, sizeof world->ram);
  for (int i = world->late_count; i-- > 0;) ram[world->late_address[i]] = world->late_value[i];
}
#endif
