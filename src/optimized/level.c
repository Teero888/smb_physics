/* Builds the level, one column of 13 blocks at a time, from the objects in its
   data. Up to three objects can be under way at once; "slot" is which. */

static u8 column_x(GAME) {
  T(18);
  return (u8)(R(LEVEL_COLUMN) << 4);
}
static u8 row_y(GAME) {
  T(21);
  return (u8)((Z(7) << 4) + 32);
}

/* The object's row, into 7, and its length or height. */
static u8 object_size(GAME, u8 slot) {
  T(31);
  u8 y = table(g, LEVEL_OBJECT_AT, slot);
  Z(7) = load(g, AREA_DATA, y) & 0xf;
  y++;
  return load(g, AREA_DATA, y) & 0xf;
}

/* Starts counting the object's columns down; true if this is the first. */
static bool start_length(GAME, u8 slot, u8 length) {
  T(8);
  if (table(g, LEVEL_OBJECT_LENGTH, slot) & 0x80) {
    T(15);
    R(LEVEL_OBJECT_LENGTH + slot) = length;
    return true;
  }
  T(7);
  return false;
}
static bool start_sized(GAME, u8 slot, u8 *size) {
  T(6);
  CALL(0x9bac, *size = object_size(g, slot));
  return start_length(g, slot, *size);
}

/* Draws the block down the column, behind what is there already. Returns the
   row after the last. */
static u8 draw_down(GAME, u8 block, u8 row, u8 height) {
  for (;;) {
    T(10);
    R(LEVEL_OBJECT_HEIGHT) = height;
    u8 old = table(g, COLUMN, row);
    bool draw = true;
    if (!old) {
      T(1);
    } else {
      T(4);
      if (UNLIKELY(old == 0x17)) {
        T(1);
        draw = false;
      } else {
        T(4);
        if (UNLIKELY(old == 0x1a)) {
          T(1);
          draw = false;
        } else {
          T(4);
          if (UNLIKELY(old == 0xc0)) {
            T(1);
          } else {
            T(4);
            if (UNLIKELY(old > 0xc0)) {
              T(1);
              draw = false;
            } else {
              T(4);
              if (old != 0x54) {
                T(1);
              } else {
                T(4);
                if (block == 0x50) T(1), draw = false;
              }
            }
          }
        }
      }
    }
    if (LIKELY(draw)) T(5), R(COLUMN + row) = block;
    T(6);
    row++;
    if (row >= 13) return T(7), row;
    T(8);
    height = R(LEVEL_OBJECT_HEIGHT) - 1;
    if (height & 0x80) return T(6), row;
    T(1);
  }
}

/* The same over the whole width of an object. */
static void build_row(GAME) {
  T(12);
  u8 kept = pop(g);
  draw_down(g, kept, Z(7), 0);
}
static void row_of(GAME, u8 slot, u8 block) {
  T(9);
  push(g, block);
  u8 length;
  CALL(0x9a45, start_sized(g, slot, &length));
  build_row(g);
}
static void column_of(GAME, u8 slot, u8 block) {
  T(19);
  push(g, block);
  u8 height;
  CALL(0x9a60, height = object_size(g, slot));
  u8 kept = pop(g);
  draw_down(g, kept, Z(7), height);
}

static void change_scenery(GAME, u8 slot) {
  T(18);
  u8 y = table(g, LEVEL_OBJECT_AT, slot) + 1, a = load(g, AREA_DATA, y);
  push(g, a);
  if (a & 0x40) {
    T(11);
    (void)pop(g);
    a &= 7;
    if (a >= 4) {
      T(6);
      R(BACKGROUND_COLOR) = a;
      a = 0;
    } else {
      T(1);
    }
    T(10);
    R(FOREGROUND) = a;
  } else {
    T(37);
    R(GROUND_PATTERN) = a & 0xf;
    (void)pop(g);
    R(BACKGROUND) = a >> 4 & 3;
  }
}

static void lock_scroll(GAME) {
  T(16);
  R(SCROLL_LOCK) ^= 1;
}

static void remove_enemies(GAME, u8 kind) {
  T(7);
  Z(0) = kind;
  for (int x = 4; x >= 0; x--) {
    T(14);
    if (Z(ENEMY_KIND + x) == kind) Z(ENEMY_ACTIVE + x) = 0, T(4);
    else T(1);
  }
  T(-1);
  T(6);
}

static void warp_zone(GAME) {
  T(8);
  u8 which = 4;
  if (R(WORLD)) {
    T(10);
    which = 5;
    if (R(AREA_KIND) == 1) which = 6, T(2);
    else T(1);
  } else {
    T(2);
  }
  T(20);
  R(WARP_ZONE) = which;
  CALL(0x9705, write_text(g, which));
  CALL(0x970a, remove_enemies(g, PIRANHA));
  lock_scroll(g);
}

static void order_frenzy(GAME) {
  T(9);
  u8 kind = table(g, 0x9720, Z(0));
  for (int y = 4;; y--) {
    T(4);
    if (y < 0) {
      T(1);
      break;
    }
    T(6);
    if (kind == Z(ENEMY_KIND + y)) {
      T(2);
      kind = 0;
      break;
    }
    T(1);
  }
  T(10);
  R(FRENZY_NEXT) = kind;
}

static void ledge_end(GAME, u8 block) {
  T(8);
  draw_down(g, block, Z(7), 0);
}
static void ledge_trunk(GAME, u8 block, u8 row) {
  T(7);
  draw_down(g, block, row + 1, 15);
}

static void tree(GAME, u8 slot) {
  T(12);
  u8 width, left;
  CALL(0x974c, width = object_size(g, slot));
  left = table(g, LEVEL_OBJECT_LENGTH, slot);
  if (!left) {
    T(6);
    return ledge_end(g, 0x18);
  }
  T(2);
  if (left & 0x80) {
    T(17);
    R(LEVEL_OBJECT_LENGTH + slot) = width;
    if (R(LEVEL_PAGE) | R(LEVEL_COLUMN)) {
      T(5);
      return ledge_end(g, 0x16);
    }
    T(1);
  } else {
    T(1);
  }
  T(15);
  u8 row = Z(7);
  R(COLUMN + row) = 0x17;
  ledge_trunk(g, 0x4c, row);
}

static void mushroom(GAME, u8 slot) {
  T(11);
  u8 length;
  bool first;
  CALL(0x9778, first = start_sized(g, slot, &length));
  Z(6) = length;
  if (first) {
    T(16);
    R(LEDGE_HALF + slot) = table(g, LEVEL_OBJECT_LENGTH, slot) >> 1;
    return ledge_end(g, 0x19);
  }
  T(9);
  u8 left = table(g, LEVEL_OBJECT_LENGTH, slot);
  if (!left) return T(1), ledge_end(g, 0x1b);
  T(22);
  Z(6) = table(g, LEDGE_HALF, slot);
  u8 row = Z(7);
  R(COLUMN + row) = 0x1a;
  if (left != Z(6)) return T(7);
  T(11);
  row++;
  R(COLUMN + row) = 0x4f;
  ledge_trunk(g, 0x50, row);
}

static void cannon(GAME, u8 slot) {
  T(22);
  u8 height, row;
  CALL(0x9a69, height = object_size(g, slot));
  row = Z(7);
  R(COLUMN + row) = 0x64;
  row++;
  if (height-- == 0) {
    T(1);
  } else {
    T(13);
    R(COLUMN + row) = 0x65;
    row++;
    if (height-- == 0) {
      T(1);
    } else {
      T(8);
      CALL(0x9a82, draw_down(g, 0x66, row, height));
    }
  }
  T(41);
  u8 at = R(CANNON_AT);
  CALL(0x9a88, R(CANNON_Y + at) = row_y(g));
  R(CANNON_PAGE + at) = R(LEVEL_PAGE);
  CALL(0x9a94, R(CANNON_X + at) = column_x(g));
  at++;
  if (at >= 6) at = 0, T(2);
  else T(1);
  T(10);
  R(CANNON_AT) = at;
}

static void style_object(GAME, u8 slot) {
  T(10);
  switch (jump_index(g, 0x9743, R(LEVEL_STYLE))) {
  case 0: return tree(g, slot);
  case 1: return mushroom(g, slot);
  case 2: return cannon(g, slot);
  default: LEAVE();
  }
}

static void pulley(GAME, u8 slot) {
  T(10);
  u8 length, part = 0;
  bool first;
  CALL(0x97ba, first = start_sized(g, slot, &length));
  if (first) {
    T(1);
  } else {
    T(8);
    part = 1;
    if (!table(g, LEVEL_OBJECT_LENGTH, slot)) part = 2, T(2);
    else T(1);
  }
  T(14);
  R(COLUMN) = ROM(0x97b7 + part);
}

/* The first free enemy, or 5. */
static u8 free_enemy(GAME) {
  T(2);
  for (u8 x = 0;; ) {
    T(8);
    if (!Z(ENEMY_ACTIVE + x)) return T(7), x;
    T(6);
    if (++x == 5) return T(6), x;
    T(1);
  }
}

static void castle(GAME, u8 slot) {
  T(34);
  u8 row, y, left;
  CALL(0x9806, row = object_size(g, slot));
  Z(7) = row;
  CALL(0x980d, start_length(g, slot, 4));
  push(g, slot);
  y = table(g, LEVEL_OBJECT_LENGTH, slot);
  row = Z(7);
  Z(6) = 0xb;
  for (;;) {
    T(20);
    R(COLUMN + row) = table(g, 0x97cf, y);
    row++;
    if (Z(6)) y += 5, Z(6)--, T(15);
    else T(1);
    if (row == 0xb) break;
    T(1);
  }
  T(12);
  (void)pop(g);
  if (!R(LEVEL_PAGE)) return T(7);
  T(8);
  left = table(g, LEVEL_OBJECT_LENGTH, slot);
  if (left != 1) {
    T(5);
    if (Z(7)) {
      T(1);
    } else {
      T(4);
      if (left == 3) goto stop;
    }
    T(4);
    if (left != 2) return T(7);
    T(59);
    u8 a, x;
    CALL(0x984b, a = column_x(g));
    push(g, a);
    CALL(0x984f, x = free_enemy(g));
    Z(OBJ_X + ENEMY + x) = pop(g);
    Z(OBJ_PAGE + ENEMY + x) = R(LEVEL_PAGE);
    Z(OBJ_Y_PAGE + ENEMY + x) = 1;
    Z(ENEMY_ACTIVE + x) = 1;
    Z(OBJ_Y + ENEMY + x) = 0x90;
    Z(ENEMY_KIND + x) = STAR_FLAG;
    return;
  }
stop: /* where the player stops, inside */
  T(left == 1 ? 1 : 1);
  T(12);
  R(COLUMN + 10) = 0x52;
}

static void water_pipe(GAME, u8 slot) {
  T(33);
  CALL(0x986f, object_size(g, slot));
  table(g, LEVEL_OBJECT_LENGTH, slot);
  R(COLUMN + Z(7)) = 0x6b;
  R(COLUMN + 1 + Z(7)) = 0x6c;
}

/* A pipe on its side, with the one that goes up from it. True if this column
   has none of that. */
static bool side_pipe(GAME, u8 slot, u8 y) {
  T(27);
  y -= 2;
  Z(5) = y;
  u8 left = table(g, LEVEL_OBJECT_LENGTH, slot), row = y + 1;
  Z(6) = left;
  u8 block = table(g, 0x989f, left);
  bool none = !block;
  if (block) {
    T(13);
    CALL(0x98ca, row = draw_down(g, block, 0, Z(5)));
  } else {
    T(1);
  }
  T(27);
  R(COLUMN + row) = table(g, 0x98a3, left);
  R(COLUMN + 1 + row) = table(g, 0x98a7, left);
  return none;
}

static void intro_pipe(GAME, u8 slot) {
  T(18);
  bool none;
  CALL(0x9884, start_length(g, slot, 3));
  CALL(0x9889, none = side_pipe(g, slot, 10));
  if (none) return T(7);
  T(2);
  for (int x = 6; x >= 0; x--) {
    T(12);
    R(COLUMN + x) = 0;
  }
  T(-1);
  T(14);
  R(COLUMN + 7) = table(g, 0x98dd, Z(6));
}

static void exit_pipe(GAME, u8 slot) {
  T(14);
  u8 y;
  CALL(0x98ad, start_length(g, slot, 3));
  CALL(0x98b0, y = object_size(g, slot));
  side_pipe(g, slot, y);
}

static u8 pipe_height(GAME, u8 slot) {
  T(31);
  u8 size;
  CALL(0x993b, start_length(g, slot, 1));
  CALL(0x993e, size = object_size(g, slot));
  Z(6) = size & 7;
  return table(g, LEVEL_OBJECT_LENGTH, slot);
}

static void pipe(GAME, u8 slot) {
  T(11);
  u8 side, left;
  CALL(0x98e5, side = pipe_height(g, slot));
  if (Z(0)) side += 4, T(8);
  else T(1);
  T(15);
  push(g, side);
  if (R(AREA_NUMBER) | R(WORLD)) {
    T(6);
    left = table(g, LEVEL_OBJECT_LENGTH, slot);
    if (left) {
      T(8);
      u8 x;
      CALL(0x98ff, x = free_enemy(g));
      if (x < 5) {
        T(56);
        u8 a;
        CALL(0x9904, a = column_x(g));
        Z(OBJ_X + ENEMY + x) = a + 8;
        Z(OBJ_PAGE + ENEMY + x) = R(LEVEL_PAGE) + (a + 8 > 0xff);
        Z(OBJ_Y_PAGE + ENEMY + x) = 1;
        Z(ENEMY_ACTIVE + x) = 1;
        CALL(0x9919, a = row_y(g));
        Z(OBJ_Y + ENEMY + x) = a;
        Z(ENEMY_KIND + x) = PIRANHA;
        CALL(0x9922, init_piranha(g, x));
      } else {
        T(1);
      }
    } else {
      T(2);
    }
  } else {
    T(2);
  }
  T(32);
  side = pop(g);
  u8 row = Z(7);
  R(COLUMN + row) = table(g, 0x98dd, side);
  row++;
  u8 block = table(g, 0x98df, side);
  draw_down(g, block, row, Z(6) - 1);
}

static void water_hole(GAME, u8 slot) {
  T(21);
  u8 length;
  CALL(0x9957, start_sized(g, slot, &length));
  R(COLUMN + 10) = 0x86;
  draw_down(g, 0x87, 11, 1);
}

static void question_row(GAME, u8 slot, u8 row) {
  T(28);
  push(g, row);
  u8 length;
  CALL(0x996e, start_sized(g, slot, &length));
  R(COLUMN + pop(g)) = 0xc0;
}

static void bridge(GAME, u8 slot, u8 row) {
  T(31);
  push(g, row);
  u8 length;
  CALL(0x9982, start_sized(g, slot, &length));
  row = pop(g);
  R(COLUMN + row) = 0x0b;
  draw_down(g, 0x63, row + 1, 0);
}

static void flag_balls(GAME, u8 slot) {
  T(13);
  u8 height;
  CALL(0x9994, height = object_size(g, slot));
  draw_down(g, 0x6d, 2, height);
}

static void flagpole(GAME) {
  T(73);
  R(COLUMN) = 0x24;
  CALL(0x99a9, draw_down(g, 0x25, 1, 8));
  R(COLUMN + 10) = 0x61;
  u8 a;
  CALL(0x99b1, a = column_x(g));
  Z(OBJ_X + ENEMY + 5) = a - 8;
  Z(OBJ_PAGE + ENEMY + 5) = R(LEVEL_PAGE) - (a < 8);
  Z(OBJ_Y + ENEMY + 5) = 0x30;
  R(FLAG_SCORE_Y) = 0xb0;
  Z(ENEMY_KIND + 5) = FLAGPOLE_FLAG;
  Z(ENEMY_ACTIVE + 5)++;
}

static void rope(GAME, u8 row, u8 height) {
  T(5);
  draw_down(g, 0x40, row, height);
}
static void balance_rope(GAME, u8 slot) {
  T(31);
  push(g, slot);
  CALL(0x99df, draw_down(g, 0x44, 1, 15));
  (void)pop(g);
  u8 height;
  CALL(0x99e4, height = object_size(g, slot));
  rope(g, 1, height);
}

static void column_at(GAME, u8 block, u8 row) {
  T(5);
  draw_down(g, block, row, 0);
}
static void chain(GAME) {
  T(14);
  u8 y = Z(0);
  u8 row = table(g, 0x99f9, y);
  column_at(g, table(g, 0x99fc, y), row);
}

static void stairs(GAME, u8 slot) {
  T(8);
  u8 length;
  bool first;
  CALL(0x9ab7, first = start_sized(g, slot, &length));
  if (first) T(6), R(STAIRS_AT) = 9;
  else T(1);
  T(25);
  u8 step = --R(STAIRS_AT);
  u8 row = table(g, 0x9aae, step);
  draw_down(g, 0x61, row, table(g, 0x9aa5, step));
}

static void spring(GAME, u8 slot) {
  T(85);
  u8 x, a;
  CALL(0x9ad3, object_size(g, slot));
  CALL(0x9ad6, x = free_enemy(g));
  CALL(0x9ad9, a = column_x(g));
  Z(OBJ_X + ENEMY + x) = a;
  Z(OBJ_PAGE + ENEMY + x) = R(LEVEL_PAGE);
  CALL(0x9ae3, a = row_y(g));
  Z(OBJ_Y + ENEMY + x) = a;
  Z(ENEMY_VAR_1 + x) = a;
  Z(ENEMY_KIND + x) = SPRING;
  Z(OBJ_Y_PAGE + ENEMY + x) = 1;
  Z(ENEMY_ACTIVE + x)++;
  R(COLUMN + Z(7)) = 0x67;
  R(COLUMN + 1 + Z(7)) = 0x68;
}

static u8 small_kind(GAME) {
  T(15);
  return Z(0);
}
static void bumpable(GAME, u8 slot, u8 which) {
  T(16);
  push(g, table(g, 0xbde8, which));
  CALL(0x9b30, object_size(g, slot));
  build_row(g);
}
static void question_block(GAME, u8 slot) {
  T(9);
  u8 which;
  CALL(0x9b0e, which = small_kind(g));
  bumpable(g, slot, which);
}
static void brick_with_item(GAME, u8 slot) {
  T(19);
  u8 which;
  CALL(0x9b19, which = small_kind(g));
  Z(7) = which;
  if (R(AREA_KIND) == 1) T(1);
  else which += 5, T(2);
  T(7);
  bumpable(g, slot, which);
}
static void hidden_1up(GAME, u8 slot) {
  T(6);
  if (!R(HIDDEN_1UP)) return T(7);
  T(9);
  R(HIDDEN_1UP) = 0;
  brick_with_item(g, slot);
}

static void hole(GAME, u8 slot) {
  T(8);
  u8 length;
  bool first;
  CALL(0x9b41, first = start_sized(g, slot, &length));
  if (first) {
    T(6);
    if (!R(AREA_KIND)) { /* a whirlpool */
      T(55);
      u8 at = R(CANNON_AT), a;
      CALL(0x9b4e, a = column_x(g));
      R(CANNON_X + at) = a - 16;
      R(CANNON_PAGE + at) = R(LEVEL_PAGE) - (a < 16);
      R(CANNON_Y + at) = (u8)((length + 2) << 4);
      at++;
      if (at >= 5) at = 0, T(2);
      else T(1);
      T(4);
      R(CANNON_AT) = at;
    } else {
      T(1);
    }
  } else {
    T(1);
  }
  T(12);
  draw_down(g, table(g, 0x9b3d, R(AREA_KIND)), 8, 15);
}

static void draw_object(GAME, u8 slot, u16 routine) {
  switch (routine) {
  case 0x98e5: return pipe(g, slot);
  case 0x9740: return style_object(g, slot);
  case 0x9a2e: {
    T(10);
    u8 y = R(AREA_KIND);
    if (R(CLOUDS)) y = 4, T(2);
    else T(1);
    T(7);
    return row_of(g, slot, table(g, 0x9a29, y));
  }
  case 0x9a3e: T(8); return row_of(g, slot, table(g, 0x9a25, R(AREA_KIND)));
  case 0x99f2: T(11); return row_of(g, slot, table(g, 0x99ee, R(AREA_KIND)));
  case 0x9a50: T(11); return column_of(g, slot, table(g, 0x9a29, R(AREA_KIND)));
  case 0x9a59: T(8); return column_of(g, slot, table(g, 0x9a25, R(AREA_KIND)));
  case 0x9b41: return hole(g, slot);
  case 0x97ba: return pulley(g, slot);
  case 0x9979: T(10); return bridge(g, slot, 6);
  case 0x997c: T(6); return bridge(g, slot, 7);
  case 0x997f: T(2); return bridge(g, slot, 9);
  case 0x9957: return water_hole(g, slot);
  case 0x9968: T(6); return question_row(g, slot, 3);
  case 0x996b: T(2); return question_row(g, slot, 7);
  case 0x99d0: T(7); return rope(g, 0, 15);
  case 0x99d7: return balance_rope(g, slot);
  case 0x9806: return castle(g, slot);
  case 0x9ab7: return stairs(g, slot);
  case 0x98ab: return exit_pipe(g, slot);
  case 0x9994: return flag_balls(g, slot);
  case 0x9b0e: return question_block(g, slot);
  case 0x9b01: return hidden_1up(g, slot);
  case 0x9b14: T(6); R(BRICK_COIN_FLAG) = 0; return brick_with_item(g, slot);
  case 0x9b19: return brick_with_item(g, slot);
  case 0x986f: return water_pipe(g, slot);
  case 0x9a19:
    T(11);
    CALL(0x9a19, object_size(g, slot));
    return column_at(g, 0xc4, Z(7));
  case 0x9ad3: return spring(g, slot);
  case 0x9882: return intro_pipe(g, slot);
  case 0x999e: return flagpole(g);
  case 0x9a09: T(6); R(UPLOAD_FROM) = 8; return chain(g);
  case 0x9a0e: return chain(g);
  case 0x9a01:
    T(11);
    CALL(0x9a03, start_length(g, slot, 12));
    return chain(g);
  case 0x96f2: return warp_zone(g);
  case 0x970d: return lock_scroll(g);
  case 0x972b: return order_frenzy(g);
  case 0x9645: return T(6);
  case 0x96c5: return change_scenery(g, slot);
  default: LEAVE();
  }
}

static void next_object(GAME) {
  T(24);
  R(LEVEL_DATA_AT) += 2;
  R(LEVEL_DATA_PAGE_SET) = 0;
}

static void decode_object(GAME, u8 slot, u8 y) {
  T(6);
  if (table(g, LEVEL_OBJECT_LENGTH, slot) & 0x80) T(1);
  else T(4), y = table(g, LEVEL_OBJECT_AT, slot);
  T(11);
  u8 a = load(g, AREA_DATA, y);
  if (UNLIKELY(a == 0xfd)) return T(7);
  T(6);
  u8 row = a & 0xf, base = 16;
  if (UNLIKELY(row == 15)) {
    T(1);
  } else {
    T(6);
    base = 8;
    if (row == 12) T(1);
    else base = 0, T(2);
  }
  T(10);
  Z(7) = base;
  slot = Z(OBJECT);
  u8 kind;
  if (row == 14) {
    T(11);
    Z(7) = 0;
    kind = 0x2e;
  } else {
    T(5);
    if (row == 13) {
      T(16);
      Z(7) = 0x22;
      y++;
      if (UNLIKELY(!(load(g, AREA_DATA, y) & 0x40))) return T(8);
      T(16);
      kind = load(g, AREA_DATA, y) & 0x7f;
      if (UNLIKELY(kind == 0x4b)) R(LOOP_COMMAND)++, T(6);
      else T(1);
      kind &= 0x3f;
    } else {
      T(5);
      if (row >= 12) {
        T(11);
        y++;
        kind = load(g, AREA_DATA, y) & 0x70;
      } else {
        T(11);
        y++;
        kind = load(g, AREA_DATA, y) & 0x70;
        if (!kind) {
          T(15);
          Z(7) = 0x16;
          kind = load(g, AREA_DATA, y) & 0xf;
          goto small;
        }
        T(14);
        Z(0) = kind;
        if (kind == 0x70) { /* a pipe, that may lead somewhere */
          T(9);
          if (load(g, AREA_DATA, y) & 8) Z(0) = kind = 0, T(5);
          else T(1);
        } else {
          T(2);
        }
      }
      T(8);
      kind >>= 4;
    }
  }
small:
  T(9);
  Z(0) = kind;
  if (table(g, LEVEL_OBJECT_LENGTH, slot) & 0x80) {
    T(10);
    if (R(LEVEL_DATA_PAGE) != R(LEVEL_PAGE)) {
      T(15);
      if ((load(g, AREA_DATA, R(LEVEL_DATA_AT)) & 0xf) != 14) return T(7);
      T(6);
      if (!R(BACKLOADING)) return T(6);
      T(1);
    } else {
      T(7);
      if (R(BACKLOADING)) {
        T(19);
        R(BACKLOADING) = 0;
        R(BEHIND_LEVEL) = 0;
        Z(OBJECT) = 0;
        return;
      }
      T(26);
      if (load(g, AREA_DATA, R(LEVEL_DATA_AT)) >> 4 != R(LEVEL_COLUMN)) return T(7);
    }
    T(15);
    R(LEVEL_OBJECT_AT + slot) = R(LEVEL_DATA_AT);
    CALL(0x965c, next_object(g));
  } else {
    T(1);
  }
  T(14);
  draw_object(g, slot, jump_table(g, 0x9664, Z(0) + Z(7)));
}

static void run_objects(GAME) {
  uint64_t start = w->cycles;
  do {
    if (TOO_LONG(start)) return;
    T(2);
    for (u8 slot = 2; !(slot & 0x80); slot--) {
      T(22);
      Z(OBJECT) = slot;
      R(BEHIND_LEVEL) = 0;
      u8 y = R(LEVEL_DATA_AT);
      bool decode = true;
      if (UNLIKELY(load(g, AREA_DATA, y) == 0xfd)) {
        T(1);
        goto ready;
      }
      T(6);
      if (!(table(g, LEVEL_OBJECT_LENGTH, slot) & 0x80)) {
        T(1);
        goto ready;
      }
      T(24);
      if (load(g, AREA_DATA, y + 1) & 0x80) {
        T(6);
        if (!R(LEVEL_DATA_PAGE_SET)) R(LEVEL_DATA_PAGE_SET)++, R(LEVEL_DATA_PAGE)++, T(12);
        else T(1);
      } else {
        T(1);
      }
      u8 row = load(g, AREA_DATA, y) & 0xf;
      if (row == 13) {
        T(13);
        if (LIKELY(load(g, AREA_DATA, y + 1) & 0x40)) {
          T(1);
        } else {
          T(6);
          if (R(LEVEL_DATA_PAGE_SET)) {
            T(1);
          } else {
            T(22);
            R(LEVEL_DATA_PAGE) = load(g, AREA_DATA, y + 1) & 0x1f;
            R(LEVEL_DATA_PAGE_SET)++;
            decode = false;
          }
        }
      } else {
        T(5);
        if (row == 14) {
          T(6);
          if (R(BACKLOADING)) {
            T(1);
            goto ready;
          }
        } else {
          T(1);
        }
      }
      if (LIKELY(decode)) {
        T(10);
        if (R(LEVEL_DATA_PAGE) < R(LEVEL_PAGE)) {
          T(7);
          R(BEHIND_LEVEL)++;
          decode = false;
        }
      }
      if (LIKELY(decode)) {
      ready:
        T(9);
        CALL(0x9565, decode_object(g, slot, y));
      } else {
        T(6);
        CALL(0x956e, next_object(g));
      }
      T(13);
      slot = Z(OBJECT);
      if (table(g, LEVEL_OBJECT_LENGTH, slot) & 0x80) T(1);
      else R(LEVEL_OBJECT_LENGTH + slot)--, T(7);
      T(1);
    }
    T(-1);
    T(6);
    if (R(BEHIND_LEVEL)) {
      T(1);
      continue;
    }
    T(6);
    if (!R(BACKLOADING)) break;
    T(1);
  } while (1);
  T(6);
}

/* Where the level's column is kept: 16 to a page, two of them. */
static void find_column(GAME, u8 column) {
  T(41);
  push(g, column);
  u8 y = column >> 4;
  Z(7) = table(g, 0x9bdf, y);
  (void)pop(g);
  Z(6) = (column & 0xf) + table(g, 0x9bdd, y);
}

static void draw_background(GAME) {
  T(4);
  u8 a = R(LEVEL_PAGE);
  for (;;) { /* it repeats every three pages */
    T(4);
    if ((u8)(a - 3) & 0x80) {
      T(1);
      break;
    }
    T(6);
    a -= 3;
    if (UNLIKELY(a & 0x80)) break;
    T(1);
  }
  T(24);
  int sum = (u8)(a << 4) + table(g, 0x92f6, R(BACKGROUND)) + (a >> 4 & 1);
  sum = (sum & 0xff) + R(LEVEL_COLUMN) + (sum >> 8);
  u8 bits = table(g, 0x92fa, (u8)sum);
  if (!bits) return T(1);
  T(38);
  push(g, bits);
  Z(0) = (bits & 0xf) - 1;
  u8 x = Z(0) * 3 + (Z(0) >> 7), y = pop(g) >> 4;
  Z(0) = 3;
  for (;;) {
    T(17);
    R(COLUMN + y) = table(g, 0x938a, x);
    x++, y++;
    if (y == 11) return T(1);
    T(7);
    if (!--Z(0)) return;
    T(1);
  }
}

static void draw_foreground(GAME) {
  T(6);
  u8 y = table(g, 0x93ad, R(FOREGROUND));
  for (int x = 0; x < 13; x++, y++) {
    T(15);
    u8 block = table(g, 0x93b1, y);
    if (block) R(COLUMN + x) = block, T(5);
    else T(1);
  }
  T(-1);
}

static void draw_ground(GAME) {
  T(6);
  u8 kind = R(AREA_KIND), block;
  bool castle_water = false;
  if (LIKELY(kind)) {
    T(1);
  } else {
    T(8);
    castle_water = R(WORLD) == 7;
    if (castle_water) T(5);
    else T(1);
  }
  if (UNLIKELY(castle_water)) {
    block = 0x62;
  } else {
    T(10);
    block = table(g, 0x93d8, kind);
    if (R(CLOUDS)) block = 0x88, T(2);
    else T(1);
  }
  T(13);
  Z(7) = block;
  u8 x = 0, y = (u8)(R(GROUND_PATTERN) << 1);
  do {
    T(18);
    Z(0) = table(g, 0x93dc, y);
    Z(1) = y + 1;
    if (R(CLOUDS)) {
      T(4);
      if (x) Z(0) &= 8, T(8);
      else T(1);
    } else {
      T(1);
    }
    T(2);
    for (int bit = 0; bit < 8; bit++) {
      T(15);
      if (table(g, BITS, (u8)bit) & Z(0)) R(COLUMN + x) = Z(7), T(8);
      else T(1);
      if (++x == 13) return T(1);
      T(8);
      if (R(AREA_KIND) == 2) {
        T(4);
        if (x == 11) Z(7) = 0x54, T(5);
        else T(1);
      } else {
        T(1);
      }
      T(7);
    }
    T(-1);
    T(6);
    y = Z(1);
  } while (y);
  T(-1);
}

static void build_column(GAME) {
  T(6);
  if (R(BACKLOADING)) {
    T(6);
    CALL(0x9401, run_objects(g));
  } else {
    T(1);
  }
  T(4);
  for (int x = 12; x >= 0; x--) {
    T(10);
    R(COLUMN + x) = 0;
  }
  T(-1);
  T(6);
  if (R(BACKGROUND)) draw_background(g);
  else T(1);
  T(6);
  if (R(FOREGROUND)) draw_foreground(g);
  else T(1);
  draw_ground(g);
  T(20);
  CALL(0x94d3, run_objects(g));
  CALL(0x94d9, find_column(g, R(COLUMN_AT)));
  for (int x = 0; x < 13; x++) {
    T(52);
    u8 y = (u8)(x << 4), block = R(COLUMN + x);
    Z(0) = y;
    /* only blocks that can be touched are kept */
    if (block < ROM(0x9504 + (block >> 6))) block = 0, T(2);
    else T(1);
    store(g, 6, y, block);
  }
  T(-2);
  T(6);
}

static void next_column(GAME) {
  T(14);
  R(LEVEL_COLUMN)++;
  if (!(R(LEVEL_COLUMN) & 0xf)) {
    T(10);
    R(LEVEL_COLUMN) = 0;
    R(LEVEL_PAGE)++;
  } else {
    T(1);
  }
  T(22);
  R(COLUMN_AT) = (R(COLUMN_AT) + 1) & 0x1f;
}

/* Two columns take eight steps, one a frame while the game runs. */
static void level_task(GAME, u8 task) {
  T(6);
  switch (jump_index(g, 0x92c8, task)) {
  case 0: case 4: return next_column(g);
  case 1: case 2: case 5: case 6: return upload_column(g);
  case 3: case 7: return build_column(g);
  default: LEAVE();
  }
}

static void build_level(GAME) {
  T(6);
  u8 task = R(LEVEL_TASK);
  if (!task) R(LEVEL_TASK) = task = 8, T(6);
  else T(1);
  T(18);
  CALL(0x92bc, level_task(g, task - 1));
  if (--R(LEVEL_TASK)) return T(7);
  T(12);
  CALL(0x92c4, upload_attributes(g));
}
