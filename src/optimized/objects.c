/* What moves besides the player and the enemies: fireballs, bubbles, blocks,
   coins, hammers, cannons; and points, the clock and the flag. */

/* ---- points ---- */

/* Shows a number of the status bar, its first digit blank if it is zero. */
static void update_number(GAME, u8 which) {
  T(16);
  CALL(0xbc36, draw_numbers(g, which));
  u8 at = R(UPLOAD1_AT);
  if (LIKELY(!table(g, UPLOAD1 - 6, at))) R(UPLOAD1 - 6 + at) = 0x24, T(7);
  else T(1);
  T(9);
}
static void update_status(GAME) {
  T(8);
  update_number(g, table(g, 0xbbfc, R(PLAYER_NUMBER)));
}
static void add_points(GAME) {
  T(14);
  CALL(0xbc2d, add_digits(g, table(g, 0xbbfa, R(PLAYER_NUMBER))));
  update_status(g);
}
static void add_coin(GAME) {
  T(34);
  R(DIGIT_CHANGE + 5) = 1;
  CALL(0xbc09, add_digits(g, table(g, 0xbbf8, R(PLAYER_NUMBER))));
  if (++R(COINS) == 100) R(COINS) = 0, R(LIVES)++, Z(SQUARE2_SOUND) = S2_1UP, T(17);
  else T(1);
  T(6);
  R(DIGIT_CHANGE + 4) = 2;
  add_points(g);
}

/* Counts the score that floats up from an enemy, once, and draws it. */
static void run_score(GAME, u8 x) {
  T(6);
  u8 kind = table(g, FLOATEY_KIND, x);
  if (LIKELY(!kind)) return T(7);
  T(4);
  if (UNLIKELY(kind >= 0x0b)) R(FLOATEY_KIND + x) = kind = 0x0b, T(7);
  else T(1);
  T(8);
  u8 time = table(g, FLOATEY_TIMER, x);
  if (UNLIKELY(!time)) {
    T(11);
    R(FLOATEY_KIND + x) = 0;
    return;
  }
  T(12);
  R(FLOATEY_TIMER + x)--;
  if (UNLIKELY(time == 0x2b)) {
    T(4);
    if (kind == 0x0b) R(LIVES)++, Z(SQUARE2_SOUND) = S2_1UP, T(11);
    else T(1);
    T(31);
    u8 digit = table(g, 0x84b7, kind) >> 4;
    R(DIGIT_CHANGE + digit) = table(g, 0x84b7, kind) & 0xf;
    CALL(0x84fd, add_points(g));
    RELOAD(x);
  } else {
    T(2);
  }
  T(12);
  u8 at = table(g, ENEMY_SPRITES_AT, x), enemy = Z(ENEMY_KIND + x);
  bool alternate = false;
  if (enemy == SPINY) {
    T(1);
  } else {
    T(4);
    if (enemy == PIRANHA) {
      T(1);
    } else {
      T(4);
      if (UNLIKELY(enemy == HAMMER_BRO)) {
        T(1);
        alternate = true;
      } else {
        T(4);
        if (UNLIKELY(enemy == GREY_CHEEP)) {
          T(1);
        } else {
          T(4);
          if (UNLIKELY(enemy == RED_CHEEP)) {
            T(1);
          } else {
            T(4);
            if (enemy >= TALL) {
              T(1);
              alternate = true;
            } else {
              T(8);
              alternate = Z(ENEMY_STATE + x) < 2;
              if (!alternate) T(1);
            }
          }
        }
      }
    }
  }
  if (alternate) {
    T(11);
    at = table(g, BLOCK_SPRITES_AT, R(BLOCK_WHICH));
    RELOAD(x);
  }
  T(8);
  u8 y = table(g, FLOATEY_Y, x);
  if (LIKELY(y >= 0x18)) R(FLOATEY_Y + x) = y - 1, T(7);
  else T(1);
  T(77);
  bool low = y < 0x18;
  y = table(g, FLOATEY_Y, x) - 8 - low;
  CALL(0x853c, fill2(g, at, y));
  u8 left = table(g, FLOATEY_X, x);
  R(SPRITE_X + at) = left;
  R(SPRITE_X + 4 + at) = left + 8;
  R(SPRITE_LOOK + at) = 2;
  R(SPRITE_LOOK + 4 + at) = 2;
  u8 tiles = (u8)(table(g, FLOATEY_KIND, x) << 1);
  R(SPRITE_TILE + at) = table(g, 0x849f, tiles);
  R(SPRITE_TILE + 4 + at) = table(g, 0x84a0, tiles);
}

static void run_clock(GAME) {
  T(6);
  if (!R(MODE)) return T(7);
  T(7);
  u8 task = Z(PLAYER_TASK);
  if (task < 8) return T(7);
  T(4);
  if (UNLIKELY(task == 0x0b)) return T(7);
  T(7);
  if (UNLIKELY(Z(OBJ_Y_PAGE) >= 2)) return T(7);
  T(6);
  if (R(CLOCK_TIMER)) return T(7);
  T(14);
  if (UNLIKELY(!(R(CLOCK) | R(CLOCK + 1) | R(CLOCK + 2)))) {
    T(23);
    R(POWER) = 0;
    CALL(0xb79d, force_injury(g, 0));
    R(TIME_IS_UP)++;
    return;
  }
  T(8);
  if (R(CLOCK) != 1) {
    T(1);
  } else {
    T(10);
    if (!(R(CLOCK + 1) | R(CLOCK + 2))) Z(EVENT_MUSIC) = E_HURRY, T(5);
    else T(1);
  }
  T(25);
  R(CLOCK_TIMER) = 0x18;
  R(DIGIT_CHANGE + 5) = 0xff;
  CALL(0xb792, add_digits(g, 0x23));
  draw_numbers(g, 0xa4);
}

/* ---- fireballs and bubbles ---- */

static void run_fireball(GAME, u8 x) {
  T(11);
  Z(OBJECT) = x;
  if (UNLIKELY(Z(FIREBALL_STATE + x) & 0x80)) {
    T(10);
    CALL(0xb6f3, locate_fireball(g, x));
    return draw_fireball_explosion(g, x);
  }
  T(6);
  u8 state = Z(FIREBALL_STATE + x);
  if (!state) return T(7);
  T(4);
  if (state == 1) {
    T(1);
  } else {
    T(63);
    int left = Z(OBJ_X) + 4; /* the shift left no carry */
    Z(OBJ_X + FIREBALL + x) = (u8)left;
    Z(OBJ_PAGE + FIREBALL + x) = Z(OBJ_PAGE) + (left >> 8);
    Z(OBJ_Y + FIREBALL + x) = Z(OBJ_Y);
    Z(OBJ_Y_PAGE + FIREBALL + x) = 1;
    Z(OBJ_X_SPEED + FIREBALL + x) = table(g, 0xb687, Z(PLAYER_FACING) - 1);
    Z(OBJ_Y_SPEED + FIREBALL + x) = 4;
    R(OBJ_BOX_KIND + FIREBALL + x) = 7;
    Z(FIREBALL_STATE + x)--;
  }
  T(67);
  Z(0) = 0x50;
  Z(2) = 3;
  CALL(0xb6cd, apply_gravity(g, 0, FIREBALL + x));
  CALL(0xb6d0, move_x(g, FIREBALL + x));
  RELOAD(x);
  CALL(0xb6d5, locate_fireball(g, x));
  CALL(0xb6d8, fireball_outside(g, x));
  CALL(0xb6db, find_fireball_box(g, x));
  CALL(0xb6de, fireball_meets_level(g, x));
  if (UNLIKELY(R(FIREBALL_OFFSCREEN) & 0xcc)) {
    T(13);
    Z(FIREBALL_STATE + x) = 0;
    return;
  }
  T(9);
  CALL(0xb6e8, fireball_meets_enemies(g, x));
  draw_fireball(g, Z(OBJECT));
}

static void move_bubble(GAME, u8 x) {
  T(38);
  int fraction = table(g, 0x42c, x) - table(g, 0xb74b, Z(7));
  R(0x42c + x) = (u8)fraction;
  u8 y = Z(OBJ_Y + BUBBLE + x) - (fraction < 0);
  if (UNLIKELY(y < 0x20)) y = 0xf8, T(2);
  else T(1);
  Z(OBJ_Y + BUBBLE + x) = y;
}
static void start_bubble(GAME, u8 x) {
  T(55);
  u8 ahead = 0, carry = Z(PLAYER_FACING) & 1;
  if (carry) ahead = 8, T(2);
  else T(1);
  int left = Z(OBJ_X) + ahead + carry;
  Z(OBJ_X + BUBBLE + x) = (u8)left;
  Z(OBJ_PAGE + BUBBLE + x) = Z(OBJ_PAGE) + (left >> 8);
  Z(OBJ_Y + BUBBLE + x) = Z(OBJ_Y) + 8;
  Z(OBJ_Y_PAGE + BUBBLE + x) = 1;
  R(BUBBLE_TIMER) = table(g, 0xb74d, Z(7));
  move_bubble(g, x);
}
static void run_bubble(GAME, u8 x) {
  T(17);
  Z(7) = table(g, RANDOM + 1, x) & 1;
  if (Z(OBJ_Y + BUBBLE + x) != 0xf8) return T(1), move_bubble(g, x);
  T(6);
  if (R(BUBBLE_TIMER)) return T(7);
  start_bubble(g, x);
}

/* Whether a fireball leaves now. */
static bool throws_fireball(GAME) {
  T(7);
  u8 button = Z(AB_BUTTONS) & SMB_B;
  if (!button) return T(1), false;
  T(5);
  if (button & Z(AB_BEFORE)) return T(1), false;
  T(14);
  u8 x = R(FIREBALL_COUNT) & 1;
  if (Z(FIREBALL_STATE + x)) return T(1), false;
  T(7);
  if (Z(OBJ_Y_PAGE) != 1) return T(1), false;
  T(6);
  if (R(CROUCHING)) return T(1), false;
  T(7);
  if (Z(PLAYER_STATE) == 3) return T(1), false;
  T(31);
  Z(SQUARE1_SOUND) = S1_FIREBALL;
  Z(FIREBALL_STATE + x) = 2;
  R(THROW_TIMER) = R(PLAYER_STEP_TIME);
  R(STEP_TIMER) = R(PLAYER_STEP_TIME) - 1;
  R(FIREBALL_COUNT)++;
  return true;
}
static void run_fireballs(GAME) {
  T(8);
  if (R(POWER) >= 2) {
    throws_fireball(g);
    T(16);
    CALL(0xb666, run_fireball(g, 0));
    CALL(0xb66b, run_fireball(g, 1));
  } else {
    T(1);
  }
  T(6);
  if (R(AREA_KIND)) return T(7);
  T(2);
  for (int i = 2; i >= 0; i--) {
    u8 x = (u8)i;
    T(32);
    Z(OBJECT) = x;
    CALL(0xb677, run_bubble(g, x));
    CALL(0xb67a, locate_bubble(g, x));
    CALL(0xb67d, bubble_outside(g, x));
    CALL(0xb680, draw_bubble(g, x));
  }
  T(-1);
  T(6);
}

/* ---- whirlpools, the flagpole, springs, vines ---- */

static void pull_player(GAME, u8 y) {
  T(58);
  Z(0) = table(g, CANNON_Y, y) >> 1;
  int middle = table(g, CANNON_X, y) + Z(0);
  Z(1) = (u8)middle;
  Z(0) = table(g, CANNON_PAGE, y) + (middle >> 8);
  if (!(Z(FRAME) & 1)) {
    T(1);
  } else {
    T(16);
    u8 pages = Z(0) - Z(OBJ_PAGE) - (Z(1) < Z(OBJ_X));
    if (pages & 0x80) {
      T(21);
      int x = Z(OBJ_X) - 1;
      Z(OBJ_X) = (u8)x;
      Z(OBJ_PAGE) -= x < 0;
    } else {
      T(9);
      if (R(OBJ_COLLISION) & 1) {
        T(18);
        int x = Z(OBJ_X) + 1;
        Z(OBJ_X) = (u8)x;
        Z(OBJ_PAGE) += x >> 8;
      } else {
        T(1);
      }
    }
  }
  Z(0) = 0x10;
  R(CANNON_TIMER) = 1;
  Z(2) = 1;
  apply_gravity(g, 0, PLAYER);
}
static void run_whirlpools(GAME) {
  T(6);
  if (R(AREA_KIND)) return T(7);
  T(10);
  R(CANNON_TIMER) = 0;
  if (R(TIMERS_HELD)) return T(7);
  T(2);
  for (int i = 4; i >= 0; i--) {
    u8 y = (u8)i;
    T(19);
    int right = table(g, CANNON_X, y) + table(g, CANNON_Y, y);
    Z(2) = (u8)right;
    u8 page = table(g, CANNON_PAGE, y);
    if (!page) {
      T(1);
    } else {
      T(23);
      Z(1) = page + (right >> 8);
      int left = Z(OBJ_X) - table(g, CANNON_X, y);
      u8 pages = Z(OBJ_PAGE) - table(g, CANNON_PAGE, y) - (left < 0);
      if (pages & 0x80) {
        T(1);
      } else {
        T(16);
        pages = Z(1) - Z(OBJ_PAGE) - (Z(2) < Z(OBJ_X));
        if (!(pages & 0x80)) return T(1), pull_player(g, y);
      }
    }
    T(5);
  }
  T(-1);
  T(6);
}

static void run_flagpole(GAME) {
  T(13);
  u8 x = 5;
  Z(OBJECT) = x;
  if (Z(ENEMY_KIND + x) != FLAGPOLE_FLAG) return T(7);
  T(7);
  if (LIKELY(Z(PLAYER_TASK) != 4)) {
    T(4);
  } else {
    T(7);
    if (Z(PLAYER_STATE) != 3) {
      T(4);
    } else {
      T(8);
      bool down = Z(OBJ_Y + ENEMY + x) >= 0xaa;
      if (down) {
        T(1);
      } else {
        T(7);
        down = Z(OBJ_Y) >= 0xa2;
        if (down) T(1);
      }
      if (down) {
        T(28);
        u8 score = R(FLAG_SCORE), points = table(g, 0xb84b, score);
        R(DIGIT_CHANGE + table(g, 0xb850, score)) = points;
        CALL(0xb8a5, add_points(g));
        RELOAD(x);
        Z(PLAYER_TASK) = 5;
      } else {
        T(46);
        int sum = table(g, ENEMY_VAR_4, x) + 0xff;
        R(ENEMY_VAR_4 + x) = (u8)sum;
        Z(OBJ_Y + ENEMY + x) += 1 + (sum >> 8);
        sum = R(FLAG_SCORE_FRACTION) - 0xff;
        R(FLAG_SCORE_FRACTION) = (u8)sum;
        R(FLAG_SCORE_Y) -= 1 + (sum < 0);
      }
    }
  }
  T(24);
  CALL(0xb8ac, enemy_outside(g, x));
  CALL(0xb8af, locate_enemy(g, x));
  CALL(0xb8b2, draw_flag(g, x));
}

static void run_spring(GAME, u8 x) {
  T(12);
  CALL(0xb8ba, enemy_outside(g, x));
  if (R(TIMERS_HELD)) {
    T(2);
  } else {
    T(6);
    if (!R(SPRING_STEP)) {
      T(2);
    } else {
      T(10);
      u8 y = R(SPRING_STEP) - 1;
      if (y & 2) T(11), Z(OBJ_Y) -= 2;
      else T(13), Z(OBJ_Y) += 2;
      T(18);
      Z(OBJ_Y + ENEMY + x) = Z(ENEMY_VAR_1 + x) + table(g, 0xb8b6, y);
      if (y < 1) {
        T(1);
      } else {
        T(7);
        if (!(Z(AB_BUTTONS) & SMB_A)) {
          T(1);
        } else {
          T(5);
          if (SMB_A & Z(AB_BEFORE)) T(1);
          else R(SPRING_FORCE) = 0xf4, T(6);
        }
      }
      T(4);
      if (y == 3) Z(OBJ_Y_SPEED) = R(SPRING_FORCE), R(SPRING_STEP) = 0, T(13);
      else T(2);
    }
  }
  T(24);
  CALL(0xb902, locate_enemy(g, x));
  CALL(0xb905, draw_enemy(g, x));
  CALL(0xb908, drop_if_outside(g, x));
  if (!R(SPRING_STEP)) return T(7);
  T(6);
  if (R(SPRING_TIMER)) return T(7);
  T(18);
  R(SPRING_TIMER) = 4;
  R(SPRING_STEP)++;
}

/* A vine from a block, in the enemy's place. */
static void grow_vine(GAME, u8 x, u8 block) {
  T(66);
  Z(ENEMY_KIND + x) = VINE;
  Z(ENEMY_ACTIVE + x) = 1;
  Z(OBJ_PAGE + ENEMY + x) = table(g, OBJ_PAGE + BLOCK, block);
  Z(OBJ_X + ENEMY + x) = table(g, OBJ_X + BLOCK, block);
  u8 top = table(g, OBJ_Y + BLOCK, block);
  Z(OBJ_Y + ENEMY + x) = top;
  if (!R(VINE_COUNT)) R(VINE_START_Y) = top, T(4);
  else T(1);
  R(VINE_OBJECT_AT + R(VINE_COUNT)) = x;
  R(VINE_COUNT)++;
  Z(SQUARE2_SOUND) = S2_VINE;
}
static void run_vine(GAME, u8 x) {
  T(4);
  if (x != 5) return T(10);
  T(16);
  if (R(VINE_HEIGHT) == table(g, 0xb949, R(VINE_COUNT) - 1)) {
    T(1);
  } else {
    T(9);
    if (Z(FRAME) >> 1 & 1) Z(OBJ_Y + ENEMY + 5)--, R(VINE_HEIGHT)++, T(14);
    else T(1);
  }
  T(8);
  if (R(VINE_HEIGHT) < 8) return T(10);
  T(14);
  CALL(0xb971, locate_enemy(g, x));
  CALL(0xb974, enemy_outside(g, x));
  u8 y = 0;
  do {
    T(15);
    CALL(0xb979, draw_vine(g, y));
    y++;
  } while (y != R(VINE_COUNT));
  T(-1);
  T(8);
  if (R(ENEMY_OFFSCREEN) & 0xc) {
    T(2);
    do {
      y--;
      T(15);
      CALL(0xb98d, erase_enemy(g, table(g, VINE_OBJECT_AT, y)));
    } while (y);
    T(-1);
    T(8);
    R(VINE_COUNT) = 0;
    R(VINE_HEIGHT) = 0;
  } else {
    T(1);
  }
  T(8);
  if (R(VINE_HEIGHT) < 0x20) return T(10);
  T(19);
  CALL(0xb9a6, block_at(g, 1, 6, 0x1b));
  y = Z(2);
  if (y >= 0xd0) return T(10);
  T(7);
  if (load(g, 6, y)) return T(10);
  T(17);
  store(g, 6, y, 0x26); /* can be climbed */
}

/* ---- cannons and hammers ---- */

static void remove_bullet(GAME, u8 x) {
  T(12);
  CALL(0xba85, erase_enemy(g, x));
}
static void run_bullet(GAME, u8 x) {
  T(6);
  if (R(TIMERS_HELD)) {
    T(1);
  } else {
    T(6);
    if (Z(ENEMY_STATE + x)) {
      T(1);
    } else {
      T(10);
      if ((R(ENEMY_OFFSCREEN) & 0xc) == 0xc) return T(1), remove_bullet(g, x);
      T(33);
      int distance;
      CALL(0xba47, distance = distance_from_player(g, x));
      u8 direction = 1;
      if (distance >> 8 & 0x80) T(1);
      else direction = 2, T(2);
      Z(OBJ_DIRECTION + ENEMY + x) = direction;
      Z(OBJ_X_SPEED + ENEMY + x) = table(g, 0xba31, direction - 1);
      /* not when the player is too near */
      if ((u8)(Z(0) + 0x28 + (distance >= 0)) < 0x50) return T(1), remove_bullet(g, x);
      T(18);
      Z(ENEMY_STATE + x) = 1;
      R(ENEMY_TIMER + x) = 10;
      Z(SQUARE2_SOUND) = S2_BLAST;
    }
    T(8);
    if (Z(ENEMY_STATE + x) & 0x20) {
      T(6);
      CALL(0xba70, enemy_falls_defeated(g, x));
    } else {
      T(1);
    }
    T(6);
    CALL(0xba73, move_enemy_x(g, x));
  }
  T(27);
  CALL(0xba76, enemy_outside(g, x));
  CALL(0xba79, locate_enemy(g, x));
  CALL(0xba7c, find_enemy_box(g, x));
  CALL(0xba7f, player_meets_enemy(g, x));
  draw_enemy(g, Z(OBJECT));
}
/* True if a bullet came out. */
static bool fire_cannon(GAME, u8 x) {
  T(6);
  if (Z(ENEMY_ACTIVE + x)) return T(2), false;
  T(16);
  u8 y = table(g, RANDOM + 1, x) & table(g, 0xb9ba, R(HARD));
  if (y >= 6) return T(2), false;
  T(8);
  if (!table(g, CANNON_PAGE, y)) return T(2), false;
  T(6);
  u8 timer = table(g, CANNON_TIMER, y);
  if (timer) return T(10), R(CANNON_TIMER + y) = timer - 1, false;
  T(7);
  if (R(TIMERS_HELD)) return T(2), false;
  T(67);
  R(CANNON_TIMER + y) = 14;
  Z(OBJ_PAGE + ENEMY + x) = table(g, CANNON_PAGE, y);
  Z(OBJ_X + ENEMY + x) = table(g, CANNON_X, y);
  Z(OBJ_Y + ENEMY + x) = table(g, CANNON_Y, y) - 8;
  Z(OBJ_Y_PAGE + ENEMY + x) = 1;
  Z(ENEMY_ACTIVE + x) = 1;
  Z(ENEMY_STATE + x) = 0;
  R(OBJ_BOX_KIND + ENEMY + x) = 9;
  Z(ENEMY_KIND + x) = CANNON_BULLET;
  return true;
}
static void run_cannons(GAME) {
  T(6);
  if (!R(AREA_KIND)) return T(8);
  T(2);
  for (int i = 2; i >= 0; i--) {
    u8 x = (u8)i;
    T(3);
    Z(OBJECT) = x;
    if (LIKELY(!fire_cannon(g, x))) {
      T(8);
      if (LIKELY(Z(ENEMY_KIND + x) != CANNON_BULLET)) {
        T(1);
      } else {
        T(12);
        CALL(0xba20, drop_if_outside(g, x));
        if (!Z(ENEMY_ACTIVE + x)) {
          T(1);
        } else {
          T(12);
          CALL(0xba27, enemy_outside(g, x));
          CALL(0xba2a, run_bullet(g, x));
        }
      }
    }
    T(6);
  }
  T(-2);
  T(6);
}

/* Gives the hammer bro a hammer; false if there is none to spare. */
static bool take_hammer(GAME) {
  T(8);
  u8 y = R(RANDOM + 1) & 7;
  if (!y) y = R(RANDOM + 1) & 8, T(6);
  else T(1);
  T(8);
  if (table(g, MISC_STATE, y)) return T(12), false;
  T(10);
  if (Z(ENEMY_ACTIVE + table(g, 0xba89, y))) return T(12), false;
  T(32);
  R(HAMMER_OWNER + y) = Z(OBJECT);
  R(MISC_STATE + y) = 0x90;
  R(MISC_BOX_KIND + y) = 7;
  return true;
}
static void run_hammer(GAME, u8 x) {
  T(6);
  if (R(TIMERS_HELD)) {
    T(2);
  } else {
    T(14);
    u8 state = Z(MISC_STATE + x) & 0x7f, y = table(g, HAMMER_OWNER, x);
    if (state < 2) {
      T(51);
      Z(0) = 0x10;
      Z(1) = 0x0f;
      Z(2) = 4;
      CALL(0xbae8, apply_gravity(g, 0, MISC + x));
      CALL(0xbaeb, move_x(g, MISC + x));
      RELOAD(x);
      CALL(0xbb28, player_meets_hammer(g, x));
      RELOAD(x);
    } else {
      if (state == 2) {
        T(35);
        Z(OBJ_Y_SPEED + MISC + x) = 0xfe;
        R(ENEMY_STATE + y) = table(g, ENEMY_STATE, y) & 0xf7;
        u8 speed = table(g, 0xba92, R(OBJ_DIRECTION + ENEMY + y) - 1);
        RELOAD(x);
        Z(OBJ_X_SPEED + MISC + x) = speed;
      } else {
        T(4);
      }
      T(49);
      Z(MISC_STATE + x)--;
      int left = table(g, OBJ_X + ENEMY, y) + 2;
      Z(OBJ_X + MISC + x) = (u8)left;
      Z(OBJ_PAGE + MISC + x) = table(g, OBJ_PAGE + ENEMY, y) + (left >> 8);
      Z(OBJ_Y + MISC + x) = table(g, OBJ_Y + ENEMY, y) - 10;
      Z(OBJ_Y_PAGE + MISC + x) = 1;
    }
  }
  T(30);
  CALL(0xbb2b, misc_outside(g, x));
  CALL(0xbb2e, locate_misc(g, x));
  CALL(0xbb31, find_misc_box(g, x));
  CALL(0xbb34, draw_hammer(g, x));
}

/* ---- coins ---- */

/* A free place for a coin; the last one if there is none. Tells whether it had
   to look further than the first. */
static u8 free_misc(GAME, bool *searched) {
  T(2);
  *searched = false;
  u8 y = 8;
  for (;;) {
    T(6);
    if (!table(g, MISC_STATE, y)) {
      T(1);
      break;
    }
    T(6);
    y--;
    *searched = true;
    if (y == 5) {
      T(2);
      y = 8;
      break;
    }
    T(1);
  }
  T(10);
  R(COIN_AT) = y;
  return y;
}
static void start_coin(GAME, u8 x, u8 y) {
  T(43);
  R(OBJ_Y_SPEED + MISC + y) = 0xfb;
  R(OBJ_Y_PAGE + MISC + y) = 1;
  R(MISC_STATE + y) = 1;
  Z(SQUARE2_SOUND) = S2_COIN;
  Z(OBJECT) = x;
  CALL(0xbb7d, add_coin(g));
  R(COINS_TO_1UP)++;
}
static void coin_from_block(GAME, u8 x) {
  T(40);
  bool searched;
  u8 y;
  CALL(0xbb38, y = free_misc(g, &searched));
  R(OBJ_PAGE + MISC + y) = Z(OBJ_PAGE + BLOCK + x);
  R(OBJ_X + MISC + y) = Z(OBJ_X + BLOCK + x) | 5;
  R(OBJ_Y + MISC + y) = Z(OBJ_Y + BLOCK + x) - 16 - !searched;
  start_coin(g, x, y);
}
static void coin_on_block(GAME, u8 x) {
  T(43);
  bool searched;
  u8 y;
  CALL(0xbb51, y = free_misc(g, &searched));
  R(OBJ_PAGE + MISC + y) = table(g, BLOCK_PAGE2, x);
  R(OBJ_X + MISC + y) = (u8)(Z(6) << 4) | 5;
  R(OBJ_Y + MISC + y) = Z(2) + 0x20 + (Z(6) >> 4 & 1);
  start_coin(g, x, y);
}
/* True if it is over. */
static bool move_coin(GAME, u8 x) {
  T(8);
  if (Z(MISC_STATE + x) == 1) {
    T(43);
    Z(0) = 0x50;
    Z(2) = 6;
    Z(1) = 3;
    CALL(0xbbdb, apply_gravity(g, 0, MISC + x));
    if (UNLIKELY(Z(OBJ_Y_SPEED + MISC + x) == 5)) Z(MISC_STATE + x)++, T(6);
    else T(1);
    return false;
  }
  T(38);
  Z(MISC_STATE + x)++;
  int left = Z(OBJ_X + MISC + x) + R(SCROLL_BY);
  Z(OBJ_X + MISC + x) = (u8)left;
  Z(OBJ_PAGE + MISC + x) += left >> 8;
  if (LIKELY(Z(MISC_STATE + x) != 0x30)) return T(1), false;
  T(9);
  Z(MISC_STATE + x) = 0;
  return true;
}
static void run_misc(GAME) {
  static const u8 none[9];
  if (!memcmp(&Z(MISC_STATE), none, 9)) {
    Z(OBJECT) = 0;
    return T(2 + 9 * 15 - 1 + 6);
  }
  T(2);
  for (int i = 8; i >= 0; i--) {
    u8 x = (u8)i;
    T(9);
    Z(OBJECT) = x;
    if (!Z(MISC_STATE + x)) {
      T(1);
    } else {
      T(4);
      if (Z(MISC_STATE + x) & 0x80) {
        T(9);
        CALL(0xbba1, run_hammer(g, x));
      } else {
        T(1);
        if (LIKELY(!move_coin(g, x))) {
          T(24);
          CALL(0xbbe8, locate_misc(g, x));
          CALL(0xbbeb, misc_outside(g, x));
          CALL(0xbbee, find_misc_box(g, x));
          CALL(0xbbf1, draw_coin(g, x));
        }
      }
    }
    T(5);
  }
  T(-1);
  T(6);
}

/* ---- power-ups and blocks ---- */

static void start_power_up(GAME) {
  T(21);
  Z(ENEMY_STATE + 5) = 1;
  Z(ENEMY_ACTIVE + 5) = 1;
  R(OBJ_BOX_KIND + ENEMY + 5) = 3;
  if (Z(POWER_UP_KIND) < 2) {
    T(11);
    u8 kind = R(POWER);
    if (kind >= 2) kind >>= 1, T(2);
    else T(1);
    Z(POWER_UP_KIND) = kind;
  } else {
    T(1);
  }
  T(17);
  R(ENEMY_LOOK + 5) = 0x20;
  Z(SQUARE2_SOUND) = S2_POWER_UP_APPEARS;
}
static void power_up_from_block(GAME, u8 x, u8 kind) {
  T(41);
  Z(POWER_UP_KIND) = kind;
  Z(ENEMY_KIND + 5) = POWER_UP;
  Z(OBJ_PAGE + ENEMY + 5) = Z(OBJ_PAGE + BLOCK + x);
  Z(OBJ_X + ENEMY + 5) = Z(OBJ_X + BLOCK + x);
  Z(OBJ_Y_PAGE + ENEMY + 5) = 1;
  Z(OBJ_Y + ENEMY + 5) = Z(OBJ_Y + BLOCK + x) - 8;
  start_power_up(g);
}
static void run_power_up(GAME) {
  T(10);
  u8 x = 5;
  Z(OBJECT) = x;
  if (!Z(ENEMY_STATE + 5)) return T(7);
  T(4);
  if (Z(ENEMY_STATE + 5) & 0x80) {
    T(6);
    if (R(TIMERS_HELD)) {
      T(1);
    } else {
      T(5);
      u8 kind = Z(POWER_UP_KIND);
      bool mushroom = !kind;
      if (mushroom) {
        T(1);
      } else {
        T(4);
        mushroom = kind == 3;
        if (UNLIKELY(mushroom)) T(1);
      }
      if (mushroom) {
        T(15);
        CALL(0xbcaa, enemy_walks(g, x));
        CALL(0xbcad, enemy_meets_level(g, x));
      } else {
        T(4);
        if (LIKELY(kind != 2)) {
          T(1);
        } else {
          T(15);
          CALL(0xbca1, enemy_hops(g, x));
          CALL(0xbca4, enemy_bounces(g, x));
        }
      }
    }
  } else {
    T(8);
    if (Z(FRAME) & 3) {
      T(1);
    } else {
      T(17);
      Z(OBJ_Y + ENEMY + 5)--;
      if (Z(ENEMY_STATE + 5)++ < 0x11) {
        T(1);
      } else {
        T(23);
        Z(OBJ_X_SPEED + ENEMY + x) = 0x10;
        Z(ENEMY_STATE + 5) = 0x80;
        R(ENEMY_LOOK + 5) = 0;
        Z(OBJ_DIRECTION + ENEMY + x) = 1;
      }
    }
    T(7);
    if (Z(ENEMY_STATE + 5) < 6) return T(7);
  }
  T(42);
  CALL(0xbcd8, locate_enemy(g, x));
  CALL(0xbcdb, enemy_outside(g, x));
  CALL(0xbcde, find_enemy_box(g, x));
  CALL(0xbce1, draw_power_up(g));
  CALL(0xbce4, player_meets_enemy(g, x));
  CALL(0xbce7, drop_if_outside(g, x));
}

/* Which of the blocks that hold something it is; -1 if none. */
static int find_kind(GAME, u8 block) {
  T(2);
  for (int y = 13; y >= 0; y--) {
    T(6);
    if (table(g, 0xbde8, (u8)y) == block) return T(8), y;
    T(6);
  }
  T(-2);
  T(8);
  return -1;
}

static void place_block(GAME, u8 x) {
  T(40);
  int left = Z(OBJ_X) + 8;
  Z(OBJ_X + BLOCK + x) = left & 0xf0;
  Z(OBJ_PAGE + BLOCK + x) = Z(OBJ_PAGE) + (left >> 8);
  R(BLOCK_PAGE2 + x) = Z(OBJ_PAGE + BLOCK + x);
  Z(OBJ_Y_PAGE + BLOCK + x) = Z(OBJ_Y_PAGE);
}

/* Takes the coin that lies on the block. */
static u8 check_above(GAME) {
  T(9);
  u8 x = R(BLOCK_WHICH);
  if (!Z(2)) return T(7), x;
  T(20);
  Z(2) -= 16;
  if (load(g, 6, Z(2)) != 0xc2) return T(7), x;
  T(30);
  store(g, 6, Z(2), 0);
  CALL(0xbe37, remove_block(g));
  x = R(BLOCK_WHICH);
  CALL(0xbe3d, coin_on_block(g, x));
  return Z(OBJECT);
}

static void bump_block(GAME) {
  T(42);
  u8 x;
  CALL(0xbd9b, x = check_above(g));
  Z(SQUARE1_SOUND) = S1_BUMP;
  Z(OBJ_X_SPEED + BLOCK + x) = 0;
  R(OBJ_Y_FORCE + BLOCK + x) = 0;
  Z(OBJ_Y_SPEED) = 0;
  Z(OBJ_Y_SPEED + BLOCK + x) = 0xfe;
  int kind;
  CALL(0xbdb1, kind = find_kind(g, Z(5)));
  if (kind < 0) return T(7);
  T(12);
  if (kind >= 9) kind -= 5, T(2);
  else T(1);
  switch (jump_index(g, 0xbdbd, (u8)kind)) {
  case 0: case 4: T(10); return power_up_from_block(g, x, 0);
  case 6: T(6); return power_up_from_block(g, x, 2);
  case 3: case 8: T(2); return power_up_from_block(g, x, 3);
  case 1: case 2: case 7: return coin_from_block(g, x);
  case 5:
    T(18);
    CALL(0xbde4, grow_vine(g, 5, R(BLOCK_WHICH)));
    return;
  default: LEAVE();
  }
}

static void start_chunks(GAME, u8 x) {
  T(83);
  R(BLOCK_START_X + x) = Z(OBJ_X + BLOCK + x);
  Z(OBJ_X_SPEED + BLOCK + x) = 0xf0;
  Z(OBJ_X_SPEED + BLOCK + 2 + x) = 0xf0;
  Z(OBJ_Y_SPEED + BLOCK + x) = 0xfa;
  Z(OBJ_Y_SPEED + BLOCK + 2 + x) = 0xfc;
  R(OBJ_Y_FORCE + BLOCK + x) = 0;
  R(OBJ_Y_FORCE + BLOCK + 2 + x) = 0;
  Z(OBJ_PAGE + BLOCK + 2 + x) = Z(OBJ_PAGE + BLOCK + x);
  Z(OBJ_X + BLOCK + 2 + x) = Z(OBJ_X + BLOCK + x);
  Z(OBJ_Y + BLOCK + 2 + x) = Z(OBJ_Y + BLOCK + x) + 8;
}
static void shatter_block(GAME) {
  T(49);
  u8 x;
  CALL(0xbe02, x = check_above(g));
  R(BLOCK_REPLACE + x) = 1;
  Z(NOISE_SOUND) = N_BRICK;
  CALL(0xbe0c, start_chunks(g, x));
  Z(OBJ_Y_SPEED) = 0xfe;
  R(DIGIT_CHANGE + 5) = 5;
  CALL(0xbe18, add_points(g));
}

/* The player hits a block from below. */
static void hit_block(GAME, u8 block) {
  T(67);
  push(g, block);
  u8 x = R(BLOCK_WHICH), state = 0x11;
  if (!R(PLAYER_SMALL)) state = 0x12, T(2);
  else T(1);
  Z(BLOCK_STATE + x) = state;
  CALL(0xbcfc, break_block(g, x));
  x = R(BLOCK_WHICH);
  R(BLOCK_START_Y + x) = Z(2);
  R(BLOCK_COLUMN + x) = Z(6);
  block = load(g, 6, Z(2));
  int kind;
  CALL(0xbd0f, kind = find_kind(g, block));
  Z(0) = block;
  u8 after = block;
  if (!R(PLAYER_SMALL)) after = 0, T(2);
  else T(1);
  T(2);
  if (kind < 0) {
    T(1);
  } else {
    T(15);
    Z(BLOCK_STATE + x) = 0x11;
    after = 0xc4;
    bool coins = block == 0x58;
    if (coins) {
      T(1);
    } else {
      T(4);
      coins = block == 0x5d;
      if (!coins) T(1);
    }
    if (coins) {
      T(6);
      if (!R(BRICK_COIN_FLAG)) R(BRICK_COIN_TIMER) = 0x0b, R(BRICK_COIN_FLAG)++, T(12);
      else T(1);
      T(8);
      after = block;
      if (!R(BRICK_COIN_TIMER)) after = 0xc4, T(2);
      else T(1);
    }
  }
  T(43);
  R(BLOCK_TILE + x) = after;
  CALL(0xbd44, place_block(g, x));
  store(g, 6, Z(2), 0x23);
  R(BUMP_TIMER) = 0x10;
  Z(5) = pop(g);
  u8 low = 1;
  if (R(CROUCHING)) {
    T(3);
  } else {
    T(6);
    if (R(PLAYER_SMALL)) T(2);
    else low = 0, T(1);
  }
  T(23);
  Z(OBJ_Y + BLOCK + x) = (Z(OBJ_Y) + table(g, 0xbceb, low)) & 0xf0;
  if (Z(BLOCK_STATE + x) == 0x11) {
    T(7);
    CALL(0xbd78, bump_block(g));
  } else {
    T(9);
    CALL(0xbd72, shatter_block(g));
  }
  T(16);
  R(BLOCK_WHICH) ^= 1;
}

static void run_block(GAME, u8 x) {
  T(6);
  u8 state = Z(BLOCK_STATE + x);
  if (LIKELY(!state)) {
    T(1);
    goto store;
  }
  T(19);
  state &= 0xf;
  push(g, state);
  if (state == 1) {
    T(42);
    CALL(0xbeb3, move_block_y(g, BLOCK + x));
    RELOAD(x);
    CALL(0xbeb8, locate_blocks(g, x));
    CALL(0xbebb, block_outside(g, x));
    CALL(0xbebe, draw_block(g, x));
    (void)pop(g);
    if ((Z(OBJ_Y + BLOCK + x) & 0xf) >= 5) {
      T(1);
      goto store;
    }
    T(7);
    R(BLOCK_REPLACE + x) = 1;
  } else {
    T(63);
    CALL(0xbe80, move_block_y(g, BLOCK + x));
    CALL(0xbe83, move_x(g, BLOCK + x));
    CALL(0xbe8b, move_block_y(g, BLOCK + 2 + x));
    CALL(0xbe8e, move_x(g, BLOCK + 2 + x));
    RELOAD(x);
    CALL(0xbe93, locate_blocks(g, x));
    CALL(0xbe96, block_outside(g, x));
    CALL(0xbe99, draw_chunks(g, x));
    (void)pop(g);
    if (!Z(OBJ_Y_PAGE + BLOCK + x)) {
      T(1);
      goto store;
    }
    T(11);
    push(g, state);
    if (Z(OBJ_Y + BLOCK + 2 + x) > 0xf0) Z(OBJ_Y + BLOCK + 2 + x) = 0xf0, T(4);
    else T(1);
    T(12);
    (void)pop(g);
    if (Z(OBJ_Y + BLOCK + x) < 0xf0) {
      T(1);
      goto store;
    }
    T(3);
  }
  T(2);
  state = 0;
store:
  T(10);
  Z(BLOCK_STATE + x) = state;
}

/* Puts the blocks that were bumped back into the level. */
static void replace_bumped(GAME) {
  T(2);
  for (int i = 1; i >= 0; i--) {
    u8 x = (u8)i;
    T(9);
    Z(OBJECT) = x;
    if (R(UPLOAD1)) {
      T(1);
    } else {
      T(6);
      if (LIKELY(!table(g, BLOCK_REPLACE, x))) {
        T(1);
      } else {
        T(44);
        Z(6) = table(g, BLOCK_COLUMN, x);
        Z(7) = 5;
        Z(2) = table(g, BLOCK_START_Y, x);
        u8 block = table(g, BLOCK_TILE, x);
        store(g, 6, Z(2), block);
        CALL(0xbef6, replace_block(g, block, x));
        R(BLOCK_REPLACE + x) = 0;
      }
    }
    T(6);
  }
  T(-2);
  T(6);
}
