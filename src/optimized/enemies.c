/* The enemies: the level's list of them, how each kind starts, and moves. */

static void start_kind(GAME, u8 x);

static void erase_enemy(GAME, u8 x) {
  T(45);
  Z(ENEMY_ACTIVE + x) = 0;
  Z(ENEMY_KIND + x) = 0;
  Z(ENEMY_STATE + x) = 0;
  R(FLOATEY_KIND + x) = 0;
  R(ENEMY_SLOW_TIMER + x) = 0;
  R(SHELL_CHAIN + x) = 0;
  R(ENEMY_LOOK + x) = 0;
  R(ENEMY_TIMER + x) = 0;
}
static void erase_enemies(GAME) {
  T(2);
  for (int x = 4; x >= 0; x--) {
    T(11);
    CALL(0xd073, erase_enemy(g, (u8)x));
  }
  T(-1);
  T(13);
  R(FRENZY) = 0;
}

static void stop_enemy_y(GAME, u8 x) {
  T(17);
  Z(OBJ_Y_SPEED + ENEMY + x) = 0;
  R(OBJ_Y_FORCE + ENEMY + x) = 0;
}
static void start_facing_left(GAME, u8 x, u8 box) {
  T(11);
  R(OBJ_BOX_KIND + ENEMY + x) = box;
  Z(OBJ_DIRECTION + ENEMY + x) = 2;
  stop_enemy_y(g, x);
}
static void start_tall(GAME, u8 x) {
  T(2);
  start_facing_left(g, x, 3);
}
static void start_small(GAME, u8 x) {
  T(5);
  start_facing_left(g, x, 9);
}
static void start_walking(GAME, u8 x, u8 speed) {
  T(7);
  Z(OBJ_X_SPEED + ENEMY + x) = speed;
  start_tall(g, x);
}
static void start_normal(GAME, u8 x) {
  T(8);
  u8 y = 1;
  if (!R(HARD_MODE)) y = 0, T(2);
  else T(1);
  T(4);
  start_walking(g, x, table(g, 0xc30c, y));
}
static void start_podoboo(GAME, u8 x) {
  T(26);
  Z(OBJ_Y_PAGE + ENEMY + x) = 2;
  Z(OBJ_Y + ENEMY + x) = 2;
  R(ENEMY_SLOW_TIMER + x) = 1;
  Z(ENEMY_STATE + x) = 0;
  start_small(g, x);
}
static void start_hammer_bro(GAME, u8 x) {
  T(29);
  R(HAMMER_TIMER + x) = 0;
  Z(OBJ_X_SPEED + ENEMY + x) = 0;
  R(ENEMY_SLOW_TIMER + x) = table(g, 0xc326, R(HARD));
  start_facing_left(g, x, 0x0b);
}
static void start_still(GAME, u8 x) {
  T(5);
  start_walking(g, x, 0);
}
static void start_paratroopa(GAME, u8 x) {
  T(13);
  u8 y = Z(OBJ_Y + ENEMY + x), reach = 0x30;
  R(ENEMY_VAR_3 + x) = y;
  if (y & 0x80) reach = 0xe0, T(2);
  else T(1);
  T(10);
  Z(ENEMY_VAR_1 + x) = reach + y;
  start_tall(g, x);
}
static void set_box(GAME, u8 x, u8 box) {
  T(11);
  R(OBJ_BOX_KIND + ENEMY + x) = box;
}
static void set_tall_box(GAME, u8 x) {
  T(2);
  set_box(g, x, 3);
}
static void start_lakitu(GAME, u8 x) {
  T(15);
  R(LAKITU_TIMER) = 0;
  CALL(0xc38f, start_still(g, x));
  set_tall_box(g, x);
}

/* ---- those that keep coming ---- */

static void finish_flame(GAME, u8 x) {
  T(34);
  R(OBJ_BOX_KIND + ENEMY + x) = 8;
  Z(OBJ_Y_PAGE + ENEMY + x) = 1;
  Z(ENEMY_ACTIVE + x) = 1;
  R(OBJ_X_FRACTION + ENEMY + x) = 0;
  Z(ENEMY_STATE + x) = 0;
}
static void start_at_right(GAME, u8 x, u8 y) {
  T(29);
  Z(OBJ_Y + ENEMY + x) = y;
  int left = R(RIGHT_X) + 0x20;
  Z(OBJ_X + ENEMY + x) = (u8)left;
  Z(OBJ_PAGE + ENEMY + x) = R(RIGHT_PAGE) + (left >> 8);
  finish_flame(g, x);
}

/* How far the enemy is right of the player. (0) gets the low byte. */
static int distance_from_player(GAME, u8 x) {
  T(25);
  int distance = (Z(OBJ_PAGE + ENEMY + x) << 8 | Z(OBJ_X + ENEMY + x)) - (Z(OBJ_PAGE) << 8 | Z(OBJ_X));
  Z(0) = (u8)distance;
  return distance;
}

/* The speed with which Lakitu follows the player, and his spinies fly. */
static u8 follow_speed(GAME, u8 x) {
  T(10);
  u8 y = 0;
  int distance;
  CALL(0xcf6e, distance = distance_from_player(g, x));
  if (distance >> 8 & 0x80) y = 1, Z(0) = -Z(0), T(14);
  else T(1);
  T(7);
  if (Z(0) < 0x3c) {
    T(1);
  } else {
    T(13);
    Z(0) = 0x3c;
    if (UNLIKELY(Z(ENEMY_KIND + x) != LAKITU)) {
      T(1);
    } else {
      T(8);
      if (y == Z(ENEMY_VAR_2 + x)) {
        T(1);
      } else {
        T(6);
        if (Z(ENEMY_VAR_2 + x)) {
          T(12);
          if (--Z(ENEMY_VAR_1 + x)) return T(7), Z(ENEMY_VAR_1 + x);
        } else {
          T(1);
        }
        T(6);
        Z(ENEMY_VAR_2 + x) = y;
      }
    }
  }
  T(19);
  Z(0) = (Z(0) & 0x3c) >> 2;
  u8 which = 0;
  if (!Z(OBJ_X_SPEED)) {
    T(1);
  } else {
    T(6);
    if (!R(SCROLL_BY)) {
      T(1);
    } else {
      T(9);
      which = 1;
      if (Z(OBJ_X_SPEED) < 0x19) {
        T(1);
      } else {
        T(8);
        if (R(SCROLL_BY) < 2) T(1);
        else which = 2, T(2);
      }
      T(8);
      bool turn = true;
      if (LIKELY(Z(ENEMY_KIND + x) != SPINY)) {
        T(1);
      } else {
        T(5);
        turn = !Z(OBJ_X_SPEED);
        if (!turn) T(1);
      }
      if (LIKELY(turn)) {
        T(6);
        if (Z(OBJ_Y_SPEED + ENEMY + x)) T(1);
        else which = 0, T(2);
      }
    }
  }
  T(7);
  u8 by = Z(0), speed = table(g, 1, which);
  T((by + 1) * (8 + 1) - 1);
  T(6);
  return speed - by - 1;
}

static void start_spiny(GAME, u8 x, u8 y) {
  T(7);
  if (Z(OBJ_Y) < 0x2c) return T(7);
  T(6);
  if (table(g, ENEMY_STATE, y)) return T(7);
  T(44);
  Z(OBJ_PAGE + ENEMY + x) = table(g, OBJ_PAGE + ENEMY, y);
  Z(OBJ_X + ENEMY + x) = table(g, OBJ_X + ENEMY, y);
  Z(OBJ_Y_PAGE + ENEMY + x) = 1;
  Z(OBJ_Y + ENEMY + x) = table(g, OBJ_Y + ENEMY, y) - 8;
  u8 at = table(g, RANDOM, x) & 3;
  for (int i = 2; i >= 0; i--, at += 4) {
    T(21);
    Z(1 + i) = table(g, 0xc398, at);
  }
  T(-1);
  T(16);
  RELOAD(x);
  u8 speed;
  CALL(0xc41d, speed = follow_speed(g, x));
  if (Z(OBJ_X_SPEED) >= 8) {
    T(1);
  } else {
    T(10);
    if (table(g, RANDOM + 1, x) & 3) T(8);
    else T(1);
    T(2);
  }
  (void)speed; /* the call below loses it, in the original too */
  T(16);
  CALL(0xc434, start_small(g, x));
  Z(OBJ_X_SPEED + ENEMY + x) = 0;
  T(30);
  Z(OBJ_DIRECTION + ENEMY + x) = 1;
  Z(OBJ_Y_SPEED + ENEMY + x) = 0xfd;
  Z(ENEMY_ACTIVE + x) = 1;
  Z(ENEMY_STATE + x) = 5;
}
static void lakitu_and_spinies(GAME, u8 x) {
  T(6);
  if (R(FRENZY_TIMER)) return T(7);
  T(4);
  if (x >= 5) return T(7);
  T(8);
  R(FRENZY_TIMER) = 0x80;
  for (int y = 4; y >= 0; y--) {
    T(8);
    if (table(g, ENEMY_KIND, (u8)y) == LAKITU) return T(1), start_spiny(g, x, (u8)y);
    T(5);
  }
  T(-1);
  T(14);
  if (++R(LAKITU_TIMER) < 7) return T(7);
  T(2);
  int slot = 4;
  for (;; slot--) {
    T(6);
    if (!Z(ENEMY_ACTIVE + slot)) {
      T(1);
      break;
    }
    T(4);
    if (!slot) return T(12);
    T(1);
  }
  T(35);
  Z(ENEMY_STATE + slot) = 0;
  Z(ENEMY_KIND + slot) = LAKITU;
  CALL(0xc3db, start_lakitu(g, (u8)slot));
  CALL(0xc3e0, start_at_right(g, (u8)slot, 0x20));
}

static void flying_cheep(GAME, u8 x) {
  T(6);
  if (R(FRENZY_TIMER)) return T(7);
  T(30);
  CALL(0xc4ad, start_small(g, x));
  R(FRENZY_TIMER) = table(g, 0xc4a4, table(g, RANDOM + 1, x) & 3);
  Z(0) = 3;
  if (R(HARD)) Z(0) = 4, T(2);
  else T(1);
  T(8);
  if (x >= Z(0)) return T(7);
  T(25);
  u8 random = table(g, RANDOM, x) & 3, seed = 0, speed = Z(OBJ_X_SPEED);
  Z(0) = random;
  Z(1) = random;
  Z(OBJ_Y_SPEED + ENEMY + x) = 0xfb;
  if (!speed) {
    T(1);
  } else {
    T(6);
    seed = 4;
    if (speed < 0x19) T(1);
    else seed = 8, T(2);
  }
  T(19);
  push(g, seed);
  Z(0) += seed;
  if (table(g, RANDOM + 1, x) & 3) T(9), Z(0) = table(g, RANDOM + 2, x) & 0xf;
  else T(1);
  T(30);
  (void)pop(g);
  u8 y = seed + Z(1);
  Z(OBJ_X_SPEED + ENEMY + x) = table(g, 0xc498, y);
  Z(OBJ_DIRECTION + ENEMY + x) = 1;
  if (speed) {
    T(1);
  } else {
    T(9);
    y = Z(0);
    if (y & 2) {
      T(20);
      Z(OBJ_X_SPEED + ENEMY + x) = -Z(OBJ_X_SPEED + ENEMY + x);
      Z(OBJ_DIRECTION + ENEMY + x)++;
    } else {
      T(1);
    }
  }
  T(6);
  int left;
  if (y & 2) {
    T(21);
    left = Z(OBJ_X) + table(g, 0xc488, y);
  } else {
    T(19);
    left = Z(OBJ_X) - table(g, 0xc488, y);
  }
  Z(OBJ_X + ENEMY + x) = (u8)left;
  T(26);
  Z(OBJ_PAGE + ENEMY + x) = Z(OBJ_PAGE) + (left >> 8);
  Z(ENEMY_ACTIVE + x) = 1;
  Z(OBJ_Y_PAGE + ENEMY + x) = 1;
  Z(OBJ_Y + ENEMY + x) = 0xf8;
}

static u8 next_flame_time(GAME) {
  T(30);
  u8 y = R(BOWSER_FLAME_CONTROL);
  R(BOWSER_FLAME_CONTROL) = (y + 1) & 7;
  return table(g, 0xd1d1, y);
}
static void bowser_flame(GAME, u8 x) {
  T(6);
  if (R(FRENZY_TIMER)) return T(7);
  T(25);
  R(OBJ_Y_FORCE + ENEMY + x) = 0;
  Z(NOISE_SOUND) |= N_FLAME;
  u8 y = R(BOWSER_FRONT);
  if (table(g, ENEMY_KIND, y) != BOWSER) {
    T(16);
    u8 time;
    CALL(0xc5bb, time = next_flame_time(g));
    time += 0x20;
    if (R(HARD)) time -= 0x10, T(4);
    else T(1);
    T(21);
    R(FRENZY_TIMER) = time;
    u8 row = table(g, RANDOM, x) & 3;
    R(ENEMY_VAR_4 + x) = row;
    return start_at_right(g, x, table(g, 0xc59d, row));
  }
  T(58);
  int left = table(g, OBJ_X + ENEMY, y) - 0x0e;
  Z(OBJ_X + ENEMY + x) = (u8)left;
  Z(OBJ_PAGE + ENEMY + x) = table(g, OBJ_PAGE + ENEMY, y);
  Z(OBJ_Y + ENEMY + x) = table(g, OBJ_Y + ENEMY, y) + 8;
  u8 row = table(g, RANDOM, x) & 3, down = 0;
  R(ENEMY_VAR_4 + x) = row;
  if (table(g, 0xc59d, row) >= Z(OBJ_Y + ENEMY + x)) down = 1, T(2);
  else T(1);
  T(15);
  R(OBJ_Y_FORCE + ENEMY + x) = table(g, 0xc5a1, down);
  R(FRENZY) = 0;
  finish_flame(g, x);
}
static void firework(GAME, u8 x) {
  T(6);
  if (R(FRENZY_TIMER)) return T(7);
  T(14);
  R(FRENZY_TIMER) = 0x20;
  R(FIREWORKS)--;
  u8 y = 6;
  for (int tries = 0;; tries++) {
    if (tries > 0x100) return LEAVE();
    T(10);
    if (table(g, ENEMY_KIND, --y) == STAR_FLAG) break;
    T(1);
  }
  T(91);
  int left = table(g, OBJ_X + ENEMY, y) - 0x30;
  push(g, (u8)left);
  Z(0) = table(g, OBJ_PAGE + ENEMY, y) - (left < 0);
  y = R(FIREWORKS) + table(g, ENEMY_STATE, y);
  left = pop(g);
  left += table(g, 0xc631, y);
  Z(OBJ_X + ENEMY + x) = (u8)left;
  Z(OBJ_PAGE + ENEMY + x) = Z(0) + (left >> 8);
  Z(OBJ_Y + ENEMY + x) = table(g, 0xc637, y);
  Z(OBJ_Y_PAGE + ENEMY + x) = 1;
  Z(ENEMY_ACTIVE + x) = 1;
  Z(ENEMY_VAR_1 + x) = 0;
  Z(ENEMY_VAR_2 + x) = 8;
}
/* Bullets from the right, or fish in the water. */
static void bullets_and_cheeps(GAME, u8 x) {
  T(6);
  if (R(FRENZY_TIMER)) return T(8);
  T(6);
  u8 kind;
  if (R(AREA_KIND)) {
    T(3);
    for (u8 y = 0;; y++) {
      T(6);
      if (y >= 5) {
        T(1);
        break;
      }
      T(6);
      if (!table(g, ENEMY_ACTIVE, y)) {
        T(2);
        continue;
      }
      T(8);
      if (table(g, ENEMY_KIND, y) == BULLET_BILL) return T(6);
      T(2);
    }
    T(14);
    Z(SQUARE2_SOUND) |= S2_BLAST;
    kind = BULLET_BILL;
  } else {
    T(4);
    if (x >= 3) return T(8);
    T(10);
    u8 y = 0;
    if (table(g, RANDOM, x) >= 0xaa) y = 1, T(2);
    else T(1);
    T(8);
    if (R(WORLD) != 1) y++, T(2);
    else T(1);
    T(10);
    kind = table(g, 0xc69a, y & 1);
  }
  T(12);
  Z(ENEMY_KIND + x) = kind;
  if (R(FLYING_FILTER) == 0xff) R(FLYING_FILTER) = 0, T(6);
  else T(1);
  T(6);
  u8 y = table(g, RANDOM, x) & 7, bit;
  if (R(FLYING_FILTER) == 0xff) return LEAVE();
  for (;;) {
    T(12);
    bit = table(g, BITS, y);
    if (!(bit & R(FLYING_FILTER))) break;
    T(9);
    y = (y + 1) & 7;
  }
  T(33);
  R(FLYING_FILTER) |= bit;
  CALL(0xc6ef, start_at_right(g, x, table(g, 0xc692, y)));
  R(ENEMY_VAR_4 + x) = 0;
  R(FRENZY_TIMER) = 0x20;
  start_kind(g, x);
}
static void start_frenzy(GAME, u8 x) {
  T(18);
  u8 kind = Z(ENEMY_KIND + x);
  R(FRENZY) = kind;
  switch (jump_index(g, 0xc7a8, (u8)(kind - SPINY))) {
  case 0: return lakitu_and_spinies(g, x);
  case 1: return T(6);
  case 2: return flying_cheep(g, x);
  case 3: return bowser_flame(g, x);
  case 4: return firework(g, x);
  case 5: return bullets_and_cheeps(g, x);
  default: LEAVE();
  }
}
static void stop_frenzy(GAME, u8 x) {
  T(2);
  for (int y = 5; y >= 0; y--) {
    T(8);
    if (table(g, ENEMY_KIND, (u8)y) == LAKITU) R(ENEMY_STATE + y) = 1, T(7);
    else T(1);
    T(5);
  }
  T(-1);
  T(16);
  R(FRENZY) = 0;
  Z(ENEMY_ACTIVE + x) = 0;
}

/* ---- the rest ---- */

/* The second half of a big one takes another place. */
static void duplicate_enemy(GAME, u8 x) {
  T(2);
  u8 y = 0xff;
  for (int tries = 0;; tries++) {
    if (tries > 0x100) return LEAVE();
    T(8);
    if (!table(g, ENEMY_ACTIVE, ++y)) break;
    T(1);
  }
  T(57);
  R(DUPLICATE_OF) = y;
  R(ENEMY_ACTIVE + y) = x | 0x80;
  R(OBJ_PAGE + ENEMY + y) = Z(OBJ_PAGE + ENEMY + x);
  R(OBJ_X + ENEMY + y) = Z(OBJ_X + ENEMY + x);
  Z(ENEMY_ACTIVE + x) = 1;
  R(OBJ_Y_PAGE + ENEMY + y) = 1;
  R(OBJ_Y + ENEMY + y) = Z(OBJ_Y + ENEMY + x);
}
static void start_firebar(GAME, u8 x) {
  T(70);
  Z(ENEMY_VAR_1 + x) = 0;
  u8 y = Z(ENEMY_KIND + x) - 0x1b;
  R(FIREBAR_SPEED + x) = table(g, 0xc44f, y);
  Z(FIREBAR_DIRECTION + x) = table(g, 0xc454, y);
  Z(OBJ_Y + ENEMY + x) += 4;
  int left = Z(OBJ_X + ENEMY + x) + 4;
  Z(OBJ_X + ENEMY + x) = (u8)left;
  Z(OBJ_PAGE + ENEMY + x) += left >> 8;
  set_tall_box(g, x);
}
static void start_bowser(GAME, u8 x) {
  T(67);
  CALL(0xc549, duplicate_enemy(g, x));
  R(BOWSER_FRONT) = x;
  R(BOWSER_BODY) = 0;
  R(BRIDGE_STEP) = 0;
  R(BOWSER_START_X) = Z(OBJ_X + ENEMY + x);
  R(FLAME_TIMER) = 0xdf;
  Z(OBJ_DIRECTION + ENEMY + x) = 0xdf;
  R(BOWSER_FEET) = 0x20;
  R(ENEMY_TIMER + x) = 0x20;
  R(BOWSER_HIT_POINTS) = 5;
  R(BOWSER_SPEED) = 2;
}
static void init_piranha(GAME, u8 x) {
  T(39);
  Z(ENEMY_VAR_1 + x) = 1;
  Z(ENEMY_STATE + x) = 0;
  Z(ENEMY_VAR_2 + x) = 0;
  R(ENEMY_VAR_5 + x) = Z(OBJ_Y + ENEMY + x);
  R(ENEMY_VAR_4 + x) = Z(OBJ_Y + ENEMY + x) - 0x18;
  set_box(g, x, 9);
}

static void shift_platform(GAME, u8 x, u8 y) {
  T(32);
  int left = Z(OBJ_X + ENEMY + x) + table(g, 0xc86b, y);
  Z(OBJ_X + ENEMY + x) = (u8)left;
  Z(OBJ_PAGE + ENEMY + x) += table(g, 0xc86e, y) + (left >> 8);
}
static void set_platform_box(GAME, u8 x) {
  T(10);
  u8 box = 5;
  if (R(AREA_KIND) == 3) {
    T(1);
  } else {
    T(6);
    if (R(HARD)) T(1);
    else box = 6, T(2);
  }
  T(11);
  R(OBJ_BOX_KIND + ENEMY + x) = box;
}
static void start_platform(GAME, u8 x) {
  T(6);
  CALL(0xc828, stop_enemy_y(g, x));
  set_platform_box(g, x);
}
static void start_drop_platform(GAME, u8 x) {
  T(10);
  R(PLATFORM_TOUCHED + x) = 0xff;
  start_platform(g, x);
}
static void start_balance(GAME, u8 x) {
  T(18);
  Z(OBJ_Y + ENEMY + x) -= 2;
  if (!R(HARD)) {
    T(8);
    CALL(0xc7ea, shift_platform(g, x, 2));
  } else {
    T(1);
  }
  T(12);
  u8 partner = 0xff;
  Z(ENEMY_STATE + x) = R(BALANCE_PARTNER);
  if (R(BALANCE_PARTNER) & 0x80) partner = x, T(4);
  else T(1);
  T(18);
  R(BALANCE_PARTNER) = partner;
  Z(OBJ_DIRECTION + ENEMY + x) = 0;
  CALL(0xc800, shift_platform(g, x, 0));
  start_drop_platform(g, x);
}
static void start_side_platform(GAME, u8 x) {
  T(9);
  Z(ENEMY_VAR_1 + x) = 0;
  start_platform(g, x);
}
static void start_up_platform(GAME, u8 x) {
  T(8);
  u8 y = Z(OBJ_Y + ENEMY + x), reach = 0x40, top = y;
  if (y & 0x80) top = -y, reach = 0xc0, T(8);
  else T(1);
  T(17);
  R(ENEMY_VAR_3 + x) = top;
  Z(ENEMY_VAR_1 + x) = reach + y;
  start_platform(g, x);
}
static void start_lift(GAME, u8 x, bool up) {
  if (up) T(16);
  else T(13);
  R(OBJ_Y_FORCE + ENEMY + x) = up ? 0x10 : 0xf0;
  Z(OBJ_Y_SPEED + ENEMY + x) = up ? 0xff : 0;
  T(21);
  CALL(0xc862, shift_platform(g, x, 1));
  R(OBJ_BOX_KIND + ENEMY + x) = 4;
}
static void start_large_lift(GAME, u8 x, bool up) {
  if (up) T(9);
  else T(6);
  if (up) CALL(0xc83f, start_lift(g, x, true));
  else CALL(0xc845, start_lift(g, x, false));
  T(3);
  set_platform_box(g, x);
}

static void start_kind(GAME, u8 x) {
  T(8);
  u8 kind = Z(ENEMY_KIND + x);
  if (kind < 0x15) Z(OBJ_Y + ENEMY + x) += 8, R(ENEMY_OUTSIDE + x) = 1, T(21);
  else T(1);
  T(6);
  switch (jump_index(g, 0xc27f, kind)) {
  case 0: case 1: case 2: return start_normal(g, x);
  case 3:
    T(18);
    CALL(0xc31e, start_normal(g, x));
    Z(ENEMY_STATE + x) = 1;
    return;
  case 4: case 9: case 19: case 25: case 26: case 32: case 33: case 34: case 35: case 48: case 49: case 50: case 51: case 52:
  case 54: return T(6);
  case 5: return start_hammer_bro(g, x);
  case 6:
    T(9);
    CALL(0xc2f1, start_normal(g, x));
    return start_small(g, x);
  case 7:
    T(6);
    Z(ENEMY_VAR_1 + x) = 0;
    return start_small(g, x);
  case 8:
    T(19);
    Z(OBJ_DIRECTION + ENEMY + x) = 2;
    R(OBJ_BOX_KIND + ENEMY + x) = 9;
    return;
  case 10: case 11:
    T(31);
    CALL(0xc375, start_small(g, x));
    Z(ENEMY_VAR_1 + x) = table(g, RANDOM, x) & 0x10;
    R(ENEMY_VAR_5 + x) = Z(OBJ_Y + ENEMY + x);
    return;
  case 12: return start_podoboo(g, x);
  case 13: return init_piranha(g, x);
  case 14:
    T(12);
    Z(OBJ_DIRECTION + ENEMY + x) = 2;
    Z(OBJ_X_SPEED + ENEMY + x) = 0xf8;
    return set_tall_box(g, x);
  case 15: return start_paratroopa(g, x);
  case 16: return start_still(g, x);
  case 17:
    T(6);
    if (R(FRENZY)) return T(4), erase_enemy(g, x);
    return start_lakitu(g, x);
  case 18: case 20: case 21: case 22: case 23: return start_frenzy(g, x);
  case 24: return stop_frenzy(g, x);
  case 31:
    T(6);
    CALL(0xc459, duplicate_enemy(g, x));
    return start_firebar(g, x);
  case 27: case 28: case 29: case 30: return start_firebar(g, x);
  case 36: return start_balance(g, x);
  case 37: return start_up_platform(g, x);
  case 38: return start_large_lift(g, x, true);
  case 39: return start_large_lift(g, x, false);
  case 40: case 42: return start_side_platform(g, x);
  case 41: return start_drop_platform(g, x);
  case 43: return start_lift(g, x, true);
  case 44: return start_lift(g, x, false);
  case 45: return start_bowser(g, x);
  case 46: return start_power_up(g);
  case 47: return grow_vine(g, x, (u8)(2 * kind + 2));
  case 53:
    T(12);
    Z(OBJ_Y + ENEMY + x) = 0xb8;
    return;
  default: LEAVE();
  }
}
static void start_enemy(GAME, u8 x) {
  T(18);
  Z(ENEMY_STATE + x) = 0;
  CALL(0xc22a, start_kind(g, x));
}

/* ---- the level's list ---- */

/* The castle mazes: back four pages. */
static void loop_back(GAME, u8 y) {
  T(90);
  Z(OBJ_PAGE) -= 4;
  R(LEVEL_PAGE) -= 4;
  R(LEFT_PAGE) -= 4;
  R(RIGHT_PAGE) -= 4;
  R(LEVEL_DATA_PAGE) -= 4;
  R(ENEMY_DATA_PAGE_SET) = 0;
  R(LEVEL_DATA_PAGE_SET) = 0;
  R(ENEMY_DATA_AT) = 0;
  R(ENEMY_DATA_PAGE) = 0;
  R(LEVEL_DATA_AT) = table(g, 0x9bf8, y);
}
static void check_loop(GAME) {
  T(6);
  if (!R(LOOP_COMMAND)) return T(2);
  T(6);
  if (R(LEVEL_COLUMN)) return T(2);
  T(2);
  int y = 11;
  for (;;) {
    T(4);
    if (--y < 0) return T(2);
    T(10);
    if (table(g, 0xc06b, (u8)y) != R(WORLD)) {
      T(1);
      continue;
    }
    T(10);
    if (table(g, 0xc076, (u8)y) == R(LEVEL_PAGE)) break;
    T(1);
  }
  T(9);
  bool right = Z(OBJ_Y) == table(g, 0xc081, (u8)y);
  if (!right) {
    T(2);
  } else {
    T(7);
    right = !Z(PLAYER_STATE);
    if (!right) T(2);
  }
  bool back = false, reset = true;
  if (right) {
    T(8);
    if (R(WORLD) != 6) {
      T(2);
      goto reset;
    }
    T(6);
    R(LOOP_CORRECT)++;
  } else {
    T(8);
    if (R(WORLD) == 6) T(1);
    else back = true;
  }
  if (!back) {
    T(14);
    if (++R(LOOP_PASSES) != 3) {
      T(1);
      reset = false;
    } else {
      T(8);
      back = R(LOOP_CORRECT) != 3;
      if (back) T(3);
      else T(1);
    }
  }
  if (back) {
    T(12);
    CALL(0xc11c, loop_back(g, (u8)y));
    CALL(0xc11f, erase_enemies(g));
  }
reset:
  if (reset) R(LOOP_PASSES) = 0, R(LOOP_CORRECT) = 0, T(10);
  T(6);
  R(LOOP_COMMAND) = 0;
}

static void skip_enemy(GAME, bool three) {
  if (three) R(ENEMY_DATA_AT)++, T(6);
  T(27);
  R(ENEMY_DATA_AT) += 2;
  R(ENEMY_DATA_PAGE_SET) = 0;
}
static void start_group(GAME, u8 kind) {
  T(16);
  kind -= 0x37;
  push(g, kind);
  u8 member = 0;
  if (kind < 4) {
    T(11);
    push(g, kind);
    member = GOOMBA;
    if (R(HARD_MODE)) member = BUZZY_BEETLE, T(2);
    else T(1);
    T(4);
    (void)pop(g);
  } else {
    T(1);
  }
  T(9);
  Z(1) = member;
  u8 y = 0xb0;
  if (kind & 2) y = 0x70, T(2);
  else T(1);
  T(27);
  Z(0) = y;
  Z(2) = R(RIGHT_PAGE);
  Z(3) = R(RIGHT_X);
  (void)pop(g);
  R(GROUP_SIZE) = 2;
  if (kind & 1) R(GROUP_SIZE) = 3, T(2);
  else T(1);
  T(4);
  do {
    T(2);
    u8 x = 0;
    for (;; x++) {
      T(6);
      if (x >= 5) {
        T(1);
        goto done;
      }
      T(6);
      if (!Z(ENEMY_ACTIVE + x)) break;
      T(1);
    }
    T(68);
    Z(ENEMY_KIND + x) = Z(1);
    Z(OBJ_PAGE + ENEMY + x) = Z(2);
    Z(OBJ_X + ENEMY + x) = Z(3);
    int next = Z(3) + 0x18;
    Z(3) = (u8)next;
    Z(2) += next >> 8;
    Z(OBJ_Y + ENEMY + x) = Z(0);
    Z(OBJ_Y_PAGE + ENEMY + x) = 1;
    Z(ENEMY_ACTIVE + x) = 1;
    CALL(0xc77c, start_kind(g, x));
  } while (--R(GROUP_SIZE));
  T(-1);
done:
  T(3);
  skip_enemy(g, false);
}

/* No enemy from the list now: perhaps one of those that keep coming. */
static void next_frenzy(GAME, u8 x) {
  T(6);
  u8 kind = R(FRENZY);
  if (kind) {
    T(1);
  } else {
    T(8);
    if (LIKELY(R(VINE_COUNT) != 1)) return T(7);
    T(2);
    kind = VINE;
  }
  T(4);
  Z(ENEMY_KIND + x) = kind;
  start_enemy(g, x);
}

/* The next enemy of the level, if its place comes into view. */
static void load_enemy(GAME, u8 x) {
again:
  check_loop(g);
  T(6);
  if (R(FRENZY_NEXT)) {
    T(23);
    Z(ENEMY_KIND + x) = R(FRENZY_NEXT);
    Z(ENEMY_ACTIVE + x) = 1;
    Z(ENEMY_STATE + x) = 0;
    R(FRENZY_NEXT) = 0;
    return start_enemy(g, x);
  }
  T(14);
  u8 y = R(ENEMY_DATA_AT), data = load(g, ENEMY_DATA, y);
  if (data == 0xff) {
    T(3);
    return next_frenzy(g, x);
  }
  T(7);
  if ((data & 0xf) == 0xe) {
    T(1);
  } else {
    T(4);
    if (x < 5) {
      T(1);
    } else { /* the last place is for power-ups */
      T(13);
      if (LIKELY((load(g, ENEMY_DATA, y + 1) & 0x3f) != 0x2e)) return T(6);
      T(1);
    }
  }
  T(37);
  int edge = R(RIGHT_X) + 0x30;
  Z(7) = edge & 0xf0;
  Z(6) = R(RIGHT_PAGE) + (edge >> 8);
  y = R(ENEMY_DATA_AT);
  if (!(load(g, ENEMY_DATA, y + 1) & 0x80)) {
    T(1);
  } else {
    T(6);
    if (!R(ENEMY_DATA_PAGE_SET)) R(ENEMY_DATA_PAGE_SET)++, R(ENEMY_DATA_PAGE)++, T(12);
    else T(1);
  }
  T(13);
  data = load(g, ENEMY_DATA, y);
  if (LIKELY((data & 0xf) != 0xf)) {
    T(1);
  } else {
    T(6);
    if (!R(ENEMY_DATA_PAGE_SET)) {
      T(34);
      R(ENEMY_DATA_PAGE) = load(g, ENEMY_DATA, y + 1) & 0x3f;
      R(ENEMY_DATA_AT) += 2;
      R(ENEMY_DATA_PAGE_SET)++;
      goto again;
    }
    T(1);
  }
  T(33);
  Z(OBJ_PAGE + ENEMY + x) = R(ENEMY_DATA_PAGE);
  Z(OBJ_X + ENEMY + x) = load(g, ENEMY_DATA, y) & 0xf0;
  int left = Z(OBJ_PAGE + ENEMY + x) << 8 | Z(OBJ_X + ENEMY + x);
  bool entrance = false; /* data of the area a pipe leads to */
  if (UNLIKELY(left < (R(RIGHT_PAGE) << 8 | R(RIGHT_X)))) {
    T(11);
    entrance = (load(g, ENEMY_DATA, y) & 0xf) == 0xe;
    if (!entrance) {
      T(18);
      bool three = (load(g, ENEMY_DATA, R(ENEMY_DATA_AT)) & 0xf) == 0xe;
      if (!three) T(1);
      return skip_enemy(g, three);
    }
    T(2);
  } else {
    T(17);
    if (LIKELY((Z(6) << 8 | Z(7)) < left)) return T(2), next_frenzy(g, x);
    T(27);
    Z(OBJ_Y_PAGE + ENEMY + x) = 1;
    Z(OBJ_Y + ENEMY + x) = (u8)(load(g, ENEMY_DATA, y) << 4);
    entrance = Z(OBJ_Y + ENEMY + x) == 0xe0;
    if (entrance) T(2);
  }
  if (entrance) {
    T(25);
    if (load(g, ENEMY_DATA, y + 2) >> 5 == R(WORLD)) {
      T(24);
      R(AREA_POINTER) = load(g, ENEMY_DATA, y + 1);
      R(ENTRANCE_PAGE) = load(g, ENEMY_DATA, y + 2) & 0x1f;
    } else {
      T(1);
    }
    T(3);
    return skip_enemy(g, true);
  }
  T(11);
  y++;
  if (UNLIKELY(load(g, ENEMY_DATA, y) & 0x40)) {
    T(6);
    if (!R(HARD)) return T(2), skip_enemy(g, false);
  } else {
    T(1);
  }
  T(11);
  u8 kind = load(g, ENEMY_DATA, y) & 0x3f;
  if (kind < 0x37) {
    T(1);
  } else {
    T(4);
    if (kind < 0x3f) return T(2), start_group(g, kind);
  }
  T(4);
  if (kind != GOOMBA) {
    T(1);
  } else {
    T(6);
    if (R(HARD_MODE)) kind = BUZZY_BEETLE, T(2);
    else T(1);
  }
  T(22);
  Z(ENEMY_KIND + x) = kind;
  Z(ENEMY_ACTIVE + x) = 1;
  CALL(0xc20e, start_enemy(g, x));
  if (!Z(ENEMY_ACTIVE + x)) return T(6);
  T(1);
  skip_enemy(g, false);
}

/* ---- moving ---- */

static void wake_up(GAME, u8 x) {
  T(6);
  u8 time = table(g, ENEMY_SLOW_TIMER, x);
  if (LIKELY(time)) {
    T(5);
    if (time != 0x0e) return T(7);
    T(8);
    if (Z(ENEMY_KIND + x) != GOOMBA) return T(7);
    T(12);
    CALL(0xcaf5, erase_enemy(g, x));
    return;
  }
  T(25);
  Z(ENEMY_STATE + x) = 0;
  u8 y = Z(FRAME) & 1;
  Z(OBJ_DIRECTION + ENEMY + x) = y + 1;
  if (R(HARD_MODE)) y += 2, T(4);
  else T(1);
  T(14);
  Z(OBJ_X_SPEED + ENEMY + x) = table(g, 0xc9d4, y);
}
static void defeated_moves(GAME, u8 x) {
  T(9);
  CALL(0xcae5, enemy_falls_defeated(g, x));
  move_enemy_x(g, x);
}
static void enemy_walks(GAME, u8 x) {
  T(10);
  u8 state = Z(ENEMY_STATE + x), y = 0;
  bool falls = state & 0x40;
  if (UNLIKELY(falls)) {
    T(1);
  } else {
    T(8);
    if (UNLIKELY(state & 0x80)) {
      T(1);
    } else {
      T(8);
      if (state & 0x20) return T(1), defeated_moves(g, x);
      T(8);
      state &= 7;
      if (!state) {
        T(1);
      } else {
        T(4);
        falls = true;
        if (state == 5) {
          T(1);
        } else {
          T(4);
          if (state >= 3) return T(1), wake_up(g, x);
        }
      }
    }
  }
  if (falls) {
    T(16);
    CALL(0xca98, enemy_falls_defeated(g, x));
    state = Z(ENEMY_STATE + x);
    if (UNLIKELY(state == 2)) {
      T(4);
      move_enemy_x(g, x);
      return;
    }
    T(4);
    if (LIKELY(!(state & 0x40))) {
      T(1);
    } else {
      T(8);
      if (Z(ENEMY_KIND + x) == POWER_UP) T(1);
      else y = 1, T(5);
    }
  }
  T(9);
  u8 speed = Z(OBJ_X_SPEED + ENEMY + x);
  push(g, speed);
  if (speed & 0x80) y += 2, T(4);
  else T(1);
  T(30);
  Z(OBJ_X_SPEED + ENEMY + x) = speed + table(g, 0xc9d0, y);
  CALL(0xcac1, move_enemy_x(g, x));
  Z(OBJ_X_SPEED + ENEMY + x) = pop(g);
}
static void enemy_hops(GAME, u8 x) {
  T(9);
  CALL(0xcaf9, enemy_jumps(g, x));
  move_enemy_x(g, x);
}

static void podoboo_moves(GAME, u8 x) {
  T(6);
  if (table(g, ENEMY_SLOW_TIMER, x)) {
    T(1);
  } else {
    T(32);
    CALL(0xc9b5, start_podoboo(g, x));
    u8 random = table(g, RANDOM + 1, x) | 0x80;
    R(OBJ_Y_FORCE + ENEMY + x) = random;
    R(ENEMY_SLOW_TIMER + x) = (random & 0xf) | 6;
    Z(OBJ_Y_SPEED + ENEMY + x) = 0xf9;
  }
  T(3);
  enemy_jumps(g, x);
}

static void hammer_bro_paces(GAME, u8 x) {
  T(9);
  u8 speed = 0xfc;
  if (!(Z(FRAME) & 0x40)) speed = 4, T(2);
  else T(1);
  T(14);
  Z(OBJ_X_SPEED + ENEMY + x) = speed;
  u8 y = 1;
  int distance;
  CALL(0xca66, distance = distance_from_player(g, x));
  if (distance >> 8 & 0x80) {
    T(1);
  } else {
    T(8);
    y = 2;
    if (table(g, ENEMY_SLOW_TIMER, x)) T(1);
    else Z(OBJ_X_SPEED + ENEMY + x) = 0xf8, T(6);
  }
  T(4);
  Z(OBJ_DIRECTION + ENEMY + x) = y;
  enemy_walks(g, x);
}
static void hammer_bro_jumps(GAME, u8 x, u8 speed) {
  T(29);
  Z(OBJ_Y_SPEED + ENEMY + x) = speed;
  Z(ENEMY_STATE + x) |= 1;
  u8 y = Z(0) & table(g, RANDOM + 2, x);
  if (!R(HARD)) y = 0, T(2);
  else T(1);
  T(19);
  R(ENEMY_TIMER + x) = table(g, 0xca10, y);
  Z(HAMMER_BRO_JUMP_TIMER + x) = table(g, RANDOM + 1, x) | 0xc0;
  hammer_bro_paces(g, x);
}
static void hammer_bro_moves(GAME, u8 x) {
  T(8);
  if (Z(ENEMY_STATE + x) & 0x20) return T(3), defeated_moves(g, x);
  T(7);
  if (Z(HAMMER_BRO_JUMP_TIMER + x)) {
    T(14);
    Z(HAMMER_BRO_JUMP_TIMER + x)--;
    if (R(ENEMY_OFFSCREEN) & 0xc) return T(2), hammer_bro_paces(g, x);
    T(6);
    if (LIKELY(table(g, HAMMER_TIMER, x))) {
      T(2);
    } else {
      T(21);
      R(HAMMER_TIMER + x) = table(g, 0xc9ce, R(HARD));
      bool threw;
      CALL(0xc9fc, threw = take_hammer(g));
      if (threw) {
        T(13);
        Z(ENEMY_STATE + x) |= 8;
        return hammer_bro_paces(g, x);
      }
      T(1);
    }
    T(10);
    R(HAMMER_TIMER + x)--;
    return hammer_bro_paces(g, x);
  }
  T(12);
  if ((Z(ENEMY_STATE + x) & 7) == 1) return T(1), hammer_bro_paces(g, x);
  T(13);
  Z(0) = 0;
  u8 speed = 0xfa, y = Z(OBJ_Y + ENEMY + x);
  if (y & 0x80) {
    T(1);
  } else {
    T(11);
    speed = 0xfd;
    Z(0)++;
    if (y < 0x70) {
      T(1);
    } else {
      T(13);
      Z(0)--;
      if (table(g, RANDOM + 1, x) & 1) T(1);
      else speed = 0xfa, T(2);
    }
  }
  hammer_bro_jumps(g, x, speed);
}

static void red_paratroopa_moves(GAME, u8 x) {
  T(10);
  u8 moving = Z(OBJ_Y_SPEED + ENEMY + x) | table(g, OBJ_Y_FORCE + ENEMY, x);
  if (moving) {
    T(1);
  } else {
    T(15);
    R(ENEMY_VAR_4 + x) = 0;
    if (Z(OBJ_Y + ENEMY + x) < table(g, ENEMY_VAR_3, x)) {
      T(7);
      if (Z(FRAME) & 7) return T(7);
      T(12);
      Z(OBJ_Y + ENEMY + x)++;
      return;
    }
    T(1);
  }
  T(10);
  bool up = Z(OBJ_Y + ENEMY + x) >= Z(ENEMY_VAR_1 + x);
  if (up) T(3);
  else T(4);
  paratroopa_moves(g, x, up);
}

/* Faster and slower and back again, up to the speed in (1). */
static void swing_x(GAME, u8 x, u8 most) {
  T(10);
  Z(1) = most;
  if (Z(FRAME) & 3) return T(7);
  T(12);
  u8 speed = Z(ENEMY_VAR_1 + x);
  if (Z(ENEMY_VAR_2 + x) & 1) {
    T(5);
    if (speed) {
      T(12);
      Z(ENEMY_VAR_1 + x)--;
      return;
    }
    T(1);
  } else {
    T(5);
    if (speed != Z(1)) {
      T(12);
      Z(ENEMY_VAR_1 + x)++;
      return;
    }
    T(1);
  }
  T(12);
  Z(ENEMY_VAR_2 + x)++;
}
/* Moves with that speed; (0) gets by how much. */
static void move_swinging(GAME, u8 x) {
  T(17);
  push(g, Z(ENEMY_VAR_1 + x));
  u8 direction = 1;
  if (!(Z(ENEMY_VAR_2 + x) & 2)) Z(ENEMY_VAR_1 + x) = -Z(ENEMY_VAR_1 + x), direction = 2, T(16);
  else T(1);
  T(27);
  Z(OBJ_DIRECTION + ENEMY + x) = direction;
  u8 moved;
  CALL(0xcb7e, moved = move_enemy_x(g, x));
  Z(0) = moved;
  Z(ENEMY_VAR_1 + x) = pop(g);
}
static void green_paratroopa_moves(GAME, u8 x) {
  T(23);
  CALL(0xcb25, swing_x(g, x, 0x13));
  CALL(0xcb28, move_swinging(g, x));
  if (Z(FRAME) & 3) return T(7);
  T(7);
  Z(0) = 1;
  if (!(Z(FRAME) & 0x40)) Z(0) = 0xff, T(2);
  else T(1);
  T(22);
  Z(OBJ_Y + ENEMY + x) += Z(0);
}

static void blooper_swims(GAME, u8 x, u8 carry) {
  T(8);
  if (Z(ENEMY_VAR_2 + x) & 2) {
    T(8);
    if (table(g, ENEMY_SLOW_TIMER, x)) {
    } else {
      T(12);
      if ((u8)(Z(OBJ_Y + ENEMY + x) + 0x10 + carry) >= Z(OBJ_Y)) {
        T(12);
        Z(ENEMY_VAR_2 + x) = 0;
        return;
      }
      T(1);
    }
    T(7);
    if (Z(FRAME) & 1) return T(7);
    T(12);
    Z(OBJ_Y + ENEMY + x)++;
    return;
  }
  T(16);
  u8 wait = Z(FRAME) & 7;
  push(g, wait);
  (void)pop(g);
  if (Z(ENEMY_VAR_2 + x) & 1) {
    T(8);
    if (wait) return T(7);
    T(19);
    u8 speed = table(g, OBJ_Y_FORCE + ENEMY, x) - 1;
    R(OBJ_Y_FORCE + ENEMY + x) = speed;
    Z(ENEMY_VAR_1 + x) = speed;
    if (speed) return T(7);
    T(19);
    Z(ENEMY_VAR_2 + x)++;
    R(ENEMY_SLOW_TIMER + x) = 2;
    return;
  }
  T(6);
  if (wait) return T(8);
  T(21);
  u8 speed = table(g, OBJ_Y_FORCE + ENEMY, x) + 1;
  R(OBJ_Y_FORCE + ENEMY + x) = speed;
  Z(ENEMY_VAR_1 + x) = speed;
  if (speed != 2) return T(7);
  T(12);
  Z(ENEMY_VAR_2 + x)++;
}
static void blooper_moves(GAME, u8 x) {
  T(8);
  if (Z(ENEMY_STATE + x) & 0x20) return T(4), enemy_sinks(g, x);
  T(14);
  u8 y = R(HARD), carry = 0;
  u8 random = table(g, RANDOM + 1, x);
  if (random & table(g, 0xcb87, y)) {
    T(1);
  } else {
    T(6);
    if (x & 1) {
      T(6);
      y = Z(OBJ_DIRECTION);
      carry = 1;
    } else {
      T(11);
      y = 2;
      int distance;
      CALL(0xcba4, distance = distance_from_player(g, x));
      carry = distance >= 0;
      if (distance >> 8 & 0x80) y = 1, T(2);
      else T(1);
    }
    T(4);
    Z(OBJ_DIRECTION + ENEMY + x) = y;
  }
  T(20);
  CALL(0xcbac, blooper_swims(g, x, carry));
  u8 top = Z(OBJ_Y + ENEMY + x) - table(g, OBJ_Y_FORCE + ENEMY, x);
  if (LIKELY(top >= 0x20)) Z(OBJ_Y + ENEMY + x) = top, T(4);
  else T(1);
  T(8);
  int left = Z(OBJ_X + ENEMY + x);
  if (Z(OBJ_DIRECTION + ENEMY + x) == 1) left += Z(ENEMY_VAR_1 + x), T(30);
  else left -= Z(ENEMY_VAR_1 + x), T(31);
  Z(OBJ_X + ENEMY + x) = (u8)left;
  Z(OBJ_PAGE + ENEMY + x) += left >> 8;
}
static void bullet_moves(GAME, u8 x) {
  T(8);
  if (Z(ENEMY_STATE + x) & 0x20) return T(3), enemy_jumps(g, x);
  T(10);
  Z(OBJ_X_SPEED + ENEMY + x) = 0xe8;
  move_enemy_x(g, x);
}
static void cheep_moves(GAME, u8 x) {
  T(8);
  if (Z(ENEMY_STATE + x) & 0x20) return T(3), enemy_sinks(g, x);
  T(64);
  Z(3) = 0;
  Z(2) = table(g, 0xcc46, (u8)(Z(ENEMY_KIND + x) - GREY_CHEEP));
  int fraction = table(g, OBJ_X_FRACTION + ENEMY, x) - Z(2);
  R(OBJ_X_FRACTION + ENEMY + x) = (u8)fraction;
  int left = Z(OBJ_X + ENEMY + x) - (fraction < 0);
  Z(OBJ_X + ENEMY + x) = (u8)left;
  Z(OBJ_PAGE + ENEMY + x) -= left < 0;
  Z(2) = 0x20;
  if (x < 2) return T(7);
  T(8);
  int top = Z(OBJ_Y + ENEMY + x);
  if (Z(ENEMY_VAR_1 + x) >= 0x10) {
    T(34);
    fraction = table(g, ENEMY_VAR_4, x) + Z(2);
    top += Z(3) + (fraction >> 8);
  } else {
    T(32);
    fraction = table(g, ENEMY_VAR_4, x) - Z(2);
    top -= Z(3) + (fraction < 0);
  }
  R(ENEMY_VAR_4 + x) = (u8)fraction;
  Z(OBJ_Y + ENEMY + x) = (u8)top;
  T(18);
  Z(OBJ_Y_PAGE + ENEMY + x) += top >> 8;
  u8 turn = 0, off = Z(OBJ_Y + ENEMY + x) - table(g, ENEMY_VAR_5, x);
  if (off & 0x80) turn = 0x10, off = -off, T(8);
  else T(1);
  T(4);
  if (off < 0x0f) return T(7);
  T(12);
  Z(ENEMY_VAR_1 + x) = turn;
}
static void flying_cheep_moves(GAME, u8 x) {
  T(8);
  if (Z(ENEMY_STATE + x) & 0x20) {
    T(10);
    R(ENEMY_LOOK + x) = 0;
    return enemy_jumps(g, x);
  }
  T(43);
  CALL(0xceed, move_enemy_x(g, x));
  CALL(0xcef4, enemy_falls(g, x, 0x0d, 5));
  u8 y = table(g, OBJ_Y_FORCE + ENEMY, x) >> 4, off = Z(OBJ_Y + ENEMY + x) - table(g, 0xced5, y);
  if (off & 0x80) off = -off, T(6);
  else T(1);
  T(4);
  if (off < 8) {
    T(23);
    u8 force = table(g, OBJ_Y_FORCE + ENEMY, x) + 0x10;
    R(OBJ_Y_FORCE + ENEMY + x) = force;
    y = force >> 4;
  } else {
    T(1);
  }
  T(15);
  R(ENEMY_LOOK + x) = table(g, 0xceda, y);
}
static void lakitu_moves(GAME, u8 x) {
  T(8);
  if (UNLIKELY(Z(ENEMY_STATE + x) & 0x20)) return T(3), enemy_falls_defeated(g, x);
  T(7);
  u8 speed = 0x10;
  if (Z(ENEMY_STATE + x)) {
    T(15);
    Z(ENEMY_VAR_2 + x) = 0;
    R(FRENZY) = 0;
  } else {
    T(9);
    R(FRENZY) = SPINY;
    for (int y = 2; y >= 0; y--) {
      T(14);
      R(1 + y) = table(g, 0xcf25, (u8)y);
    }
    T(-1);
    T(6);
    CALL(0xcf50, speed = follow_speed(g, x));
  }
  T(14);
  Z(ENEMY_VAR_1 + x) = speed;
  u8 direction = 1;
  if (!(Z(ENEMY_VAR_2 + x) & 1)) Z(ENEMY_VAR_1 + x) = -speed, direction = 2, T(16);
  else T(1);
  T(7);
  Z(OBJ_DIRECTION + ENEMY + x) = direction;
  move_enemy_x(g, x);
}
static void piranha_moves(GAME, u8 x) {
  T(6);
  if (Z(ENEMY_STATE + x)) {
    T(2);
    goto done;
  }
  T(6);
  if (table(g, ENEMY_TIMER, x)) {
    T(2);
    goto done;
  }
  T(6);
  if (Z(ENEMY_VAR_2 + x)) {
    T(1);
  } else {
    T(6);
    if (UNLIKELY(Z(ENEMY_VAR_1 + x) & 0x80)) {
      T(1);
    } else {
      T(8);
      int distance;
      CALL(0xd3c1, distance = distance_from_player(g, x));
      if (distance >> 8 & 0x80) Z(0) = -Z(0), T(12);
      else T(1);
      T(7);
      if (LIKELY(Z(0) < 0x21)) {
        T(2);
        goto done;
      }
    }
    T(20);
    Z(ENEMY_VAR_1 + x) = -Z(ENEMY_VAR_1 + x);
    Z(ENEMY_VAR_2 + x)++;
  }
  T(10);
  u8 to = table(g, ENEMY_VAR_5, x);
  if (Z(ENEMY_VAR_1 + x) & 0x80) to = table(g, ENEMY_VAR_4, x), T(4);
  else T(1);
  T(10);
  Z(0) = to;
  if (!(Z(FRAME) & 1)) {
    T(2);
    goto done;
  }
  T(6);
  if (R(TIMERS_HELD)) {
    T(2);
    goto done;
  }
  T(19);
  Z(OBJ_Y + ENEMY + x) += Z(ENEMY_VAR_1 + x);
  if (Z(OBJ_Y + ENEMY + x) != Z(0)) {
    T(1);
    goto done;
  }
  T(13);
  Z(ENEMY_VAR_2 + x) = 0;
  R(ENEMY_TIMER + x) = 0x40;
done:
  T(13);
  R(ENEMY_LOOK + x) = 0x20;
}
static void move_enemy(GAME, u8 x) {
  T(10);
  switch (jump_index(g, 0xc907, Z(ENEMY_KIND + x))) {
  case 0: case 1: case 2: case 3: case 4: case 6: case 18: return enemy_walks(g, x);
  case 5: return hammer_bro_moves(g, x);
  case 7: return blooper_moves(g, x);
  case 8: return bullet_moves(g, x);
  case 9: case 19: return T(6);
  case 10: case 11: return cheep_moves(g, x);
  case 12: return podoboo_moves(g, x);
  case 13: return piranha_moves(g, x);
  case 14: return enemy_hops(g, x);
  case 15: return red_paratroopa_moves(g, x);
  case 16: return green_paratroopa_moves(g, x);
  case 17: return lakitu_moves(g, x);
  case 20: return flying_cheep_moves(g, x);
  default: LEAVE();
  }
}

/* ---- firebars ---- */

/* Where a ball of the bar is: (1) and (2) off the middle, (3) which way. */
static void find_firebar_ball(GAME, u8 angle) {
  T(9);
  push(g, angle);
  u8 part = angle & 0xf;
  if (part >= 9) part = (part ^ 0xf) + 1, T(6);
  else T(1);
  T(41);
  Z(1) = part;
  Z(1) = table(g, 0xccc7, (u8)(table(g, 0xcd2e, Z(0)) + part));
  part = (angle + 8) & 0xf;
  if (part >= 9) part = (part ^ 0xf) + 1, T(6);
  else T(1);
  T(49);
  Z(2) = part;
  Z(2) = table(g, 0xccc7, (u8)(table(g, 0xcd2e, Z(0)) + part));
  (void)pop(g);
  Z(3) = table(g, 0xcd2a, angle >> 3);
}
static u8 distance_to(u8 a, u8 b, bool *negative) {
  u8 distance = a - b;
  *negative = distance & 0x80;
  return *negative ? (u8)-distance : distance;
}
/* Draws the ball with the sprite at y, and burns the player. */
static void firebar_ball(GAME, u8 y) {
  T(21);
  CALL(0xce08, draw_firebar(g, y));
  push(g, y);
  if (R(STAR_TIMER) | R(TIMERS_HELD)) {
    T(1);
    goto done;
  }
  T(10);
  Z(5) = 0;
  if (UNLIKELY(Z(OBJ_Y_PAGE) != 1)) {
    T(1);
    goto done;
  }
  T(9);
  u8 top = Z(OBJ_Y);
  bool small = R(PLAYER_SMALL);
  if (small) {
    T(1);
  } else {
    T(6);
    small = R(CROUCHING);
    if (!small) T(1);
  }
  if (small) Z(5) += 2, top += 0x18, T(18);
  T(2);
  for (;;) {
    T(7);
    bool negative;
    u8 off = distance_to(top, Z(7), &negative);
    if (negative) T(6);
    else T(1);
    T(4);
    if (off >= 8) {
      T(1);
    } else {
      T(7);
      if (UNLIKELY(Z(6) >= 0xf0)) {
        T(1);
      } else {
        T(18);
        Z(4) = R(SPRITE_X + 4) + 4;
        off = distance_to(Z(4), Z(6), &negative);
        if (negative) T(6);
        else T(1);
        T(4);
        if (UNLIKELY(off < 8)) {
          T(1);
          break;
        }
      }
    }
    T(7);
    if (Z(5) == 2) {
      T(1);
      goto done;
    }
    T(20);
    top = Z(OBJ_Y) + table(g, 0xcd3a, Z(5));
    Z(5)++;
  }
  T(10);
  u8 direction = 1;
  if (Z(4) < Z(6)) direction = 2, T(2);
  else T(1);
  T(24);
  R(OBJ_DIRECTION + ENEMY) = direction;
  push(g, Z(0));
  CALL(0xce7f, injure_player(g));
  Z(0) = pop(g);
done:
  T(20);
  Z(6) = pop(g) + 4;
}
static void draw_firebar_ball(GAME) {
  T(19);
  Z(5) = Z(3);
  u8 y = Z(6), off = Z(1), carry = Z(5) & 1;
  Z(5) >>= 1;
  if (!carry) off = -off, T(4);
  else T(1);
  T(20);
  u8 x = off + R(ENEMY_SCREEN_X);
  R(SPRITE_X + y) = x;
  Z(6) = x;
  if (x < R(ENEMY_SCREEN_X)) off = R(ENEMY_SCREEN_X) - x, T(12);
  else off = x - R(ENEMY_SCREEN_X), T(7);
  T(4);
  u8 top = 0xf8;
  if (UNLIKELY(off >= 0x59)) {
    T(6);
  } else {
    T(9);
    if (UNLIKELY(R(ENEMY_SCREEN_Y) == 0xf8)) {
      T(2);
    } else {
      T(10);
      off = Z(2);
      carry = Z(5) & 1;
      Z(5) >>= 1;
      if (!carry) off = -off, T(4);
      else T(1);
      T(6);
      top = off + R(ENEMY_SCREEN_Y);
    }
  }
  T(8);
  R(SPRITE_Y + y) = top;
  Z(7) = top;
  firebar_ball(g, y);
}
static u8 spin_firebar(GAME, u8 x, u8 speed) {
  T(9);
  Z(7) = speed;
  int angle = Z(ENEMY_VAR_2 + x) << 8 | Z(ENEMY_VAR_1 + x);
  if (Z(FIREBAR_DIRECTION + x)) angle -= speed, T(28);
  else angle += speed, T(27);
  Z(ENEMY_VAR_1 + x) = (u8)angle;
  return (u8)(angle >> 8);
}
static void run_firebar(GAME, u8 x) {
  T(14);
  CALL(0xcd3c, enemy_outside(g, x));
  if (R(ENEMY_OFFSCREEN) & 8) return T(7);
  T(6);
  if (R(TIMERS_HELD)) {
    T(1);
  } else {
    T(16);
    u8 speed = table(g, FIREBAR_SPEED, x), angle;
    CALL(0xcd4e, angle = spin_firebar(g, x, speed));
    Z(ENEMY_VAR_2 + x) = angle & 0x1f;
  }
  T(12);
  u8 angle = Z(ENEMY_VAR_2 + x);
  if (LIKELY(Z(ENEMY_KIND + x) < 0x1f)) {
    T(1);
  } else {
    T(4);
    bool skip = angle == 8;
    if (skip) {
      T(1);
    } else {
      T(4);
      skip = angle == 0x18;
      if (!skip) T(1);
    }
    if (skip) Z(ENEMY_VAR_2 + x) = ++angle, T(8);
  }
  T(64);
  Z(0xef) = angle;
  CALL(0xcd6c, locate_enemy(g, x));
  /* not the angle: it was lost in the last call, and does not matter here */
  CALL(0xcd6f, find_firebar_ball(g, R(ENEMY_SCREEN_X)));
  u8 y = table(g, ENEMY_SPRITES_AT, x);
  R(SPRITE_Y + y) = R(ENEMY_SCREEN_Y);
  Z(7) = R(ENEMY_SCREEN_Y);
  R(SPRITE_X + y) = R(ENEMY_SCREEN_X);
  Z(6) = R(ENEMY_SCREEN_X);
  Z(0) = 1;
  CALL(0xcd89, firebar_ball(g, y));
  RELOAD(x);
  u8 balls = 5;
  if (UNLIKELY(Z(ENEMY_KIND + x) >= 0x1f)) balls = 11, T(2);
  else T(1);
  T(8);
  Z(0xed) = balls;
  Z(0) = 0;
  do {
    T(22);
    CALL(0xcd9e, find_firebar_ball(g, Z(0xef)));
    CALL(0xcda1, draw_firebar_ball(g));
    if (Z(0) == 4) Z(6) = table(g, ENEMY_SPRITES_AT, R(DUPLICATE_OF)), T(11);
    else T(1);
    T(14);
  } while (++Z(0) < Z(0xed));
  T(-1);
  T(6);
}

/* ---- running ---- */

/* Forgets an enemy that is too far from the screen. */
static void drop_if_outside(GAME, u8 x) {
  T(8);
  u8 kind = Z(ENEMY_KIND + x);
  if (UNLIKELY(kind == FLYING_CHEEP)) return T(7);
  T(12);
  /* the comparisons leave the carry that the additions start with */
  int carry = kind >= HAMMER_BRO, left = R(LEFT_X);
  bool narrow = kind == HAMMER_BRO;
  if (UNLIKELY(narrow)) {
    T(1);
  } else {
    T(4);
    narrow = kind == PIRANHA;
    carry = kind >= PIRANHA;
    if (!narrow) T(1);
  }
  if (narrow) left += 0x38 + carry, carry = left >> 8, left &= 0xff, T(2);
  T(48);
  left -= 0x48 + !carry;
  Z(1) = (u8)left;
  int page = R(LEFT_PAGE) - (left < 0);
  Z(0) = (u8)page;
  int right = R(RIGHT_X) + 0x48 + (page >= 0);
  Z(3) = (u8)right;
  Z(2) = R(RIGHT_PAGE) + (right >> 8);
  u8 low = Z(OBJ_X + ENEMY + x), high = Z(OBJ_PAGE + ENEMY + x);
  if (UNLIKELY((u8)(high - Z(0) - (low < Z(1))) & 0x80)) {
    T(1);
  } else {
    T(16);
    if (LIKELY((u8)(high - Z(2) - (low < Z(3))) & 0x80)) return T(7);
    T(8);
    if (UNLIKELY(Z(ENEMY_STATE + x) == 5)) return T(7);
    T(4);
    if (LIKELY(kind == PIRANHA)) return T(7);
    T(4);
    if (kind == FLAGPOLE_FLAG) return T(7);
    T(4);
    if (kind == STAR_FLAG) return T(7);
    T(4);
    if (kind == SPRING) return T(7);
  }
  T(12);
  CALL(0xd6d2, erase_enemy(g, x));
}

static void show_enemy(GAME, u8 x) {
  T(15);
  CALL(0xc8d7, enemy_outside(g, x));
  CALL(0xc8da, locate_enemy(g, x));
  draw_enemy(g, x);
}
static void run_normal(GAME, u8 x) {
  T(55);
  R(ENEMY_LOOK + x) = 0;
  CALL(0xc8e5, enemy_outside(g, x));
  CALL(0xc8e8, locate_enemy(g, x));
  CALL(0xc8eb, draw_enemy(g, x));
  CALL(0xc8ee, find_enemy_box(g, x));
  CALL(0xc8f1, enemy_meets_level(g, x));
  CALL(0xc8f4, enemies_meet(g, x));
  CALL(0xc8f7, player_meets_enemy(g, x));
  if (R(TIMERS_HELD)) {
    T(2);
  } else {
    T(6);
    CALL(0xc8ff, move_enemy(g, x));
  }
  T(3);
  drop_if_outside(g, x);
}
static void run_flame(GAME, u8 x) {
  T(33);
  CALL(0xc935, flame_moves(g, x));
  CALL(0xc938, enemy_outside(g, x));
  CALL(0xc93b, locate_enemy(g, x));
  CALL(0xc93e, find_enemy_box(g, x));
  CALL(0xc941, player_meets_enemy(g, x));
  drop_if_outside(g, x);
}
static void run_warp_zone(GAME, u8 x) {
  T(6);
  if (!R(SCROLL_LOCK)) return T(7);
  T(8);
  if (Z(OBJ_Y) & Z(OBJ_Y_PAGE)) return T(7);
  T(13);
  R(SCROLL_LOCK) = 0;
  R(WARP_ZONE)++;
  erase_enemy(g, x);
}
static void run_enemy(GAME, u8 x) {
  T(11);
  u8 active = Z(ENEMY_ACTIVE + x);
  push(g, active);
  (void)pop(g);
  if (UNLIKELY(active & 0x80)) { /* the other half of a big one */
    T(15);
    if (table(g, ENEMY_ACTIVE, active & 0xf)) return T(7);
    T(10);
    Z(ENEMY_ACTIVE + x) = 0;
    return;
  }
  T(6);
  if (!active) {
    T(11);
    if (UNLIKELY((R(LEVEL_TASK) & 7) == 7)) return T(7);
    T(3);
    return load_enemy(g, x);
  }
  T(16);
  RELOAD(x);
  u8 kind = Z(ENEMY_KIND + x), which = 0;
  if (kind >= 0x15) which = kind - 0x14, T(4);
  else T(1);
  T(6);
  switch (jump_index(g, 0xc88f, which)) {
  case 0: return run_normal(g, x);
  case 1: return run_flame(g, x);
  case 2: return run_firework(g, x);
  case 3: case 4: case 5: case 6: case 15: case 28: case 31: return T(6);
  case 7: case 8: case 9: case 10: case 11: case 12: case 13: case 14:
    T(9);
    CALL(0xc947, run_firebar(g, x));
    return drop_if_outside(g, x);
  case 16: case 17: case 18: case 19: case 20: case 21: case 22: return run_large_platform(g, x);
  case 23: case 24: return run_small_platform(g, x);
  case 25: return run_bowser(g, x);
  case 26: return run_power_up(g);
  case 27: return run_vine(g, x);
  case 29: return run_star_flag(g, x);
  case 30: return run_spring(g, x);
  case 32: return run_warp_zone(g, x);
  case 33: return show_enemy(g, x);
  default: LEAVE();
  }
}
