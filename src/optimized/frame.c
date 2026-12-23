/* The interrupt that is the whole game, and what it does to the picture. */

/* Writes what the pointer at 0 leads to into picture memory: runs of an
   address, a length with two flags, and bytes. A zero ends them. */
static void upload(GAME) {
  unsigned base = pointer(g, 0);
  for (int runs = 0;; runs++) {
    if (runs > 0x100 || !(base <= 0x700 || (base >= 0x8000 && base <= 0xff00))) return LEAVE();
    const u8 *from = base < 0x8000 ? w->ram + base : &ROM(base);
    unsigned low = base & 0xff;
    if (!from[0]) break;
    unsigned v = (from[0] & 0x3fu) << 8 | from[1], left = from[2] & 0x3f;
    bool down = from[2] & 0x80, repeat = from[2] & 0x40;
    if (UNLIKELY(!left)) return LEAVE();
    w->ram[0x100 + sp] = (u8)(from[2] << 1);
    put_return(w, sp - 1, 0x8eab);
    R(PPU_CONTROL) = down ? R(PPU_CONTROL) | 4 : R(PPU_CONTROL) & 0xfb;
    /* reading over the end of a page takes a cycle more */
    unsigned length = repeat ? 4 : 3 + left, over = low + length > 0x100 ? low + length - 0x100 : 0;
    if (UNLIKELY(repeat)) over = over > 1 ? over - 1 + left : over * left;
    T(13 + 58 + 38 + (int)over - down + (repeat ? 18 + 17 * (int)left : 15 + 18 * (int)left) - 1);
    const u8 *data = from + 3;
    unsigned step = down ? 32 : 1;
    for (unsigned i = 0; i < left; i++, v = (v + step) & 0x3fff) {
      u8 a = repeat ? data[0] : data[i];
      if (v >= 0x3f00) w->palette[(v & 0x13) == 0x10 ? v & 0xf : v & 0x1f] = a & 0x3f;
      else if (LIKELY(v >= 0x2000)) w->vram[v & 0x7ff] = a;
    }
    base = (base + length) & 0xffff;
    Z(0) = (u8)base;
    Z(1) = (u8)(base >> 8);
  }
  T(13 + 4 + 4 + 6);
}

/* Both by the console: drawing is off, and it takes longer than a frame. */
static void clear_screens(GAME) {
  LEAVE();
}

/* Start and select only count when they were not held before. */
static void read_pad(GAME, u8 buttons, u8 x) {
  T(2 + 8 * 28 - 1 + 16);
  w->ram[0x100 + sp] = buttons;
  Z(0) = 0x40 | (buttons & 1);
  if (buttons & 0x30 & R(PADS_HELD + x)) T(17), buttons &= 0xcf;
  else T(16), R(PADS_HELD + x) = buttons;
  R(PADS + x) = buttons;
}
static void read_pads(GAME) {
  T(6 + 8 + 6);
  CALL(0x8e66, read_pad(g, w->pad[0], 0));
  T(2);
  read_pad(g, w->pad[1], 1);
  for (int i = 0; i < 2; i++) w->shift[i] = 0xff;
  w->strobe = false;
  w->read_pads = true;
}

static void pause(GAME) {
  T(8);
  u8 mode = R(MODE);
  if (UNLIKELY(mode == 2)) {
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
  if (UNLIKELY(R(PADS) & SMB_START)) {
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
static void shuffle_sprites(GAME) {
  Z(0) = 0x28;
  u8 *places = &R(SPRITES_AT), next = R(SHUFFLE_AT), by = R(SHUFFLE_BY + next);
  if (UNLIKELY(next > 2)) return LEAVE();
  /* all fifteen at once; the byte behind them stays */
  bytes16 at, step = {0}, first = {0};
  step = step + by, first = first + 0x28;
  memcpy(&at, places, 16);
  bytes16 moves = (bytes16)(at >= first), moved = at + step, over = (bytes16)(moved < step) & moves;
  moved = moved + (over & first);
  at = (moved & moves) | (at & ~moves);
  u8 last = places[15];
  memcpy(places, &at, 16);
  places[15] = last;
  moves[15] = over[15] = 0;
  T(11 + 15 * 15 - 1 + 18 + 17 * count16(moves) + 4 * count16(over));
  next++;
  if (next == 3) next = 0, T(2);
  else T(1);
  R(SHUFFLE_AT) = next;
  for (int x = 8, y = 2; y >= 0; x -= 3, y--) {
    u8 from = places[5 + y];
    R(MISC_SPRITES_AT - 2 + x) = from;
    R(MISC_SPRITES_AT - 1 + x) = from + 8;
    R(MISC_SPRITES_AT + x) = from + 16;
  }
  T(3 * 39 - 2 + 6);
}


/* Moves all sprites below the picture. */
static void hide_all(GAME) {
  static const u8 row[16] = {0xf8, 0, 0, 0, 0xf8, 0, 0, 0, 0xf8, 0, 0, 0, 0xf8, 0, 0, 0};
  bytes16 hidden, line;
  memcpy(&hidden, row, 16);
  bytes16 others = (bytes16)(hidden == 0);
  for (int i = 0; i < 0x100; i += 16) {
    memcpy(&line, &R(SPRITES + i), 16);
    line = (line & others) | hidden;
    memcpy(&R(SPRITES + i), &line, 16);
  }
}
static void hide_sprites(GAME) {
  T(6 + 2 + 64 * 16 - 1 + 6);
  hide_all(g);
}

static void hide_moving_sprites(GAME) {
  T(2 + 2 + 63 * 16 - 1 + 6);
  u8 first = R(SPRITE_Y);
  hide_all(g);
  R(SPRITE_Y) = first;
}

/* One number of the status bar: coins and score by player, top score, clock. */
static void draw_number(GAME, u8 which) {
  T(10);
  u8 a = (which + 1) & 0xf;
  if (a >= 6) return T(7);
  T(67);
  push(g, a);
  u8 kind = (u8)(a << 1), at = R(UPLOAD1_AT), row = 0x20;
  if (UNLIKELY(!kind)) row = 0x22, T(2);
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

static void draw_numbers(GAME, u8 which) {
  T(9);
  Z(0) = which;
  CALL(0x8f08, draw_number(g, which));
  T(11);
  draw_number(g, Z(0) >> 4);
}

/* Adds the six digits at DIGIT_CHANGE to the ones that end at y. */
static void add_digits(GAME, u8 y) {
  T(8);
  if (R(MODE)) {
    T(2);
    for (int x = 5; x >= 0; x--, y--) {
      T(12);
      u8 digit = R(DIGIT_CHANGE + x) + table(g, TOP_SCORE, y);
      if (UNLIKELY(digit & 0x80)) {
        T(13);
        R(DIGIT_CHANGE - 1 + x)--;
        digit = 9;
      } else {
        T(4);
        if (UNLIKELY(digit >= 10)) {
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

static uint64_t six_digits(const u8 *at) {
  return (uint64_t)((uint32_t)at[0] << 24 | (uint32_t)at[1] << 16 | (uint32_t)at[2] << 8 | at[3]) << 16 | (uint64_t)(at[4] << 8 | at[5]);
}
static void check_top_score(GAME, u8 last) {
  T(4 + 6 * 15 - 1 + 2);
  const u8 *score = &R(SCORES + last - 5);
  if (six_digits(score) < six_digits(&R(TOP_SCORE))) return T(7);
  T(4 + 6 * 18 - 1 + 6);
  memcpy(&R(TOP_SCORE), score, 6);
}

static void check_top_scores(GAME) {
  T(8);
  CALL(0x8f99, check_top_score(g, 5));
  T(2);
  check_top_score(g, 11);
}

/* Counts eight timers down to zero; returns how many were running. */
static inline int count_down(u8 *timers, uint64_t which) {
  const uint64_t low = 0x7f7f7f7f7f7f7f7fu, ones = 0x0101010101010101u;
  uint64_t eight;
  memcpy(&eight, timers, 8);
  uint64_t running = (((eight & low) + low) | eight) >> 7 & ones & which;
  eight -= running;
  memcpy(timers, &eight, 8);
  return (int)(running * ones >> 56);
}
static void run_timers(GAME) {
  T(6);
  if (R(TIMERS_HELD)) {
    T(8);
    if (--R(TIMERS_HELD)) return T(1);
  } else {
    T(2);
  }
  T(10);
  u8 *timers = &R(TIMERS);
  uint64_t some = 0;
  memset(&some, 0xff, 5);
  int running = count_down(timers, ~(uint64_t)0) + count_down(timers + 8, ~(uint64_t)0);
  if (UNLIKELY(--R(TIMERS_SLOW) & 0x80)) {
    R(TIMERS_SLOW) = 0x14;
    running += count_down(timers + 16, ~(uint64_t)0) + count_down(timers + 24, ~(uint64_t)0);
    memset(&some, 0, 8), memset(&some, 0xff, 4);
    running += count_down(timers + 32, some);
    T(8 + 0x24 * 12 - 1);
  } else {
    running += count_down(timers + 16, some);
    T(1 + 0x15 * 12 - 1);
  }
  T(6 * running);
}

/* A shift register of seven bytes. */
static void next_random(GAME) {
  u8 *random = &R(RANDOM);
  Z(0) = random[0] & 2;
  uint64_t carry = (random[0] ^ random[1]) >> 1 & 1;
  T(26 + 1 + (int)carry + 7 * 14 - 1);
  uint64_t bits = six_digits(random) << 8 | random[6];
  bits = bits >> 1 | carry << 55;
  for (int i = 6; i >= 0; i--, bits >>= 8) random[i] = (u8)bits;
}

/* ---- the picture ---- */

#define DOT(line, dot) ((line) * SMB_LINE_DOTS + (dot))

enum { USUAL_HIT = DOT(30, 0x58 + 3) };

/* Where sprite 0 first covers something of the background, with the screen not
   scrolled: the dot, or -1. */
static int find_hit(const smb_world *restrict w, const smb_rom *restrict rom) {
  /* nearly always it is the coin at the top */
  if (!memcmp(w->oam, "\x18\xff\x23\x58", 4) && w->vram[0x6b] == 0x2e && (w->control & 0x18) == 0x10) return USUAL_HIT;
  const u8 *sprite = w->oam;
  int left = sprite[3];
  for (int row = 0; row < 8; row++) {
    int line = sprite[0] + 1 + row, from = sprite[2] & 0x80 ? 7 - row : row;
    if (LIKELY(line >= 240)) break;
    const u8 *tile = rom->chr + ((unsigned)sprite[1] << 4 | (w->control & 8u) << 9) + from;
    u8 bits = tile[0] | tile[8];
    if (!bits) continue;
    unsigned background = 0;
    for (int i = 0; i < 2; i++) {
      unsigned column = (unsigned)(left >> 3) + (unsigned)i;
      const u8 *under = rom->chr + ((unsigned)w->vram[((unsigned)line >> 3) * 32 + (column & 31) + (column >> 5 << 10)] << 4 | (w->control & 0x10u) << 8) + (line & 7);
      background = background << 8 | under[0] | under[8];
    }
    background = background << (left & 7) >> 8;
    for (int i = 0; i < 8 && left + i < 255; i++) {
      bool covers = bits >> (sprite[2] & 0x40 ? i : 7 - i) & 1;
      if (covers && background >> (7 - i) & 1) return DOT(line, left + i + 1);
    }
  }
  return -1;
}

/* Reads the status every 27 dots from "now" on until the dot has come. */
static inline int64_t reads_until(int64_t now, int64_t dot) { return now >= dot ? 0 : (dot - now + 26) / 27; }

enum {
  IDLE = 0x8057,            /* the loop between interrupts, three cycles long */
  RETURN = 4 + 4 + 2 + 4 + 6, /* from the end of the game's work into the loop */
};

/* One frame from rest to rest. False if it is not an ordinary one: then the
   world is spoiled. */
static bool run_frame(smb_world *restrict w, const smb_rom *restrict rom) {
  unsigned sp = 0xfc;
  R(0x1ff) = IDLE >> 8;
  R(0x1fe) = IDLE & 0xff;
  R(0x1fd) = (w->p & ~0x10) | 0x20;
  /* The interrupt waits for the end of the instruction after next. */
  int rest = w->dot - SMB_POLL_DOT;
  T(rest >= 4 ? 7 : 10);
  int64_t zero = w->dot + (rest >= 4 ? 7 : 10) * 3 - (int64_t)w->cycles * 3; /* the dot of cycle 0 */
#define NOW() (zero + (int64_t)w->cycles * 3)

  T(16 + 22);
  u8 mask = R(PPU_MASK);
  R(PPU_CONTROL) &= 0x7f;
  if (R(SCREEN_OFF)) mask &= 0xe6, T(1);
  else mask |= 0x1e, T(6);
  R(PPU_MASK) = mask;
  T(4 + 8);
  CALL(0x80ab, T(4 + 4 + 6));
  T(4 + 6);
  if (UNLIKELY(!(mask & 0x18) && w->lines_to)) smb_console_catch_up(w, rom); /* the last picture's sprites go */
  w->cycles += 513 + (~w->cycles & 1);
  for (int i = 0; i < 0x100; i += 8) {
    uint64_t four;
    memcpy(&four, w->ram + 0x200 + i, 8);
    static const u8 kept[8] = {0xff, 0xff, 0xe3, 0xff, 0xff, 0xff, 0xe3, 0xff};
    uint64_t bits;
    memcpy(&bits, kept, 8);
    four &= bits;
    memcpy(w->oam + i, &four, 8);
  }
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
  w->control = R(PPU_CONTROL);
  /* Drawing has to be on before the picture unit needs it. */
  bool on = mask & 0x18;
  int hit = -1;
  if (LIKELY(on)) {
    if (NOW() > DOT(261, 250)) return false;
    hit = find_hit(w, rom);
  }
  int64_t next = SMB_FRAME_DOTS - (on && w->odd); /* the dot the next picture starts */

  T(32);
  CALL(0x80e4, play_sound(g));
  CALL(0x80e7, read_pads(g));
  CALL(0x80ea, pause(g));
  CALL(0x80ed, check_top_scores(g));
  if (UNLIKELY(R(PAUSED) & 1)) {
    T(2);
  } else {
    run_timers(g);
    T(5);
    Z(FRAME)++;
  }
  next_random(g);

  /* The status bar does not scroll: wait for the last hit to be cleared as the
     picture starts, then for the new one. */
  T(6);
  if (R(SPLIT_SCREEN)) {
    if (UNLIKELY(hit < 0)) return false;
    T(4);
    if (LIKELY(w->hit)) w->cycles += (uint64_t)(9 * reads_until(NOW() - 1, DOT(261, 0)));
    T(4 + 8);
    if (UNLIKELY(R(PAUSED) & 1)) {
      T(1);
    } else {
      T(12);
      CALL(0x814a, hide_moving_sprites(g));
      CALL(0x814d, shuffle_sprites(g));
    }
    T(4);
    w->cycles += (uint64_t)(9 * reads_until(NOW() - 1, next + hit));
    T(4 + 2 + 20 * (4 + 1) - 1);
  } else {
    T(1);
    if (on && (R(SCROLL_X) | R(SCROLL_Y) | (R(PPU_CONTROL) & 3))) return false;
  }
  w->hit = hit >= 0;
  T(8 + 8 + 11 + 8);
  u8 across = R(SCROLL_X), down = R(SCROLL_Y), control = R(PPU_CONTROL);
  push(g, control);
  if (UNLIKELY(R(PAUSED) & 1)) {
    T(1);
  } else {
    T(6);
    CALL(0x8175, run_mode(g));
  }

  /* Back to the loop, and around until the next tick. */
  T(RETURN);
  bool late = NOW() - 19 >= next + DOT(240, 0); /* its last write came after the picture */
  int64_t end = next + SMB_POLL_DOT - NOW();
  if (UNLIKELY(end < 0)) return false;
  w->cycles += (uint64_t)((end + 8) / 9 * 3);
  w->dot = (int32_t)(NOW() - next);
  rest = w->dot - SMB_POLL_DOT;
  bool blank = rest >= 1;
  w->event = blank ? SMB_EV_CLEAR_HIT : SMB_EV_VBLANK;
  w->next = blank ? DOT(261, 0) : DOT(241, 1);
  w->vblank = w->nmi_line = w->nmi_last = w->nmi_need = w->nmi_active = blank;
  w->nmi_ready = rest >= 4;
  w->odd = !w->odd;
  w->frame_ended = w->polled = true;
  w->control = w->bus_ppu = control | 0x80;
  w->bus_age[0] = w->bus_age[1] = w->bus_age[2] = w->frame + late;
  w->frame++;
  w->mask = mask;
  w->oam_address = 0;
  w->second_write = false;
  w->fine_x = across & 7;
  w->t = (u16)((control & 3) << 10 | across >> 3 | (down & 0xf8) << 2 | (down & 7) << 12);
  w->rendering = w->rendering_last = on;
  w->v = 0;
  if (LIKELY(on)) { /* 30 rows down and two columns on */
    unsigned column = (w->t & 0x1fu) + 2;
    w->v = (u16)(0x800 | ((w->t & 0x400) ^ (column >> 5 << 10)) | (column & 0x1f));
  }
  w->seen = w->looked = w->dot;
  w->overflow = false;
  w->lines_from = 0;
  w->lines_to = on ? 240 : 0;
  w->crowded = 0;
  w->shift_low = w->shift_high = 0;
  w->sprite_next = w->sprite_now = false;
  return true;
#undef NOW
}

/* At rest in the loop, with nothing out of the ordinary. */
static bool ordinary(const smb_world *w) {
  int rest = w->dot - SMB_POLL_DOT;
  return !w->busy && !w->held && !w->frame_late && w->pc == IDLE && w->sp == 0xff && !w->jammed && !w->dma && !w->no_vblank && rest >= 0 && rest <= 8 &&
         (w->control & 0xa0) == 0x80 && w->rendering == w->rendering_last && w->rendering == ((w->mask & 0x18) != 0) &&
         w->event == (rest ? SMB_EV_CLEAR_HIT : SMB_EV_VBLANK) && w->nmi_need == (rest >= 1) && w->nmi_ready == (rest >= 4);
}
