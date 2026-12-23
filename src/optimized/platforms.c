/* Platforms: how they move, and the player on them. */

static void place_player(GAME, u8 x, u8 top) {
  T(7);
  if (Z(PLAYER_TASK) == 0x0b) return T(7);
  T(8);
  if (Z(OBJ_Y_PAGE + ENEMY + x) != 1) return T(7);
  T(29);
  Z(OBJ_Y) = top - 0x20;
  Z(OBJ_Y_PAGE) = 1 - (top < 0x20);
  Z(OBJ_Y_SPEED) = 0;
  R(OBJ_Y_FORCE) = 0;
}
static void carry_player(GAME, u8 x) {
  T(4);
  place_player(g, x, Z(OBJ_Y + ENEMY + x));
}
static void carry_player_small(GAME, u8 x, u8 which) {
  T(16); /* skips an instruction by making it an operand */
  place_player(g, x, Z(OBJ_Y + ENEMY + x) + table(g, 0xdc16, which));
}
/* Along with the platform, which moved by (0). */
static void carry_player_x(GAME, u8 x) {
  T(19);
  u8 by = Z(0);
  int left = Z(OBJ_X) + by;
  Z(OBJ_X) = (u8)left;
  if (by & 0x80) Z(OBJ_PAGE) -= left < 0x100, T(3);
  else Z(OBJ_PAGE) += left >> 8, T(5);
  T(19);
  R(PLATFORM_SCROLL) = by;
  CALL(0xd62d, carry_player(g, x));
}

/* ---- the pair on ropes ---- */

static void stop_pair(GAME, u8 x, u8 y) {
  T(22);
  CALL(0xd5b1, stop_enemy_y(g, x));
  R(OBJ_Y_SPEED + ENEMY + y) = 0;
  R(OBJ_Y_FORCE + ENEMY + y) = 0;
}
static void start_fall(GAME, u8 partner) {
  T(41);
  CALL(0xd59a, enemy_outside(g, partner));
  u8 x;
  RELOAD(x);
  CALL(0xd59f, show_score(g, x, 6));
  R(FLOATEY_X + x) = R(PLAYER_SCREEN_X);
  R(FLOATEY_Y + x) = Z(OBJ_Y);
  Z(OBJ_DIRECTION + ENEMY + x) = 1;
  stop_pair(g, x, 1); /* the partner's number is lost by now */
}
/* Where in picture memory the end of the rope is: (1), (0). */
static void find_rope(GAME, u8 y, u8 speed) {
  T(17);
  push(g, speed);
  int left = table(g, OBJ_X + ENEMY, y) + 8;
  if (!R(HARD)) left = (u8)left + 0x10, T(4);
  else T(1);
  T(37);
  push(g, (u8)left);
  Z(2) = table(g, OBJ_PAGE + ENEMY, y) + (left >> 8);
  Z(0) = (pop(g) & 0xf0) >> 3;
  u8 top = Z(OBJ_Y + ENEMY + y);
  (void)pop(g);
  if (speed & 0x80) top += 8, T(8);
  else T(1);
  T(59);
  u8 low = (u8)(top << 2) | top >> 7;
  push(g, low);
  Z(1) = top >> 6 | 0x20;
  Z(1) |= (Z(2) & 1) << 2;
  Z(0) += pop(g) & 0xe0;
  if (table(g, OBJ_Y + ENEMY, y) < 0xe8) return T(7);
  T(14);
  Z(0) &= 0xbf;
}
static void draw_ropes(GAME) {
  T(13);
  u8 y = Z(OBJECT);
  if (!(table(g, OBJ_Y_SPEED + ENEMY, y) | table(g, OBJ_Y_FORCE + ENEMY, y))) return T(11);
  T(8);
  u8 x = R(UPLOAD1_AT);
  if (x >= 0x20) return T(11);
  T(45);
  u8 speed = table(g, OBJ_Y_SPEED + ENEMY, y);
  push(g, speed);
  push(g, speed);
  CALL(0xd4d3, find_rope(g, y, speed));
  R(UPLOAD1 + x) = Z(1);
  R(UPLOAD1 + 1 + x) = Z(0);
  R(UPLOAD1 + 2 + x) = 2;
  if (table(g, OBJ_Y_SPEED + ENEMY, y) & 0x80) {
    T(13);
    R(UPLOAD1 + 3 + x) = 0x24;
    R(UPLOAD1 + 4 + x) = 0x24;
  } else {
    T(17);
    R(UPLOAD1 + 3 + x) = 0xa2;
    R(UPLOAD1 + 4 + x) = 0xa3;
  }
  T(47);
  y = table(g, ENEMY_STATE, y);
  (void)pop(g);
  CALL(0xd506, find_rope(g, y, (u8)~speed));
  R(UPLOAD1 + 5 + x) = Z(1);
  R(UPLOAD1 + 6 + x) = Z(0);
  R(UPLOAD1 + 7 + x) = 2;
  (void)pop(g);
  if (speed & 0x80) {
    T(17);
    R(UPLOAD1 + 8 + x) = 0xa2;
    R(UPLOAD1 + 9 + x) = 0xa3;
  } else {
    T(13);
    R(UPLOAD1 + 8 + x) = 0x24;
    R(UPLOAD1 + 9 + x) = 0x24;
  }
  T(28);
  R(UPLOAD1 + 10 + x) = 0;
  R(UPLOAD1_AT) += 10;
}
static void balance_moves(GAME, u8 x) {
  T(8);
  if (Z(OBJ_Y_PAGE + ENEMY + x) == 3) return T(3), erase_enemy(g, x);
  T(7);
  u8 y = Z(ENEMY_STATE + x);
  if (y & 0x80) return T(6);
  T(16);
  u8 on = table(g, PLATFORM_TOUCHED, x);
  Z(0) = on;
  if (Z(OBJ_DIRECTION + ENEMY + x)) { /* both fall */
    T(35);
    push(g, y);
    CALL(0xd5bd, falling_platform_moves(g, x));
    x = pop(g);
    CALL(0xd5c2, falling_platform_moves(g, x));
    RELOAD(x);
    on = table(g, PLATFORM_TOUCHED, x);
    if (on & 0x80) {
      T(1);
    } else {
      T(8);
      CALL(0xd5cd, carry_player(g, on));
    }
    T(9);
    return;
  }
  T(9);
  if (Z(OBJ_Y + ENEMY + x) <= 0x2d) {
    T(5);
    if (y == Z(0)) return T(4), start_fall(g, y);
    T(11);
    Z(OBJ_Y + ENEMY + x) = 0x2f;
    return stop_pair(g, x, y);
  }
  T(7);
  if (table(g, OBJ_Y + ENEMY, y) <= 0x2d) {
    T(5);
    if (x == Z(0)) return T(4), start_fall(g, y);
    T(12);
    R(OBJ_Y + ENEMY + y) = 0x2f;
    return stop_pair(g, x, y);
  }
  T(14);
  u8 before = Z(OBJ_Y + ENEMY + x);
  push(g, before);
  enum { DOWN, UP, STOP } way = UP;
  if (table(g, PLATFORM_TOUCHED, x) & 0x80) {
    T(19);
    int force = table(g, OBJ_Y_FORCE + ENEMY, x) + 5;
    Z(0) = (u8)force;
    u8 speed = Z(OBJ_Y_SPEED + ENEMY + x) + (force >> 8);
    if (speed & 0x80) {
      T(1);
      way = DOWN;
    } else {
      T(2);
      if (speed) {
        T(1);
      } else {
        T(7);
        if (Z(0) < 0x0b) T(1), way = STOP;
        else T(3);
      }
    }
  } else {
    T(6);
    if (R(PLATFORM_TOUCHED + x) == Z(OBJECT)) T(1), way = DOWN;
  }
  if (way == UP) {
    T(9);
    CALL(0xd498, platform_moves(g, x, true));
  } else if (way == STOP) {
    T(9);
    CALL(0xd49e, stop_pair(g, x, y));
  } else {
    T(6);
    CALL(0xd4a4, platform_moves(g, x, false));
  }
  T(31);
  y = Z(ENEMY_STATE + x);
  u8 from = pop(g) - Z(OBJ_Y + ENEMY + x);
  R(OBJ_Y + ENEMY + y) = from + table(g, OBJ_Y + ENEMY, y);
  on = table(g, PLATFORM_TOUCHED, x);
  if (on & 0x80) {
    T(1);
  } else {
    T(8);
    CALL(0xd4ba, carry_player(g, on));
  }
  draw_ropes(g);
}

/* ---- the others ---- */

static void carry_if_touched(GAME, u8 x) {
  T(6);
  if (table(g, PLATFORM_TOUCHED, x) & 0x80) return T(7);
  T(12);
  CALL(0xd603, carry_player(g, x));
}
static void up_platform_moves(GAME, u8 x) {
  T(10);
  if (Z(OBJ_Y_SPEED + ENEMY + x) | table(g, OBJ_Y_FORCE + ENEMY, x)) {
    T(1);
  } else {
    T(15);
    R(ENEMY_VAR_4 + x) = 0;
    if (Z(OBJ_Y + ENEMY + x) < table(g, ENEMY_VAR_3, x)) {
      T(7);
      if (Z(FRAME) & 7) T(1);
      else Z(OBJ_Y + ENEMY + x)++, T(6);
      T(3);
      return carry_if_touched(g, x);
    }
    T(1);
  }
  T(10);
  if (Z(OBJ_Y + ENEMY + x) >= Z(ENEMY_VAR_1 + x)) {
    T(9);
    CALL(0xd5f5, platform_moves(g, x, true));
  } else {
    T(7);
    CALL(0xd5fb, platform_moves(g, x, false));
  }
  carry_if_touched(g, x);
}
static void lift_moves(GAME, u8 x) {
  T(6);
  if (R(TIMERS_HELD)) return T(7);
  T(33);
  int fraction = table(g, OBJ_Y_FRACTION + ENEMY, x) + table(g, OBJ_Y_FORCE + ENEMY, x);
  R(OBJ_Y_FRACTION + ENEMY + x) = (u8)fraction;
  Z(OBJ_Y + ENEMY + x) += Z(OBJ_Y_SPEED + ENEMY + x) + (fraction >> 8);
}
static void move_large_platform(GAME, u8 x) {
  T(14);
  u8 moved;
  switch (jump_index(g, 0xc987, (u8)(Z(ENEMY_KIND + x) - 0x24))) {
  case 0: return balance_moves(g, x);
  case 1: return up_platform_moves(g, x);
  case 2: case 3:
    T(9);
    CALL(0xd64f, lift_moves(g, x));
    return carry_if_touched(g, x);
  case 4:
    T(20);
    CALL(0xd609, swing_x(g, x, 0x0e));
    CALL(0xd60c, move_swinging(g, x));
    if (table(g, PLATFORM_TOUCHED, x) & 0x80) return T(7);
    return carry_player_x(g, x);
  case 5:
    T(6);
    if (table(g, PLATFORM_TOUCHED, x) & 0x80) return T(7);
    T(18);
    CALL(0xd636, drop_platform_moves(g, x));
    CALL(0xd639, carry_player(g, x));
    return;
  case 6:
    T(15);
    CALL(0xd63d, moved = move_enemy_x(g, x));
    Z(0) = moved;
    if (table(g, PLATFORM_TOUCHED, x) & 0x80) return T(7);
    T(18);
    Z(OBJ_X_SPEED + ENEMY + x) = 0x10;
    CALL(0xd64b, carry_player_x(g, x));
    return;
  default: LEAVE();
  }
}

/* ---- standing on them ---- */

static void touch_platform(GAME, u8 x, u8 box) {
  T(14);
  if ((u8)(table(g, OBJ_BOX + 3, box) - R(OBJ_BOX + 1)) >= 4) {
    T(1);
  } else {
    T(5);
    if (Z(OBJ_Y_SPEED) & 0x80) Z(OBJ_Y_SPEED) = 1, T(5);
    else T(1);
  }
  T(14);
  if ((u8)(R(OBJ_BOX + 3) - table(g, OBJ_BOX + 1, box)) >= 6) {
    T(1);
  } else {
    T(5);
    if (!(Z(OBJ_Y_SPEED) & 0x80)) {
      T(11);
      u8 which = Z(0), kind = Z(ENEMY_KIND + x);
      if (kind == 0x2b) {
        T(1);
      } else {
        T(4);
        if (kind == 0x2c) T(1);
        else which = x, T(2);
      }
      T(19);
      R(PLATFORM_TOUCHED + Z(OBJECT)) = which;
      Z(PLAYER_STATE) = 0;
      return;
    }
    T(1);
  }
  T(19);
  Z(0) = 1;
  bool side = (u8)(R(OBJ_BOX + 2) - table(g, OBJ_BOX, box)) < 8;
  if (side) {
    T(1);
  } else {
    T(19);
    Z(0)++;
    side = (u8)(table(g, OBJ_BOX + 2, box) - R(OBJ_BOX) - 1) < 9;
    if (!side) T(1);
  }
  if (side) {
    T(6);
    CALL(0xdc11, stop_player(g));
  }
  T(9);
}
static void check_large_platform(GAME, u8 x) {
  T(8);
  bool away;
  CALL(0xdb5f, away = player_away(g));
  if (UNLIKELY(away)) {
    T(1);
  } else {
    T(34);
    u8 box;
    CALL(0xdb65, box = enemy_box(g, x));
    Z(0) = Z(OBJ_Y + ENEMY + x);
    push(g, x);
    bool meet;
    CALL(0xdb6e, meet = meets_player(g, box));
    (void)pop(g);
    if (meet) {
      T(6);
      CALL(0xdb75, touch_platform(g, x, box));
    } else {
      T(1);
    }
  }
  T(9);
}
static void player_meets_large(GAME, u8 x) {
  T(13);
  R(PLATFORM_TOUCHED + x) = 0xff;
  if (R(TIMERS_HELD)) return T(10);
  T(6);
  if (UNLIKELY(Z(ENEMY_STATE + x) & 0x80)) return T(10);
  T(8);
  if (UNLIKELY(Z(ENEMY_KIND + x) == 0x24)) {
    T(12);
    CALL(0xdb5c, check_large_platform(g, Z(ENEMY_STATE + x)));
    RELOAD(x);
  } else {
    T(1);
  }
  check_large_platform(g, x);
}
static void player_meets_small(GAME, u8 x) {
  T(6);
  if (R(TIMERS_HELD)) return T(10);
  T(13);
  R(PLATFORM_TOUCHED + x) = 0;
  bool away;
  CALL(0xdb83, away = player_away(g));
  if (away) return T(10);
  T(5);
  Z(0) = 2;
  do {
    T(13);
    u8 box;
    CALL(0xdb8e, (T(3), box = enemy_box(g, Z(OBJECT))));
    if (R(ENEMY_OFFSCREEN) & 2) {
      T(10);
      return;
    }
    T(8);
    if (table(g, OBJ_BOX + 1, box) < 0x20) {
      T(1);
    } else {
      T(8);
      bool meet;
      CALL(0xdb9c, meet = meets_player(g, box));
      if (meet) {
        T(4);
        return touch_platform(g, Z(OBJECT), box);
      }
    }
    T(34);
    R(OBJ_BOX + 1 + box) = table(g, OBJ_BOX + 1, box) + 0x80;
    R(OBJ_BOX + 3 + box) = table(g, OBJ_BOX + 3, box) + 0x80;
  } while (--Z(0));
  T(-1);
  T(9);
}

static void run_large_platform(GAME, u8 x) {
  T(30);
  CALL(0xc965, enemy_outside(g, x));
  CALL(0xc968, locate_enemy(g, x));
  CALL(0xc96b, find_large_box(g, x));
  CALL(0xc96e, player_meets_large(g, x));
  if (R(TIMERS_HELD)) {
    T(1);
  } else {
    T(6);
    CALL(0xc976, move_large_platform(g, x));
  }
  T(15);
  CALL(0xc979, locate_enemy(g, x));
  CALL(0xc97c, draw_large_platform(g, x));
  drop_if_outside(g, x);
}
static void run_small_platform(GAME, u8 x) {
  T(45);
  CALL(0xc94d, enemy_outside(g, x));
  CALL(0xc950, locate_enemy(g, x));
  CALL(0xc953, find_small_box(g, x));
  CALL(0xc956, player_meets_small(g, x));
  CALL(0xc959, locate_enemy(g, x));
  CALL(0xc95c, draw_small_platform(g, x));
  call_push(g, 0xc961);
  T(9);
  CALL(0xd655, lift_moves(g, x));
  T(6);
  u8 on = table(g, PLATFORM_TOUCHED, x);
  if (on) {
    T(12);
    CALL(0xd676, carry_player_small(g, x, on));
  } else {
    T(7);
  }
  call_pop(g);
  drop_if_outside(g, x);
}
