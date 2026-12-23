/* Sprites. The game reads some of them back, and drawing takes most of the
   time, so it belongs to the physics. "at" is a place in the sprite list. */

enum { AWAY = 0xf8 }; /* the row of sprites that are not shown */

/* The same byte into two to six sprites. */
static void fill2(GAME, u8 at, u8 value) {
  T(16);
  R(SPRITES + 4 + at) = value;
  R(SPRITES + at) = value;
}
static void fill3(GAME, u8 at, u8 value) {
  T(5);
  R(SPRITES + 8 + at) = value;
  fill2(g, at, value);
}
static void fill4(GAME, u8 at, u8 value) {
  T(5);
  R(SPRITES + 12 + at) = value;
  fill3(g, at, value);
}
static void fill6(GAME, u8 at, u8 value) {
  T(10);
  R(SPRITES + 20 + at) = value;
  R(SPRITES + 16 + at) = value;
  fill4(g, at, value);
}
/* Six sprites, each eight more than the last. */
static void stack6(GAME, u8 at, u8 value) {
  T(2 + 6 * (21 + 1) - 1 + 9);
  for (int i = 0; i < 6; i++, at += 4, value += 8) R(SPRITES + at) = value;
}

/* Two tiles side by side: (0) and right; (2) down, (5) across, (3) facing,
   (4) look. Goes a row down. */
static void draw_row(GAME, u8 at, u8 right) {
  u8 left = Z(0), look = Z(4), y = Z(2), x = Z(5);
  bool flip = Z(3) & 2;
  Z(1) = right;
  Z(2) = y + 8;
  look |= flip ? 0x40 : 0;
  u8 two[8] = {y, flip ? right : left, look, x, y, flip ? left : right, look, (u8)(x + 8)};
  memcpy(&R(SPRITES + at), two, 8);
  T(105 + 2 * flip);
}

/* ---- hiding what is outside ---- */

static void hide_column(GAME, u8 at) {
  T(18);
  R(SPRITE_Y + at) = AWAY;
  R(SPRITE_Y + 8 + at) = AWAY;
}
static void hide_left(GAME, u8 at, u8 bits) {
  T(4);
  if (!(bits & 8)) return T(7);
  hide_column(g, at);
}
static void hide_enemy_column(GAME, u8 x, u8 by) {
  T(25);
  u8 at = by + table(g, ENEMY_SPRITES_AT, x);
  CALL(0xebc6, hide_column(g, at));
  R(SPRITES + 16 + at) = AWAY;
}
static void hide_enemy_row(GAME, u8 x, u8 by) {
  T(13);
  fill2(g, by + table(g, ENEMY_SPRITES_AT, x), AWAY);
}
static void hide_outside(GAME) {
  if (!R(ENEMY_OFFSCREEN)) {
    w->ram[0x100 + sp] = 0;
    return T(72);
  }
  T(18);
  u8 x, bits = R(ENEMY_OFFSCREEN) >> 3;
  RELOAD(x);
  push(g, bits);
  if (R(ENEMY_OFFSCREEN) & 4) {
    T(8);
    CALL(0xeb71, hide_enemy_column(g, x, 4));
  } else {
    T(1);
  }
  T(11);
  bits = pop(g);
  push(g, bits >> 1);
  if (bits & 1) {
    T(8);
    CALL(0xeb7b, hide_enemy_column(g, x, 0));
  } else {
    T(1);
  }
  T(13);
  bits = pop(g);
  push(g, bits >> 2);
  if (UNLIKELY(bits & 2)) {
    T(8);
    CALL(0xeb86, hide_enemy_row(g, x, 16));
  } else {
    T(1);
  }
  T(11);
  bits = pop(g);
  push(g, bits >> 1);
  if (UNLIKELY(bits & 1)) {
    T(8);
    CALL(0xeb90, hide_enemy_row(g, x, 8));
  } else {
    T(1);
  }
  T(8);
  bits = pop(g);
  if (LIKELY(!(bits & 1))) return T(7);
  T(14);
  CALL(0xeb97, hide_enemy_row(g, x, bits >> 1));
  if (Z(ENEMY_KIND + x) == PODOBOO) return T(7);
  T(8);
  if (Z(OBJ_Y_PAGE + ENEMY + x) != 2) return T(7);
  T(12);
  CALL(0xeba6, erase_enemy(g, x));
}

/* ---- small things ---- */

static void draw_vine(GAME, u8 which) {
  T(104);
  Z(0) = which;
  u8 top = R(ENEMY_SCREEN_Y) + table(g, 0xe433, which);
  u8 at = table(g, ENEMY_SPRITES_AT, table(g, VINE_OBJECT_AT, which));
  Z(2) = at;
  CALL(0xe446, stack6(g, at, top));
  for (int i = 0; i < 24; i += 8) {
    R(SPRITE_X + i + at) = R(ENEMY_SCREEN_X);
    R(SPRITE_X + 4 + i + at) = R(ENEMY_SCREEN_X) + 6;
    R(SPRITE_LOOK + i + at) = 0x21;
    R(SPRITE_LOOK + 4 + i + at) = 0x61;
  }
  T(6 * (19 + 1) - 1);
  for (int i = 0; i < 6; i++) R(SPRITE_TILE + (u8)(at + 4 * i)) = 0xe1;
  T(8);
  if (!which) R(SPRITE_TILE + at) = 0xe0, T(7);
  else T(1);
  T(2);
  for (int i = 0; i < 6; i++, at += 4) {
    T(14);
    if ((u8)(R(VINE_START_Y) - table(g, SPRITE_Y, at)) >= 0x64) R(SPRITE_Y + at) = AWAY, T(7);
    else T(1);
    T(15);
  }
  T(-1);
  T(9);
}
static void draw_hammer(GAME, u8 x) {
  T(10);
  u8 at = table(g, MISC_SPRITES_AT, x), pose = 0;
  bool turns = false;
  if (R(TIMERS_HELD)) {
    T(1);
  } else {
    T(10);
    turns = (Z(MISC_STATE + x) & 0x7f) == 1;
  }
  if (turns) pose = Z(FRAME) >> 2 & 3, T(12);
  else T(5);
  T(95);
  u8 value = R(MISC_SCREEN_Y) + table(g, 0xe4c4, pose);
  R(SPRITE_Y + at) = value;
  R(SPRITE_Y + 4 + at) = value + table(g, 0xe4cc, pose);
  value = R(MISC_SCREEN_X) + table(g, 0xe4c0, pose);
  R(SPRITE_X + at) = value;
  R(SPRITE_X + 4 + at) = value + table(g, 0xe4c8, pose);
  R(SPRITE_TILE + at) = table(g, 0xe4d0, pose);
  R(SPRITE_TILE + 4 + at) = table(g, 0xe4d4, pose);
  value = table(g, 0xe4d8, pose);
  R(SPRITE_LOOK + at) = value;
  R(SPRITE_LOOK + 4 + at) = value;
  RELOAD(x);
  if (LIKELY(!(R(MISC_OFFSCREEN) & 0xfc))) return T(7);
  T(20);
  Z(MISC_STATE + x) = 0;
  CALL(0xe53d, fill2(g, at, AWAY));
}
static void draw_flag(GAME, u8 x) {
  T(106);
  u8 at = table(g, ENEMY_SPRITES_AT, x), left = R(ENEMY_SCREEN_X), top = Z(OBJ_Y + ENEMY + x);
  R(SPRITE_X + at) = left;
  left += 8;
  R(SPRITE_X + 4 + at) = left;
  R(SPRITE_X + 8 + at) = left;
  Z(5) = left + 12;
  CALL(0xe564, fill2(g, at, top));
  R(SPRITE_Y + 8 + at) = top + 8 + (left + 12 > 0xff);
  Z(2) = R(FLAG_SCORE_Y);
  Z(3) = 1;
  Z(4) = 1;
  for (int i = 0; i < 12; i += 4) R(SPRITE_LOOK + i + at) = 1;
  R(SPRITE_TILE + at) = 0x7e;
  R(SPRITE_TILE + 8 + at) = 0x7e;
  R(SPRITE_TILE + 4 + at) = 0x7f;
  if (R(FLAGPOLE_Y)) {
    T(33);
    u8 which = (u8)(R(FLAG_SCORE) << 1);
    Z(0) = table(g, 0xe541, which);
    CALL(0xe5a4, draw_row(g, at + 12, table(g, 0xe542, which)));
  } else {
    T(1);
  }
  T(15);
  at = table(g, ENEMY_SPRITES_AT, Z(OBJECT));
  if (!(R(ENEMY_OFFSCREEN) & 0xe)) return T(7);
  T(2);
  fill6(g, at, AWAY);
}
static void draw_coin(GAME, u8 x) {
  T(12);
  u8 at = table(g, MISC_SPRITES_AT, x);
  if (Z(MISC_STATE + x) >= 2) { /* its points */
    T(8);
    if (Z(FRAME) & 1) T(1);
    else Z(OBJ_Y + MISC + x)--, T(6);
    T(63);
    CALL(0xe65e, fill2(g, at, Z(OBJ_Y + MISC + x)));
    R(SPRITE_X + at) = R(MISC_SCREEN_X);
    R(SPRITE_X + 4 + at) = R(MISC_SCREEN_X) + 8;
    R(SPRITE_LOOK + at) = 2;
    R(SPRITE_LOOK + 4 + at) = 2;
    R(SPRITE_TILE + at) = 0xf7;
    R(SPRITE_TILE + 4 + at) = 0xfb;
    return;
  }
  T(78);
  R(SPRITE_Y + at) = Z(OBJ_Y + MISC + x);
  R(SPRITE_Y + 4 + at) = Z(OBJ_Y + MISC + x) + 8;
  R(SPRITE_X + at) = R(MISC_SCREEN_X);
  R(SPRITE_X + 4 + at) = R(MISC_SCREEN_X);
  CALL(0xe6ad, fill2(g, at + 1, table(g, 0xe682, Z(FRAME) >> 1 & 3)));
  R(SPRITE_LOOK + at) = 2;
  R(SPRITE_LOOK + 4 + at) = 0x82;
}
static void draw_power_up(GAME) {
  T(55);
  u8 at = R(ENEMY_SPRITES_AT + 5), kind = Z(POWER_UP_KIND);
  Z(2) = R(ENEMY_SCREEN_Y) + 8;
  Z(5) = R(ENEMY_SCREEN_X);
  Z(4) = table(g, 0xe6ce, kind) | R(ENEMY_LOOK + 5);
  push(g, kind);
  Z(7) = 1;
  Z(3) = 1;
  for (u8 i = 0, tiles = (u8)(kind << 2); i < 2; i++, tiles += 2) {
    T(26);
    Z(0) = table(g, 0xe6be, tiles);
    CALL(0xe6ff, draw_row(g, at + 8 * i, table(g, 0xe6bf, tiles)));
    Z(7)--;
  }
  T(-2);
  T(10);
  (void)pop(g);
  if (!kind) {
    T(1);
  } else {
    T(4);
    if (kind == 3) {
      T(1);
    } else {
      T(31); /* flowers and stars change colour */
      Z(0) = kind;
      u8 look = (Z(FRAME) >> 1 & 3) | R(ENEMY_LOOK + 5);
      R(SPRITE_LOOK + at) = look;
      R(SPRITE_LOOK + 4 + at) = look;
      if (LIKELY(kind == 1)) T(1);
      else R(SPRITE_LOOK + 8 + at) = look, R(SPRITE_LOOK + 12 + at) = look, T(10);
      T(22);
      R(SPRITE_LOOK + 4 + at) = table(g, SPRITE_LOOK + 4, at) | 0x40;
      R(SPRITE_LOOK + 12 + at) = table(g, SPRITE_LOOK + 12, at) | 0x40;
    }
  }
  T(3);
  hide_outside(g);
}

/* ---- platforms ---- */

static void draw_large_platform(GAME, u8 x) {
  T(44);
  u8 at = table(g, ENEMY_SPRITES_AT, x);
  Z(2) = at;
  CALL(0xe5d3, stack6(g, at + 3, R(ENEMY_SCREEN_X)));
  RELOAD(x);
  u8 value = Z(OBJ_Y + ENEMY + x);
  CALL(0xe5da, fill4(g, at, value));
  bool small = R(AREA_KIND) == 3;
  if (small) {
    T(1);
  } else {
    T(6);
    small = R(HARD);
    if (LIKELY(!small)) T(1);
  }
  if (small) value = AWAY, T(2);
  T(22);
  at = table(g, ENEMY_SPRITES_AT, x);
  R(SPRITE_Y + 16 + at) = value;
  R(SPRITE_Y + 20 + at) = value;
  value = 0x5b;
  if (R(CLOUDS)) value = 0x75, T(2);
  else T(1);
  T(42);
  CALL(0xe600, fill6(g, at + 1, value));
  CALL(0xe606, fill6(g, at + 2, 2));
  u8 bits;
  CALL(0xe60a, bits = outside_x(g, x + 1));
  at = table(g, ENEMY_SPRITES_AT, x);
  static const int hide[5] = {7, 7, 7, 7, 7};
  for (int i = 0; i < 5; i++, bits <<= 1) {
    push(g, (u8)(bits << 1));
    if (bits & 0x80) R(SPRITE_Y + 4 * i + at) = AWAY, T(hide[i]);
    else T(1);
    (void)pop(g);
    if (i < 4) T(11);
  }
  T(8);
  if (bits & 0x80) R(SPRITE_Y + 20 + at) = AWAY, T(7);
  else T(1);
  T(8);
  if (LIKELY(!(R(ENEMY_OFFSCREEN) & 0x80))) return T(7);
  T(14);
  CALL(0xe651, fill6(g, at, AWAY));
}
static void draw_small_platform(GAME, u8 x) {
  T(83);
  u8 at = table(g, ENEMY_SPRITES_AT, x);
  CALL(0xed6c, fill6(g, at + 1, 0x5b));
  CALL(0xed72, fill6(g, at + 2, 2));
  for (int i = 0; i < 3; i++) {
    R(SPRITE_X + 4 * i + at) = R(ENEMY_SCREEN_X) + 8 * i;
    R(SPRITE_X + 12 + 4 * i + at) = R(ENEMY_SCREEN_X) + 8 * i;
  }
  u8 top = Z(OBJ_Y + ENEMY + x), value = top;
  push(g, top);
  if (top < 0x20) value = AWAY, T(2);
  else T(1);
  T(20);
  CALL(0xed9c, fill3(g, at, value));
  (void)pop(g);
  top += 0x80;
  if (top < 0x20) top = AWAY, T(2);
  else T(1);
  T(26);
  R(SPRITE_Y + 12 + at) = top;
  R(SPRITE_Y + 16 + at) = top;
  R(SPRITE_Y + 20 + at) = top;
  u8 bits = R(ENEMY_OFFSCREEN);
  push(g, bits);
  if (bits & 8) R(SPRITE_Y + at) = AWAY, R(SPRITE_Y + 12 + at) = AWAY, T(12);
  else T(1);
  T(11);
  if (bits & 4) R(SPRITE_Y + 4 + at) = AWAY, R(SPRITE_Y + 16 + at) = AWAY, T(12);
  else T(1);
  T(8);
  (void)pop(g);
  if (bits & 2) R(SPRITE_Y + 8 + at) = AWAY, R(SPRITE_Y + 20 + at) = AWAY, T(12);
  else T(1);
  T(9);
}

/* ---- blocks, fireballs, bubbles ---- */

static void draw_block(GAME, u8 x) {
  T(30);
  Z(2) = R(BLOCK_SCREEN_Y);
  Z(5) = R(BLOCK_SCREEN_X);
  Z(4) = 3;
  Z(3) = 1;
  u8 at = table(g, BLOCK_SPRITES_AT, x);
  for (int i = 0; i < 2; i++) {
    T(22);
    Z(0) = table(g, 0xebcd, 2 * i);
    CALL(0xebef, draw_row(g, at + 8 * i, table(g, 0xebce, 2 * i)));
  }
  T(-1);
  T(15);
  RELOAD(x);
  at = table(g, BLOCK_SPRITES_AT, x);
  if (R(AREA_KIND) == 1) T(1);
  else R(SPRITE_TILE + at) = 0x86, R(SPRITE_TILE + 4 + at) = 0x86, T(12);
  T(8);
  if (table(g, BLOCK_TILE, x) != 0xc4) {
    T(1);
  } else {
    T(22);
    CALL(0xec14, fill4(g, at + 1, 0x87));
    u8 look = 3;
    if (R(AREA_KIND) != 1) look = 1, T(2);
    else T(1);
    T(29);
    R(SPRITE_LOOK + at) = look;
    R(SPRITE_LOOK + 4 + at) = look | 0x40;
    R(SPRITE_LOOK + 12 + at) = look | 0xc0;
    R(SPRITE_LOOK + 8 + at) = (look | 0xc0) & 0x83;
  }
  T(11);
  u8 bits = R(BLOCK_OFFSCREEN);
  push(g, bits);
  if (UNLIKELY(bits & 4)) R(SPRITE_Y + 4 + at) = AWAY, R(SPRITE_Y + 12 + at) = AWAY, T(12);
  else T(1);
  T(4);
  (void)pop(g);
  hide_left(g, at, bits);
}
static u8 mirror(u8 left, u8 middle) {
  int sum = (u8)(left - middle) + left + (left >= middle);
  return (u8)sum + 6 + (sum >> 8);
}
static void draw_chunks(GAME, u8 x) {
  T(14);
  Z(0) = 2;
  u8 tile = 0x75;
  if (Z(PLAYER_TASK) == 5) T(1);
  else Z(0) = 3, tile = 0x84, T(7);
  T(148);
  u8 at = table(g, BLOCK_SPRITES_AT, x);
  CALL(0xec69, fill4(g, at + 1, tile));
  CALL(0xec77, fill4(g, at + 2, ((u8)(Z(FRAME) << 4) & 0xc0) | Z(0)));
  CALL(0xec7f, fill2(g, at, R(BLOCK_SCREEN_Y)));
  R(SPRITE_X + at) = R(BLOCK_SCREEN_X);
  u8 middle = table(g, BLOCK_START_X, x) - R(LEFT_X);
  Z(0) = middle;
  R(SPRITE_X + 4 + at) = mirror(middle, R(BLOCK_SCREEN_X));
  R(SPRITE_Y + 8 + at) = R(BLOCK_SCREEN_Y + 1);
  R(SPRITE_Y + 12 + at) = R(BLOCK_SCREEN_Y + 1);
  R(SPRITE_X + 8 + at) = R(BLOCK_SCREEN_X + 1);
  R(SPRITE_X + 12 + at) = mirror(middle, R(BLOCK_SCREEN_X + 1));
  CALL(0xecbb, hide_left(g, at, R(BLOCK_OFFSCREEN)));
  if (R(BLOCK_OFFSCREEN) & 0x80) {
    T(8);
    CALL(0xecc6, fill2(g, at, AWAY));
  } else {
    T(1);
  }
  T(5);
  if (!(Z(0) & 0x80)) return T(7);
  T(10);
  if (table(g, SPRITE_X, at) < table(g, SPRITE_X + 4, at)) return T(7);
  T(18);
  R(SPRITE_Y + 4 + at) = AWAY;
  R(SPRITE_Y + 12 + at) = AWAY;
}
static void draw_firebar(GAME, u8 at) {
  T(31);
  u8 time = Z(FRAME) >> 2, look = 2;
  push(g, time);
  R(SPRITE_TILE + at) = (time & 1) ^ 0x64;
  (void)pop(g);
  if (time & 2) look = 0xc2, T(2);
  else T(1);
  T(11);
  R(SPRITE_LOOK + at) = look;
}
static void draw_fireball(GAME, u8 x) {
  T(22);
  u8 at = table(g, FIREBALL_SPRITES_AT, x);
  R(SPRITE_Y + at) = R(FIREBALL_SCREEN_Y);
  R(SPRITE_X + at) = R(FIREBALL_SCREEN_X);
  draw_firebar(g, at);
}
static void draw_explosion(GAME, u8 step, u8 at) {
  T(117);
  CALL(0xed1c, fill4(g, at + 1, table(g, 0xed06, step)));
  u8 top = R(FIREBALL_SCREEN_Y) - 4, left = R(FIREBALL_SCREEN_X) - 4;
  R(SPRITE_Y + at) = top;
  R(SPRITE_Y + 8 + at) = top;
  R(SPRITE_Y + 4 + at) = top + 8;
  R(SPRITE_Y + 12 + at) = top + 8;
  R(SPRITE_X + at) = left;
  R(SPRITE_X + 4 + at) = left;
  R(SPRITE_X + 8 + at) = left + 8;
  R(SPRITE_X + 12 + at) = left + 8;
  R(SPRITE_LOOK + at) = 2;
  R(SPRITE_LOOK + 4 + at) = 0x82;
  R(SPRITE_LOOK + 8 + at) = 0x42;
  R(SPRITE_LOOK + 12 + at) = 0xc2;
}
static void draw_fireball_explosion(GAME, u8 x) {
  T(22);
  u8 at = table(g, BLOCK_SPRITES_AT, x), step = Z(FIREBALL_STATE + x)++ >> 1 & 7;
  if (step < 3) return draw_explosion(g, step, at);
  T(13);
  Z(FIREBALL_STATE + x) = 0;
}
static void draw_bubble(GAME, u8 x) {
  T(7);
  if (UNLIKELY(Z(OBJ_Y_PAGE) != 1)) return T(8);
  T(8);
  if (R(BUBBLE_OFFSCREEN) & 8) return T(8);
  T(42);
  u8 at = table(g, BUBBLE_SPRITES_AT, x);
  R(SPRITE_X + at) = R(BUBBLE_SCREEN_X);
  R(SPRITE_Y + at) = R(BUBBLE_SCREEN_Y);
  R(SPRITE_TILE + at) = 0x74;
  R(SPRITE_LOOK + at) = 2;
}

/* ---- enemies ---- */

/* The tiles of an enemy, as an offset. In the zero page: 0xeb its sprites,
   0xec what it does, 0xed its state, 0xef what to draw. */
static u8 enemy_tiles(GAME, u8 tiles, u8 pose) {
  u8 what = Z(0xef);
  T(4);
  if (tiles == 0x24) {
    T(4);
    if (pose == 5) tiles = 0x30, Z(3) = 2, Z(0xec) = 5, T(12);
    else T(1);
    T(3);
  } else {
    T(5);
    if (tiles == 0x90) {
      T(7);
      if (UNLIKELY(Z(0xed) & 0x20)) {
        T(1);
      } else {
        T(8);
        if (R(FRENZY_TIMER) >= 0x10) T(1);
        else tiles = 0x96, T(2);
      }
      T(3);
      return tiles;
    }
    T(8);
    if (what >= 4) {
      T(1);
    } else {
      T(4);
      if (pose < 2) {
        T(1);
      } else {
        T(9);
        tiles = 0x5a;
        if (what == BUZZY_BEETLE) tiles = 0x7e, Z(2)++, T(7);
        else T(1);
      }
    }
    T(7);
    if (Z(0xec) != 4) {
      T(1);
    } else {
      T(14);
      tiles = 0x72;
      Z(2)++;
      if (what == BUZZY_BEETLE) T(1);
      else tiles = 0x66, Z(2)++, T(7);
      T(4);
      if (what != GOOMBA) {
        T(1);
      } else {
        T(9);
        tiles = 0x54;
        if (Z(0xed) & 0x20) T(1);
        else tiles = 0x8a, Z(2)--, T(7);
      }
    }
  }
  T(10);
  bool step = false; /* the second picture at once */
  if (UNLIKELY(what == HAMMER_BRO)) {
    T(5);
    if (!Z(0xed)) {
      T(1);
    } else {
      T(4);
      if (!(Z(0xed) & 8)) return T(2), tiles;
      T(5);
      tiles = 0xb4;
    }
  } else {
    T(5);
    if (tiles == 0x48) {
      T(1);
    } else {
      T(8);
      u8 time = table(g, ENEMY_SLOW_TIMER, Z(OBJECT));
      if (time >= 5) return T(2), tiles;
      T(4);
      if (LIKELY(tiles != 0x3c)) {
        T(1);
      } else {
        T(4);
        if (time == 1) return T(2), tiles;
        T(18);
        Z(2) += 3;
        step = true;
      }
    }
  }
  if (LIKELY(!step)) {
    T(7);
    if (what == GOOMBA) return T(1), tiles;
    T(4);
    if (what == 8) return T(1), tiles;
    T(4);
    if (UNLIKELY(what == PODOBOO)) return T(1), tiles;
    T(4);
    if (UNLIKELY(what >= 0x18)) return T(1), tiles;
    T(6);
    if (UNLIKELY(what == 0x15)) {
      T(10);
      if (R(WORLD) >= 7) return T(1), tiles;
      T(10);
      Z(0xec) = 3;
      return 0xa2;
    }
    T(10);
    if (Z(FRAME) & table(g, 0xe876, 0)) return T(1), tiles;
  }
  T(11);
  if ((Z(0xed) & 0xa0) | R(TIMERS_HELD)) return T(1), tiles;
  T(8);
  return tiles + 6;
}
static void mirror_enemy(GAME, u8 at) {
  T(6);
  if (R(BOWSER_HALF)) return T(4);
  T(10);
  u8 what = Z(0xef), pose = Z(0xec);
  if (UNLIKELY(what == HAMMER_BRO)) return T(3);
  T(5);
  bool whole = false;
  if (UNLIKELY(what == BLOOPER)) {
    T(1);
    whole = true;
  } else {
    T(4);
    if (what == PIRANHA) {
      T(1);
      whole = true;
    } else {
      T(4);
      if (UNLIKELY(what == PODOBOO)) {
        T(1);
        whole = true;
      } else {
        T(4);
        if (what == SPINY) {
          T(4);
          if (pose != 5) {
            T(2);
            goto lakitu;
          }
        } else {
          T(1);
        }
        T(4);
        if (UNLIKELY(what == 0x15)) R(SPRITE_LOOK + 20 + at) = 0x42, T(7);
        else T(1);
        T(4);
        if (pose < 2) {
          T(2);
          goto lakitu;
        }
        whole = true;
      }
    }
  }
  if (LIKELY(whole)) {
    T(6);
    if (R(BOWSER_HALF)) {
      T(2);
      goto lakitu;
    }
    T(27);
    u8 look = table(g, SPRITE_LOOK, at) & 0xa3;
    for (int i = 0; i < 24; i += 8) R(SPRITE_LOOK + i + at) = look;
    look |= 0x40;
    if (pose == 5) look |= 0x80, T(2);
    else T(1);
    T(19);
    for (int i = 4; i < 24; i += 8) R(SPRITE_LOOK + i + at) = look;
    if (pose != 4) {
      T(2);
      goto lakitu;
    }
    T(28);
    look = table(g, SPRITE_LOOK + 8, at) | 0x80;
    R(SPRITE_LOOK + 8 + at) = look;
    R(SPRITE_LOOK + 16 + at) = look;
    look |= 0x40;
    R(SPRITE_LOOK + 12 + at) = look;
    R(SPRITE_LOOK + 20 + at) = look;
  }
lakitu:
  T(7);
  if (what != LAKITU) {
    T(1);
  } else {
    T(6);
    if (!R(ENEMY_FLIP)) {
      T(30);
      R(SPRITE_LOOK + 16 + at) = table(g, SPRITE_LOOK + 16, at) & 0x81;
      u8 look = table(g, SPRITE_LOOK + 20, at) | 0x41;
      R(SPRITE_LOOK + 20 + at) = look;
      if (R(FRENZY_TIMER) >= 0x10) return T(1);
      T(15);
      R(SPRITE_LOOK + 12 + at) = look;
      R(SPRITE_LOOK + 8 + at) = look & 0x81;
      return;
    }
    T(23);
    R(SPRITE_LOOK + at) = table(g, SPRITE_LOOK, at) & 0x81;
    R(SPRITE_LOOK + 4 + at) = table(g, SPRITE_LOOK + 4, at) | 0x41;
  }
  T(7);
  if (LIKELY(what < 0x18)) return T(1);
  T(24);
  R(SPRITE_LOOK + 8 + at) = 0x82;
  R(SPRITE_LOOK + 16 + at) = 0x82;
  R(SPRITE_LOOK + 12 + at) = 0xc2;
  R(SPRITE_LOOK + 20 + at) = 0xc2;
}
static void draw_enemy(GAME, u8 x) {
  T(49);
  Z(2) = Z(OBJ_Y + ENEMY + x);
  Z(5) = R(ENEMY_SCREEN_X);
  Z(0xeb) = table(g, ENEMY_SPRITES_AT, x);
  R(ENEMY_FLIP) = 0;
  Z(3) = Z(OBJ_DIRECTION + ENEMY + x);
  Z(4) = table(g, ENEMY_LOOK, x);
  u8 what = Z(ENEMY_KIND + x);
  if (what != PIRANHA) {
    T(1);
  } else {
    T(6);
    if (Z(ENEMY_VAR_1 + x) & 0x80) {
      T(1);
    } else {
      T(6);
      if (table(g, ENEMY_TIMER, x)) return T(6);
      T(1);
    }
  }
  T(19);
  u8 state = Z(ENEMY_STATE + x), pose = state & 0x1f;
  Z(0xed) = state;
  if (UNLIKELY(what == RETAINER)) pose = 0, Z(3) = 1, what = 0x15, T(9);
  else T(1);
  T(4);
  if (LIKELY(what != CANNON_BULLET)) {
    T(1);
  } else {
    T(13);
    Z(2)--;
    u8 look = 3;
    if (table(g, ENEMY_TIMER, x)) look = 0x23, T(2);
    else T(1);
    T(10);
    Z(4) = look;
    pose = 0;
    Z(0xed) = 0;
    what = 8;
  }
  T(4);
  if (UNLIKELY(what == SPRING)) pose = 3, what = table(g, 0xe878, R(SPRING_STEP)), T(10);
  else T(1);
  T(13);
  Z(0xef) = what;
  Z(0xec) = pose;
  RELOAD(x);
  if (LIKELY(what != PODOBOO)) {
    T(1);
  } else {
    T(6);
    if (Z(OBJ_Y_SPEED + ENEMY + x) & 0x80) T(1);
    else R(ENEMY_FLIP)++, T(6);
  }
  T(6);
  if (!R(BOWSER_HALF)) {
    T(2);
  } else {
    T(6);
    what = 0x16;
    if (R(BOWSER_HALF) == 1) T(1);
    else what = 0x17, T(2);
    T(3);
    Z(0xef) = what;
  }
  T(7);
  if (what != GOOMBA) {
    T(1);
  } else {
    T(8);
    if (Z(ENEMY_STATE + x) < 2) T(1);
    else Z(0xec) = 4, T(5);
    T(8);
    if ((Z(ENEMY_STATE + x) & 0x20) | R(TIMERS_HELD)) {
      T(1);
    } else {
      T(7);
      if (Z(FRAME) & 8) T(1);
      else Z(3) ^= 3, T(8);
    }
  }
  T(25);
  Z(4) |= table(g, 0xe85b, what);
  u8 tiles = table(g, 0xe840, what), half = R(BOWSER_HALF);
  if (UNLIKELY(half)) {
    T(4);
    bool over;
    if (half == 1) {
      T(6);
      if (R(BOWSER_BODY) & 0x80) tiles = 0xde, T(2);
      else T(1);
      T(7);
      over = Z(0xed) & 0x20;
      if (!over) T(1);
    } else {
      T(9);
      if (R(BOWSER_BODY) & 1) tiles = 0xe4, T(2);
      else T(1);
      T(7);
      over = Z(0xed) & 0x20;
      if (over) Z(2) -= 0x10, T(13);
      else T(1);
    }
    if (over) R(ENEMY_FLIP) = tiles, T(4);
    T(3);
  } else {
    T(1);
    tiles = enemy_tiles(g, tiles, Z(0xec));
    T(7);
    if (!(Z(0xed) & 0x20)) {
      T(1);
    } else {
      T(7);
      if (what < 4) T(1);
      else R(ENEMY_FLIP) = 1, Z(0xec) = 0, T(11);
    }
  }
  T(35);
  for (int i = 0; i < 3; i++, tiles += 2) {
    call_push(g, 0xea4f + 3 * i);
    T(11);
    Z(0) = table(g, 0xe73e, tiles);
    draw_row(g, Z(0xeb) + 8 * i, table(g, 0xe73f, tiles));
    call_pop(g);
  }
  u8 at = table(g, ENEMY_SPRITES_AT, Z(OBJECT));
  if (UNLIKELY(what == 8)) return T(3), hide_outside(g);
  T(7);
  if (!R(ENEMY_FLIP)) {
    T(1);
  } else {
    T(31);
    CALL(0xea70, fill6(g, at + 2, table(g, SPRITE_LOOK, at) | 0x80));
    u8 to = at;
    if (what == HAMMER_BRO) {
      T(1);
    } else {
      T(4);
      if (UNLIKELY(what == LAKITU)) {
        T(1);
      } else {
        T(4);
        if (UNLIKELY(what >= 0x15)) T(1);
        else to += 8, T(8);
      }
    }
    T(50);
    push(g, table(g, SPRITE_TILE, to));
    push(g, table(g, SPRITE_TILE + 4, to));
    R(SPRITE_TILE + to) = table(g, SPRITE_TILE + 16, at);
    R(SPRITE_TILE + 4 + to) = table(g, SPRITE_TILE + 20, at);
    R(SPRITE_TILE + 20 + at) = pop(g);
    R(SPRITE_TILE + 16 + at) = pop(g);
  }
  mirror_enemy(g, at);
  hide_outside(g);
}

/* ---- the player ---- */

static void draw_rows(GAME, u8 tiles, u8 at) {
  do {
    T(25);
    Z(0) = table(g, 0xee17, tiles);
    CALL(0xefe4, draw_row(g, at, table(g, 0xee18, tiles)));
    tiles += 2;
    at += 8;
  } while (--Z(7));
  T(-1);
  T(6);
}
static void draw_body(GAME, u8 rows) {
  T(42);
  Z(7) = rows;
  R(SCROLL_PLAYER_X) = R(PLAYER_SCREEN_X);
  Z(5) = R(PLAYER_SCREEN_X);
  Z(2) = R(PLAYER_SCREEN_Y);
  Z(3) = Z(PLAYER_FACING);
  Z(4) = R(PLAYER_LOOK);
  draw_rows(g, R(PLAYER_TILES), R(SPRITES_AT));
}
/* The one of the screen before a level. */
static void draw_intro_player(GAME) {
  T(2 + 6 * (12 + 1) - 1 + 26);
  for (int i = 5; i >= 0; i--) Z(2 + i) = ROM(0xef9e + i);
  CALL(0xefb2, draw_rows(g, 0xb8, 4));
  R(SPRITE_LOOK + 32) = R(SPRITE_LOOK + 36) | 0x40;
}

/* Rows of the table with the player's pictures: the small ones come last. */
static u8 for_size(GAME, u8 row) {
  T(6);
  if (!R(PLAYER_SMALL)) return T(7), row;
  T(14);
  return row + 8;
}
static u8 picture(GAME, u8 row, u8 step) {
  T(16);
  return (u8)(step << 3) + table(g, 0xee07, row) + (step >> 5 & 1);
}
static u8 current_picture(GAME, u8 row) {
  T(7);
  return picture(g, row, R(PLAYER_STEP));
}
static u8 next_picture(GAME, u8 row, u8 steps) {
  T(18);
  Z(0) = steps;
  u8 tiles;
  CALL(0xf071, tiles = current_picture(g, row));
  push(g, tiles);
  if (R(STEP_TIMER)) {
    T(1);
  } else {
    T(21);
    R(STEP_TIMER) = R(PLAYER_STEP_TIME);
    u8 step = R(PLAYER_STEP) + 1;
    if (step >= Z(0)) step = 0, T(2);
    else T(1);
    T(4);
    R(PLAYER_STEP) = step;
  }
  T(10);
  return pop(g);
}
static u8 walk_picture(GAME, u8 row) {
  T(5);
  return next_picture(g, row, 3);
}
static u8 still_picture(GAME, u8 row) {
  T(22);
  CALL(0xf028, row = for_size(g, row));
  R(PLAYER_STEP) = 0;
  return table(g, 0xee07, row);
}
static u8 find_picture(GAME) {
  T(7);
  u8 state = Z(PLAYER_STATE), row;
  if (UNLIKELY(state == 3)) {
    T(9);
    if (!Z(OBJ_Y_SPEED)) return T(1), still_picture(g, 5);
    T(11);
    CALL(0xf04a, row = for_size(g, 5));
    return next_picture(g, row, 2);
  }
  T(4);
  if (UNLIKELY(state == 2)) {
    T(13);
    CALL(0xf036, row = for_size(g, 4));
    return current_picture(g, row);
  }
  T(4);
  if (state == 1) {
    T(6);
    if (R(SWIMMING)) {
      T(20);
      CALL(0xf052, row = for_size(g, 1));
      if (R(JUMP_TIMER) | R(PLAYER_STEP)) return T(1), walk_picture(g, row);
      T(7);
      if (Z(AB_BUTTONS) & SMB_A) return T(1), walk_picture(g, row);
      return current_picture(g, row);
    }
    T(8);
    if (R(CROUCHING)) return T(1), still_picture(g, 6);
    T(5);
    return still_picture(g, 0);
  }
  T(10);
  if (R(CROUCHING)) return T(1), still_picture(g, 6);
  T(10);
  if (!(Z(OBJ_X_SPEED) | Z(LEFT_RIGHT))) return T(1), still_picture(g, 2);
  T(8);
  if (R(PLAYER_SPEED) < 9) {
    T(1);
  } else {
    T(8);
    if (!(Z(OBJ_DIRECTION) & Z(PLAYER_FACING))) return T(2), still_picture(g, 3);
    T(1);
  }
  T(11);
  CALL(0xf03e, row = for_size(g, 4));
  return walk_picture(g, row);
}
static u8 size_picture(GAME) {
  T(11);
  u8 y = R(PLAYER_STEP);
  if (Z(FRAME) & 3) {
    T(1);
  } else {
    T(6);
    if (++y >= 10) y = 0, R(SIZE_CHANGING) = 0, T(6);
    else T(1);
    T(4);
    R(PLAYER_STEP) = y;
  }
  T(6);
  if (!R(PLAYER_SMALL)) {
    T(6);
    return picture(g, 15, table(g, 0xf09c, y));
  }
  T(17);
  u8 row = 9;
  if (table(g, 0xf09c, (u8)(y + 10))) T(1);
  else row = 1, T(2);
  T(10);
  return table(g, 0xee07, row);
}

/* Some pictures are mirrored halves. */
static void mirror_player(GAME) {
  T(11);
  u8 at = R(SPRITES_AT);
  bool four = Z(PLAYER_TASK) == 0x0b;
  if (four) {
    T(2);
  } else {
    T(8);
    u8 tiles = R(PLAYER_TILES);
    if (tiles == 0x50) {
      T(2);
    } else {
      T(4);
      if (tiles == 0xb8) {
        T(2);
      } else {
        T(4);
        if (UNLIKELY(tiles == 0xc0)) {
          T(1);
        } else {
          T(4);
          four = tiles == 0xc8;
          if (!four) return T(7);
        }
      }
    }
  }
  if (four) {
    T(24);
    R(SPRITE_LOOK + 16 + at) = table(g, SPRITE_LOOK + 16, at) & 0x3f;
    R(SPRITE_LOOK + 20 + at) = (table(g, SPRITE_LOOK + 20, at) & 0x3f) | 0x40;
  }
  T(30);
  R(SPRITE_LOOK + 24 + at) = table(g, SPRITE_LOOK + 24, at) & 0x3f;
  R(SPRITE_LOOK + 28 + at) = (table(g, SPRITE_LOOK + 28, at) & 0x3f) | 0x40;
}
static void show_player(GAME, u8 tiles) {
  T(24);
  R(PLAYER_TILES) = tiles;
  CALL(0xef4a, draw_body(g, 4));
  CALL(0xef4d, mirror_player(g));
  if (!R(THROW_TIMER)) {
    T(1);
  } else {
    T(16);
    u8 timer = R(THROW_TIMER);
    R(THROW_TIMER) = 0;
    if (R(STEP_TIMER) >= timer) {
      T(1);
    } else {
      T(24);
      R(THROW_TIMER) = R(STEP_TIMER);
      R(PLAYER_TILES) = table(g, 0xee07, 7);
      u8 rows = 4;
      if (Z(OBJ_X_SPEED) | Z(LEFT_RIGHT)) rows = 3, T(2);
      else T(1);
      T(8);
      CALL(0xef77, draw_body(g, rows));
    }
  }
  T(27);
  Z(0) = R(PLAYER_OFFSCREEN) >> 4;
  u8 at = R(SPRITES_AT) + 0x18;
  for (int i = 0; i < 4; i++, at -= 8) {
    T(9);
    bool out = Z(0) & 1;
    Z(0) >>= 1;
    if (UNLIKELY(out)) {
      T(6);
      CALL(0xef92, fill2(g, at, AWAY));
    } else {
      T(1);
    }
    T(13);
  }
  T(-1);
  T(6);
}
static void show_action(GAME) {
  T(9);
  u8 tiles;
  CALL(0xef34, tiles = find_picture(g));
  show_player(g, tiles);
}
static void draw_player(GAME) {
  T(6);
  if (!R(INJURY_TIMER)) {
    T(1);
  } else {
    T(7);
    if (Z(FRAME) & 1) return T(8);
  }
  T(7);
  if (Z(PLAYER_TASK) == 0x0b) return T(8), show_player(g, table(g, 0xee07, 14));
  T(6);
  u8 tiles;
  if (R(SIZE_CHANGING)) {
    T(11);
    CALL(0xef3a, tiles = size_picture(g));
    return show_player(g, tiles);
  }
  T(6);
  if (!R(SWIMMING)) return T(1), show_action(g);
  T(7);
  if (!Z(PLAYER_STATE)) return T(1), show_action(g);
  T(13);
  CALL(0xef09, show_action(g));
  if (Z(FRAME) & 4) return T(7);
  T(13); /* the feet kick */
  u8 at = R(SPRITES_AT), kick = 0;
  if (Z(PLAYER_FACING) & 1) T(1);
  else at += 4, T(8);
  T(6);
  if (!R(PLAYER_SMALL)) {
    T(1);
  } else {
    T(10);
    if (table(g, SPRITE_TILE + 24, at) == ROM(0xeeb5)) return T(7);
    T(2);
    kick = 1;
  }
  T(15);
  R(SPRITE_TILE + 24 + at) = table(g, 0xeee7, kick);
}
