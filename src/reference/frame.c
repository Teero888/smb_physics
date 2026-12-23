/* The interrupt that is the whole game, and the small routines all of it uses. */
#include "code.h"

/* The table's address is taken off the stack, so its owner's caller is where
   the routine it leads to returns to. */
u16 jump_table(G *g, u16 from, u8 index) {
  call_push(g, (u16)(from + 2));
  T(43);
  Z(4) = pop(g);
  Z(5) = pop(g);
  u8 y = (u8)(index << 1);
  Z(6) = load(g, 4, ++y);
  Z(7) = load(g, 4, ++y);
  return pointer(g, 6);
}

void set_scroll(G *g, u8 value) {
  T(4);
  port_write(g, 0x2005, value);
  T(4);
  port_write(g, 0x2005, value);
  T(6);
}

static void set_control(G *g, u8 value) {
  T(4);
  port_write(g, 0x2000, value);
  T(10);
  R(PPU_CONTROL) = value;
}

static void set_address(G *g, u8 value) { port_write(g, 0x2006, value); }

/* Writes what the pointer at 0 leads to: runs of an address, a length with
   two flags, and bytes. A zero ends them. */
static void upload(G *g) {
  for (;;) {
    T(4);
    port_read(g, 0x2002);
    T(9);
    u8 y = 0, a = load(g, 0, y);
    if (!a) break;
    T(1);
    T(4);
    set_address(g, a);
    T(11);
    a = load(g, 0, ++y);
    set_address(g, a);
    T(28);
    a = load(g, 0, ++y);
    push(g, (u8)(a << 1));
    u8 control = R(PPU_CONTROL) | 4;
    if (a & 0x80) T(-1);
    else control &= 0xfb;
    CALL(0x8ea9, set_control(g, control));
    T(14);
    a = pop(g);
    bool repeat = a & 0x80;
    a = (u8)(a << 1);
    if (repeat) a |= 2, y++, T(4);
    else T(1);
    repeat = a >> 1 & 1;
    u8 left = a >> 2;
    do {
      if (repeat) T(3);
      else T(4), y++;
      T(9);
      a = load(g, 0, y);
      port_write(g, 0x2007, a);
      T(5);
    } while (--left);
    T(-1);
    T(24);
    u16 end = (u16)(pointer(g, 0) + y + 1);
    Z(0) = (u8)end;
    Z(1) = (u8)(end >> 8);
    set_address(g, 0x3f);
    for (int i = 0; i < 3; i++) {
      T(i ? 4 : 6);
      set_address(g, 0);
    }
  }
  set_scroll(g, 0);
}

static void clear_screen(G *g, u8 high) {
  T(4);
  port_write(g, 0x2006, high);
  T(6);
  port_write(g, 0x2006, 0);
  T(6);
  for (int x = 4, y = 0xc0; x; x--) {
    do {
      T(4);
      port_write(g, 0x2007, 0x24);
      y = (y - 1) & 0xff;
      T(5);
    } while (y);
    T(4);
  }
  T(-1);
  T(12);
  R(UPLOAD1_AT) = 0;
  R(UPLOAD1) = 0;
  for (int y = 64; y; y--) {
    T(4);
    port_write(g, 0x2007, 0);
    T(5);
  }
  T(-1);
  T(11);
  R(SCROLL_X) = 0;
  R(SCROLL_Y) = 0;
  set_scroll(g, 0);
}

void clear_screens(G *g) {
  T(4);
  port_read(g, 0x2002);
  T(14);
  CALL(0x8e23, set_control(g, (R(PPU_CONTROL) | 0x10) & 0xf0));
  T(8);
  CALL(0x8e28, clear_screen(g, 0x24));
  T(2);
  clear_screen(g, 0x20);
}

/* Start and select only count when they were not held before. */
static u8 read_pad(G *g, u8 a, u8 x) {
  T(2);
  bool carry = false;
  for (int i = 0; i < 8; i++) {
    T(7);
    push(g, a);
    g->w->bus = 0x40;
    u8 bits = port_read(g, 0x4016 + x);
    T(21);
    Z(0) = bits;
    bits = bits >> 1 | bits;
    carry = bits & 1;
    a = pop(g);
    a = (u8)(a << 1 | carry);
  }
  T(-1);
  T(16);
  R(PADS + x) = a;
  push(g, a);
  if (a & 0x30 & R(PADS_HELD + x)) {
    T(17);
    R(PADS + x) = a = pop(g) & 0xcf;
  } else {
    T(16);
    R(PADS_HELD + x) = a = pop(g);
  }
  return a;
}

static void read_pads(G *g) {
  T(6);
  port_write(g, 0x4016, 1);
  T(8);
  port_write(g, 0x4016, 0);
  T(6);
  u8 a;
  CALL(0x8e66, a = read_pad(g, 0, 0));
  T(2);
  read_pad(g, a, 1);
}

static void pause(G *g) {
  T(8);
  u8 mode = R(MODE);
  if (mode == 2) {
    T(1);
  } else {
    T(4);
    if (mode != 1) return T(7);
    T(8);
    if (R(MODE_TASK) != 3) return T(7);
  }
  T(6);
  if (R(PAUSE_TIMER)) {
    T(12);
    R(PAUSE_TIMER)--;
    return;
  }
  T(9);
  u8 paused;
  if (R(PADS) & SMB_START) {
    T(8);
    if (R(PAUSED) & 0x80) return T(7);
    T(24);
    R(PAUSE_TIMER) = 0x2b;
    paused = R(PAUSED);
    Z(PAUSE_SOUND) = paused + 1;
    paused = (paused ^ 1) | 0x80;
  } else {
    T(7);
    paused = R(PAUSED) & 0x7f;
  }
  T(10);
  R(PAUSED) = paused;
}

/* Objects take turns at the sprites the console draws first. */
static void shuffle_sprites(G *g) {
  T(11);
  Z(0) = 0x28;
  for (int x = 14; x >= 0; x--) {
    T(9);
    u8 at = R(SPRITES_AT + x);
    if (at >= 0x28) {
      T(17);
      int sum = at + table(g, SHUFFLE_BY, R(SHUFFLE_AT));
      if (sum > 0xff) sum = (sum & 0xff) + 0x28, T(5);
      else T(1);
      R(SPRITES_AT + x) = (u8)sum;
    } else {
      T(1);
    }
    T(5);
  }
  T(-1);
  T(18);
  u8 next = R(SHUFFLE_AT) + 1;
  if (next == 3) next = 0, T(2);
  else T(1);
  R(SHUFFLE_AT) = next;
  for (int x = 8, y = 2; y >= 0; x -= 3, y--) {
    T(39);
    u8 at = R(SPRITES_AT + 5 + y);
    R(MISC_SPRITES_AT - 2 + x) = at;
    R(MISC_SPRITES_AT - 1 + x) = at + 8;
    R(MISC_SPRITES_AT + x) = at + 16;
  }
  T(-2);
  T(6);
}

static void hide_from(G *g, u8 first) {
  T(2);
  u8 y = first;
  do {
    R(SPRITE_Y + y) = 0xf8;
    y += 4;
    T(16);
  } while (y);
  T(-1);
  T(6);
}
void hide_sprites(G *g) {
  T(6);
  hide_from(g, 0);
}
static void hide_moving_sprites(G *g) {
  T(2);
  hide_from(g, 4);
}

/* One number of the status bar: coins and score by player, top score, clock. */
static void draw_number(G *g, u8 which) {
  T(10);
  u8 a = (which + 1) & 0xf;
  if (a >= 6) return T(7);
  T(67);
  push(g, a);
  u8 kind = (u8)(a << 1), at = R(UPLOAD1_AT), row = 0x20;
  if (!kind) row = 0x22, T(2);
  else T(1);
  R(UPLOAD1 + at) = row;
  R(UPLOAD1 + 1 + at) = ROM(0x8ef4 + kind);
  u8 length = ROM(0x8ef5 + kind);
  R(UPLOAD1 + 2 + at) = length;
  Z(3) = length;
  Z(2) = at;
  a = pop(g);
  u8 y = ROM(0x8f00 + a) - length;
  do {
    T(21);
    R(UPLOAD1 + 3 + at) = table(g, TOP_SCORE, y);
    at++, y++;
  } while (--Z(3));
  T(-1);
  T(23);
  R(UPLOAD1 + 3 + at) = 0;
  R(UPLOAD1_AT) = at + 3;
}

void draw_numbers(G *g, u8 which) {
  T(9);
  Z(0) = which;
  CALL(0x8f08, draw_number(g, which));
  T(11);
  draw_number(g, Z(0) >> 4);
}

/* Adds the six digits at DIGIT_CHANGE to the ones that end at y. */
void add_digits(G *g, u8 y) {
  T(8);
  if (R(MODE)) {
    T(2);
    for (int x = 5; x >= 0; x--, y--) {
      T(12);
      u8 digit = R(DIGIT_CHANGE + x) + table(g, TOP_SCORE, y);
      if (digit & 0x80) {
        T(13);
        R(DIGIT_CHANGE - 1 + x)--;
        digit = 9;
      } else {
        T(4);
        if (digit >= 10) {
          T(15);
          digit -= 10;
          R(DIGIT_CHANGE - 1 + x)++;
        }
      }
      T(12);
      R(TOP_SCORE + y) = digit;
    }
    T(-1);
  } else {
    T(1);
  }
  T(4);
  for (int x = 6; x >= 0; x--) {
    T(10);
    R(DIGIT_CHANGE - 1 + x) = 0;
  }
  T(-1);
  T(6);
}

static void check_top_score(G *g, u8 last) {
  T(4);
  int borrow = 0;
  for (int i = 5; i >= 0; i--) {
    T(15);
    borrow = R(SCORES + last - 5 + i) - R(TOP_SCORE + i) - borrow < 0;
  }
  T(-1);
  T(2);
  if (borrow) return T(7);
  T(4);
  for (int i = 0; i < 6; i++) {
    T(18);
    R(TOP_SCORE + i) = R(SCORES + last - 5 + i);
  }
  T(-1);
  T(6);
}

static void check_top_scores(G *g) {
  T(8);
  CALL(0x8f99, check_top_score(g, 5));
  T(2);
  check_top_score(g, 11);
}

static void run_timers(G *g) {
  T(6);
  if (R(TIMERS_HELD)) {
    T(8);
    if (--R(TIMERS_HELD)) return T(1);
  } else {
    T(2);
  }
  T(10);
  int x = 0x14;
  if (--R(TIMERS_SLOW) & 0x80) {
    T(8);
    R(TIMERS_SLOW) = 0x14;
    x = 0x23;
  } else {
    T(1);
  }
  for (; x >= 0; x--) {
    T(11);
    if (R(TIMERS + x)) R(TIMERS + x)--, T(7);
    else T(1);
  }
  T(-1);
}

static void next_random(G *g) {
  T(26);
  Z(0) = R(RANDOM) & 2;
  bool carry = Z(0) ^ (R(RANDOM + 1) & 2);
  if (carry) T(2);
  else T(1);
  for (int x = 0; x < 7; x++) {
    T(14);
    u8 bits = R(RANDOM + x);
    R(RANDOM + x) = (u8)(bits >> 1 | carry << 7);
    carry = bits & 1;
  }
  T(-1);
}

/* Waits for the picture to get past the status bar, which does not scroll. */
static void wait_for_split(G *g) {
  T(6);
  if (!R(SPLIT_SCREEN)) return T(1);
  for (;;) {
    T(4);
    u8 status = port_read(g, 0x2002);
    T(4);
    if (!(status & 0x40)) break;
    T(1);
    if (g->w->polled) LEAVE();
  }
  T(8);
  if (R(PAUSED) & 1) {
    T(1);
  } else {
    T(12);
    CALL(0x814a, hide_moving_sprites(g));
    CALL(0x814d, shuffle_sprites(g));
  }
  for (;;) {
    T(4);
    u8 status = port_read(g, 0x2002);
    T(4);
    if (status & 0x40) break;
    T(1);
    if (g->w->polled) LEAVE();
  }
  T(2 + 20 * (4 + 1) - 1);
}

void run_frame(G *g) {
  T(16);
  R(PPU_CONTROL) &= 0x7f;
  port_write(g, 0x2000, R(PPU_CONTROL) & 0x7e);
  T(22);
  u8 mask = R(PPU_MASK);
  if (R(SCREEN_OFF)) mask &= 0xe6, T(1);
  else mask |= 0x1e, T(6);
  R(PPU_MASK) = mask;
  port_write(g, 0x2001, mask & 0xe7);
  T(4);
  port_read(g, 0x2002);
  T(8);
  CALL(0x80ab, set_scroll(g, 0));
  T(4);
  port_write(g, 0x2003, 0);
  T(6);
  port_write(g, 0x4014, 2);
  T(24);
  Z(0) = table(g, 0x805a, R(UPLOAD_FROM));
  Z(1) = table(g, 0x806d, R(UPLOAD_FROM));
  CALL(0x80c3, upload(g));
  T(38);
  u8 y = R(UPLOAD_FROM) == 6;
  T(y ? 2 : 1);
  u8 x = ROM(0x8080 + y);
  R(UPLOAD1_AT + x) = 0;
  R(UPLOAD1 + x) = 0;
  R(UPLOAD_FROM) = 0;
  port_write(g, 0x2001, R(PPU_MASK));

  T(32);
  CALL(0x80e4, play_sound(g));
  CALL(0x80e7, read_pads(g));
  CALL(0x80ea, pause(g));
  CALL(0x80ed, check_top_scores(g));
  if (R(PAUSED) & 1) {
    T(2);
  } else {
    run_timers(g);
    T(5);
    Z(FRAME)++;
  }
  next_random(g);
  wait_for_split(g);
  T(8);
  port_write(g, 0x2005, R(SCROLL_X));
  T(8);
  port_write(g, 0x2005, R(SCROLL_Y));
  T(11);
  push(g, R(PPU_CONTROL));
  port_write(g, 0x2000, R(PPU_CONTROL));
  T(8);
  if (R(PAUSED) & 1) {
    T(1);
  } else {
    T(6);
    CALL(0x8175, run_mode(g));
  }
}
