/* What gets drawn to the background: the steps that set a screen up, texts,
   palettes, and the level's columns. */
#include "code.h"

static void next_screen_task(G *g) {
  T(12);
  R(SCREEN_TASK)++;
}

void next_mode_task(G *g) {
  T(12);
  R(MODE_TASK)++;
}

static void set_upload(G *g, u8 from) {
  T(7);
  R(UPLOAD_FROM) = from;
  next_screen_task(g);
}
static void set_palette(G *g, u8 from) {
  T(7);
  R(UPLOAD_FROM) = from;
  next_screen_task(g);
}

static void init_screen(G *g) {
  T(18);
  CALL(0x858b, hide_sprites(g));
  CALL(0x858e, clear_screens(g));
  if (!R(MODE)) {
    T(4);
    return next_screen_task(g);
  }
  T(5);
  set_palette(g, 3);
}

/* The player's colours, and the colour behind everything. */
void upload_player_colors(G *g) {
  T(25);
  u8 at = R(UPLOAD1_AT), y = 0;
  if (R(PLAYER_NUMBER)) y = 4, T(2);
  else T(1);
  if (R(POWER) == 2) y = 8, T(2);
  else T(1);
  Z(0) = 3;
  for (int i = 0; i < 4; i++, y++, at++) {
    T(21);
    R(UPLOAD1 + 3 + at) = table(g, 0x85d7, y);
    Z(0)--;
  }
  T(-1);
  T(63);
  at = R(UPLOAD1_AT);
  y = R(BACKGROUND_COLOR);
  if (!y) y = R(AREA_KIND), T(4);
  else T(1);
  R(UPLOAD1 + 3 + at) = table(g, 0x85cf, y);
  R(UPLOAD1 + at) = 0x3f;
  R(UPLOAD1 + 1 + at) = 0x10;
  R(UPLOAD1 + 2 + at) = 4;
  R(UPLOAD1 + 7 + at) = 0;
  R(UPLOAD1_AT) = at + 7;
}

static void setup_intro(G *g) {
  T(51);
  push(g, R(BACKGROUND_COLOR));
  push(g, R(POWER));
  R(POWER) = 0;
  R(BACKGROUND_COLOR) = 2;
  CALL(0x85ad, upload_player_colors(g));
  R(POWER) = pop(g);
  R(BACKGROUND_COLOR) = pop(g);
  next_screen_task(g);
}

static void area_palette(G *g) {
  T(8);
  set_palette(g, table(g, 0x85bb, R(AREA_KIND)));
}

static void background_color(G *g) {
  T(6);
  u8 y = R(BACKGROUND_COLOR);
  if (y) T(8), R(UPLOAD_FROM) = table(g, 0x85c7, y);
  else T(1);
  T(6);
  R(SCREEN_TASK)++;
  upload_player_colors(g);
}

static void alternate_palette(G *g) {
  T(8);
  if (R(LEVEL_STYLE) == 1) {
    T(2);
    return set_upload(g, 0x0b);
  }
  T(4);
  next_screen_task(g);
}

static void luigi_name(G *g, u8 text) {
  T(6);
  if (!R(PLAYERS)) return T(7);
  T(8);
  u8 player = R(PLAYER_NUMBER);
  if (text != 2) {
    T(1);
  } else {
    T(8);
    if (R(MODE) == 3) T(1);
    else player ^= 1, T(2);
  }
  T(4);
  if (!(player & 1)) return T(7);
  T(2);
  for (int y = 4; y >= 0; y--) {
    T(14);
    R(UPLOAD1 + 3 + y) = table(g, 0x87ed, (u8)y);
  }
  T(-1);
  T(6);
}

/* 0 status bar, 1 world and lives, 2 time up, 3 game over, then warp zones. */
void write_text(G *g, u8 text) {
  T(11);
  push(g, text);
  u8 y = (u8)(text << 1);
  if (y < 4) {
    T(1);
  } else {
    T(4);
    if (y >= 8) y = 8, T(2);
    else T(1);
    T(6);
    if (!R(PLAYERS)) y++, T(2);
    else T(1);
  }
  T(6);
  u8 x = table(g, 0x87fe, y);
  y = 0;
  for (;;) {
    T(8);
    u8 letter = table(g, 0x8752, x);
    if (letter == 0xff) {
      T(1);
      break;
    }
    T(11);
    R(UPLOAD1 + y) = letter;
    x++;
    if (!++y) break;
    T(1);
  }
  T(17);
  R(UPLOAD1 + y) = 0;
  text = pop(g);
  if (text >= 4) {
    T(11);
    x = (u8)((text - 4) << 2);
    for (y = 0; y < 12; y += 4, x++) {
      T(24);
      R(UPLOAD1 + 27 + y) = table(g, 0x87f2, x);
    }
    T(-1);
    T(15);
    R(UPLOAD1_AT) = 0x2c;
    return;
  }
  T(4);
  if (text != 1) {
    T(1);
    return luigi_name(g, text);
  }
  T(42);
  u8 lives = R(LIVES) + 1;
  if (lives >= 10) lives -= 10, R(UPLOAD1 + 7) = 0x9f, T(8);
  else T(1);
  R(UPLOAD1 + 8) = lives;
  R(UPLOAD1 + 19) = R(WORLD) + 1;
  R(UPLOAD1 + 21) = R(LEVEL_NUMBER) + 1;
}

static void top_status_line(G *g) {
  T(11);
  CALL(0x8654, write_text(g, 0));
  next_screen_task(g);
}

static void bottom_status_line(G *g) {
  T(84);
  CALL(0x865a, update_status(g));
  u8 at = R(UPLOAD1_AT);
  R(UPLOAD1 + at) = 0x20;
  R(UPLOAD1 + 1 + at) = 0x73;
  R(UPLOAD1 + 2 + at) = 3;
  R(UPLOAD1 + 3 + at) = R(WORLD) + 1;
  R(UPLOAD1 + 4 + at) = 0x28;
  R(UPLOAD1 + 5 + at) = R(LEVEL_NUMBER) + 1;
  R(UPLOAD1 + 6 + at) = 0;
  R(UPLOAD1_AT) = at + 6;
  next_screen_task(g);
}

static void reset_screen_timer(G *g) {
  T(18);
  R(SCREEN_TIMER) = 7;
  R(SCREEN_TASK)++;
}
static void wait_screen(G *g) {
  T(6);
  if (R(SCREEN_TIMER)) return T(7);
  T(6);
  CALL(0x88a2, hide_sprites(g));
  reset_screen_timer(g);
}

static void show_text(G *g, u8 text) {
  T(24);
  CALL(0x86c7, write_text(g, text));
  CALL(0x86ca, reset_screen_timer(g));
  R(SCREEN_OFF) = 0;
}

static void time_up(G *g) {
  T(6);
  if (R(TIME_IS_UP)) {
    T(11);
    R(TIME_IS_UP) = 0;
    return show_text(g, 2);
  }
  T(10);
  R(SCREEN_TASK)++;
  next_screen_task(g);
}

static void intro(G *g) {
  T(6);
  u8 mode = R(MODE);
  if (!mode) {
    T(1);
    goto none;
  }
  T(4);
  if (mode == 3) {
    T(18);
    R(SCREEN_TIMER) = 0x12;
    CALL(0x86da, write_text(g, 3));
    return next_mode_task(g);
  }
  T(6);
  if (R(ENTRANCE_KIND)) {
    T(1);
    goto none;
  }
  T(8);
  if (R(AREA_KIND) == 3) {
    T(1);
  } else {
    T(6);
    if (R(SKIP_INTRO)) {
      T(1);
      goto none;
    }
  }
  T(8);
  CALL(0x86c2, draw_intro_player(g));
  return show_text(g, 1);
none:
  T(12);
  R(SCREEN_TASK) = 8;
}

static void build_screen(G *g) {
  T(6);
  R(SCREEN_OFF)++;
  do {
    T(13);
    CALL(0x86e9, build_level(g));
  } while (R(LEVEL_TASK));
  T(-1);
  T(8);
  if (--R(COLUMN_SETS) & 0x80) R(SCREEN_TASK)++, T(6);
  else T(1);
  T(12);
  R(UPLOAD_FROM) = 6;
}

static void title_screen(G *g) {
  T(6);
  if (R(MODE)) return T(1), next_mode_task(g);
  T(6);
  port_write(g, 0x2006, 0x1e);
  T(6);
  port_write(g, 0x2006, 0xc0);
  T(14);
  Z(1) = 3;
  Z(0) = 0;
  port_read(g, 0x2007);
  for (u8 y = 0;;) {
    T(4);
    u8 value = port_read(g, 0x2007);
    T(10);
    store(g, 0, y, value);
    y++;
    if (!y) Z(1)++, T(5);
    else T(1);
    T(7);
    if (Z(1) != 4) {
      T(1);
      continue;
    }
    T(4);
    if (y >= 0x3a) break;
    T(1);
  }
  T(5);
  set_upload(g, 5);
}

void draw_mushroom(G *g) {
  T(2);
  for (int y = 7; y >= 0; y--) {
    T(14);
    R(UPLOAD1 - 1 + y) = table(g, 0x831d, (u8)y);
  }
  T(-1);
  T(6);
  if (!R(PLAYERS)) return T(7);
  T(18);
  R(UPLOAD1 + 3) = 0x24;
  R(UPLOAD1 + 5) = 0xce;
}

static void clear_uploads(G *g) {
  T(6);
  if (R(MODE)) return T(1), next_mode_task(g);
  T(2);
  u8 x = 0;
  do {
    T(15);
    R(UPLOAD1 - 1 + x) = 0;
    R(UPLOAD1 + 0xff + x) = 0;
  } while (--x);
  T(-1);
  T(6);
  CALL(0x8742, draw_mushroom(g));
  next_screen_task(g);
}

static void top_score(G *g) {
  T(8);
  CALL(0x874b, update_number(g, 0xfa));
  next_mode_task(g);
}

void run_screen(G *g) {
  T(10);
  switch (jump_table(g, 0x856a, R(SCREEN_TASK))) {
  case 0x858b: return init_screen(g);
  case 0x859b: return setup_intro(g);
  case 0x8652: return top_status_line(g);
  case 0x865a: return bottom_status_line(g);
  case 0x8693: return time_up(g);
  case 0x889d: return wait_screen(g);
  case 0x86a8: return intro(g);
  case 0x86e6: return build_screen(g);
  case 0x85bf: return area_palette(g);
  case 0x85e3: return background_color(g);
  case 0x8643: return alternate_palette(g);
  case 0x86ff: return title_screen(g);
  case 0x8732: return clear_uploads(g);
  case 0x8749: return top_score(g);
  default: LEAVE();
  }
}

static void upload_second(G *g) {
  T(12);
  R(UPLOAD_FROM) = 6;
}

/* Half of the blocks' width of the column that was built last. */
void upload_column(G *g) {
  T(48);
  Z(5) = R(LEVEL_COLUMN) & 1;
  u8 at = R(UPLOAD2_AT);
  Z(0) = at;
  R(UPLOAD2 + 1 + at) = R(VRAM_COLUMN_LOW);
  R(UPLOAD2 + at) = R(VRAM_COLUMN_HIGH);
  R(UPLOAD2 + 2 + at) = 0x9a;
  Z(4) = 0;
  for (int x = 0; x < 13; x++) {
    T(93);
    Z(1) = (u8)x;
    u8 block = R(COLUMN + x), palette = block >> 6;
    Z(3) = block & 0xc0;
    Z(6) = ROM(0x8b08 + palette);
    Z(7) = ROM(0x8b0c + palette);
    Z(2) = (u8)(block << 2);
    u8 y = (u8)(((R(LEVEL_TASK) & 1) ^ 1) << 1) + Z(2);
    at = Z(0);
    R(UPLOAD2 + 3 + at) = load(g, 6, y);
    R(UPLOAD2 + 4 + at) = load(g, 6, ++y);
    y = Z(4);
    if (Z(5)) {
      T(8);
      if (x & 1) T(6), Z(4)++;
      else T(23), Z(3) >>= 4;
    } else {
      T(7);
      if (x & 1) T(16), Z(3) >>= 2, Z(4)++;
      else T(18), Z(3) >>= 6;
    }
    T(33);
    R(ATTRIBUTES + y) = table(g, ATTRIBUTES, y) | Z(3);
    Z(0) += 2;
  }
  T(-2);
  T(37);
  at = Z(0) + 3;
  R(UPLOAD2 + at) = 0;
  R(UPLOAD2_AT) = at;
  if (!(++R(VRAM_COLUMN_LOW) & 0x1f)) {
    T(16);
    R(VRAM_COLUMN_LOW) = 0x80;
    R(VRAM_COLUMN_HIGH) ^= 4;
  } else {
    T(1);
  }
  upload_second(g);
}

void upload_attributes(G *g) {
  T(46);
  u8 low = R(VRAM_COLUMN_LOW) & 0x1f, high = R(VRAM_COLUMN_HIGH);
  if (low < 4) high ^= 4, T(2);
  else T(1);
  low = (low - 4) & 0x1f;
  Z(0) = (high & 4) | 0x23;
  Z(1) = (low >> 2) + 0xc0 + (low >> 1 & 1);
  u8 at = R(UPLOAD2_AT);
  for (int x = 0; x < 7; x++, at += 4) {
    T(61);
    R(UPLOAD2 + at) = Z(0);
    Z(1) += 8;
    R(UPLOAD2 + 1 + at) = Z(1);
    R(UPLOAD2 + 3 + at) = R(ATTRIBUTES + x);
    R(UPLOAD2 + 2 + at) = 1;
    R(ATTRIBUTES + x) = 0;
  }
  T(-1);
  T(9);
  R(UPLOAD2 + at) = 0;
  R(UPLOAD2_AT) = at;
  upload_second(g);
}

/* The gleam of coins and question blocks. */
void rotate_colors(G *g) {
  T(7);
  if (Z(FRAME) & 7) return T(8);
  T(8);
  u8 at = R(UPLOAD1_AT);
  if (at >= 0x31) return T(8);
  T(2);
  for (int y = 0; y < 8; y++) {
    T(18);
    R(UPLOAD1 + at + y) = ROM(0x89c9 + y);
  }
  T(-1);
  T(19);
  Z(0) = 3;
  u8 y = (u8)(R(AREA_KIND) << 2);
  for (int i = 0; i < 4; i++, y++) {
    T(21);
    R(UPLOAD1 + 3 + at + i) = table(g, 0x89d1, y);
    Z(0)--;
  }
  T(-1);
  T(43);
  R(UPLOAD1 + 4 + at) = table(g, 0x89c3, R(COLOR_ROTATION));
  R(UPLOAD1_AT) = at + 7;
  if (++R(COLOR_ROTATION) < 6) return T(7);
  T(12);
  R(COLOR_ROTATION) = 0;
}

/* Four tiles to where (5) and (4) say. */
void upload_tiles(G *g, u8 tiles, u8 at) {
  T(94);
  R(UPLOAD1 + 2 + at) = table(g, 0x8a39, tiles);
  R(UPLOAD1 + 3 + at) = table(g, 0x8a3a, tiles);
  R(UPLOAD1 + 7 + at) = table(g, 0x8a3b, tiles);
  R(UPLOAD1 + 8 + at) = table(g, 0x8a3c, tiles);
  R(UPLOAD1 + at) = Z(4);
  R(UPLOAD1 + 5 + at) = Z(4) + 0x20;
  R(UPLOAD1 - 1 + at) = Z(5);
  R(UPLOAD1 + 4 + at) = Z(5);
  R(UPLOAD1 + 1 + at) = 2;
  R(UPLOAD1 + 6 + at) = 2;
  R(UPLOAD1 + 9 + at) = 0;
}
/* The tiles of one block, at "at", for the block at (6),(2). */
void upload_block(G *g, u8 kind, u8 x, u8 at) {
  T(21);
  Z(0) = x;
  Z(1) = at;
  u8 high = 0x20;
  if (Z(6) >= 0xd0) high = 0x24, T(2);
  else T(1);
  T(58);
  Z(3) = high;
  u8 row = Z(2) + 0x20;
  int sum = (u8)(row << 2) + (u8)((Z(6) & 0xf) << 1);
  Z(4) = (u8)sum;
  Z(5) = (row >> 6) + (sum >> 8) + high;
  upload_tiles(g, (u8)(kind << 2), at);
}

void write_block(G *g, u8 block, u8 x) {
  T(31);
  u8 kind = 3;
  if (!block) {
    T(1);
  } else {
    T(6);
    kind = 0;
    if (block == 0x58) {
      T(1);
    } else {
      T(4);
      if (block == 0x51) {
        T(1);
      } else {
        T(6);
        kind = 1;
        if (block == 0x5d) {
          T(1);
        } else {
          T(4);
          if (block == 0x52) T(1);
          else kind = 2, T(2);
        }
      }
    }
  }
  u8 at = R(UPLOAD1_AT) + 1;
  CALL(0x8a8c, upload_block(g, kind, x, at));
  T(10);
  R(UPLOAD1_AT) = at + 9;
}
void break_block(G *g, u8 x) {
  T(2);
  write_block(g, 0, x);
}
void replace_block(G *g, u8 block, u8 x) {
  T(25);
  CALL(0x8a61, write_block(g, block, x));
  R(BLOCK_COUNTER)++;
  R(BLOCK_REPLACE + x)--;
}

/* Takes a coin or the axe off the screen. */
void remove_block(G *g) {
  T(28);
  u8 kind = 3;
  if (!R(AREA_KIND)) kind = 4, T(2);
  else T(1);
  CALL(0x8a58, upload_block(g, kind, R(AREA_KIND), 0x41));
  R(UPLOAD_FROM) = 6;
}
