/* Bowser, his flames and bridge, and what ends a level: fireworks and the
   flag on the castle. */

static void bowser_half(GAME, u8 x) {
  T(18);
  R(BOWSER_HALF)++;
  CALL(0xd1bf, show_enemy(g, x));
  if (Z(ENEMY_STATE + x)) return T(7);
  T(16);
  R(OBJ_BOX_KIND + ENEMY + x) = 0x0a;
  CALL(0xd1cb, find_enemy_box(g, x));
  player_meets_enemy(g, x);
}
static void show_bowser(GAME, u8 x) {
  T(16);
  CALL(0xd17b, bowser_half(g, x));
  u8 behind = 0x10;
  if (Z(OBJ_DIRECTION + ENEMY + x) & 1) behind = 0xf0, T(2);
  else T(1);
  T(94);
  u8 y = R(DUPLICATE_OF);
  R(OBJ_X + ENEMY + y) = Z(OBJ_X + ENEMY + x) + behind;
  R(OBJ_Y + ENEMY + y) = Z(OBJ_Y + ENEMY + x) + 8;
  R(ENEMY_STATE + y) = Z(ENEMY_STATE + x);
  R(OBJ_DIRECTION + ENEMY + y) = Z(OBJ_DIRECTION + ENEMY + x);
  push(g, Z(OBJECT));
  x = R(DUPLICATE_OF);
  Z(OBJECT) = x;
  Z(ENEMY_KIND + x) = BOWSER;
  CALL(0xd1af, bowser_half(g, x));
  Z(OBJECT) = pop(g);
  R(BOWSER_HALF) = 0;
}
static void bowser_falls(GAME, u8 x) {
  T(9);
  CALL(0xd00f, enemy_sinks(g, x));
  show_bowser(g, x);
}

static void collapse_bridge(GAME) {
  T(12);
  u8 x = R(BOWSER_FRONT);
  if (Z(ENEMY_KIND + x) != BOWSER) {
    T(2);
    goto gone;
  }
  T(9);
  Z(OBJECT) = x;
  if (Z(ENEMY_STATE + x)) {
    T(4);
    if (!(Z(ENEMY_STATE + x) & 0x40)) {
      T(2);
      goto gone;
    }
    T(8);
    if (Z(OBJ_Y + ENEMY + x) < 0xe0) return T(1), bowser_falls(g, x);
    goto gone;
  }
  T(10);
  if (--R(BOWSER_FEET)) {
    T(1);
  } else {
    T(79);
    R(BOWSER_FEET) = 4;
    R(BOWSER_BODY) ^= 1;
    Z(5) = 0x22;
    Z(4) = table(g, 0xcfdd, R(BRIDGE_STEP));
    u8 at = R(UPLOAD1_AT) + 1;
    CALL(0xd039, upload_tiles(g, 0x0c, at));
    x = Z(OBJECT);
    CALL(0xd03e, (T(21), R(UPLOAD1_AT) = at + 9));
    Z(SQUARE2_SOUND) = S2_BLAST;
    Z(NOISE_SOUND) = N_BRICK;
    if (++R(BRIDGE_STEP) == 15) {
      T(17);
      CALL(0xd053, stop_enemy_y(g, x));
      Z(ENEMY_STATE + x) = 0x40;
      Z(SQUARE2_SOUND) = S2_BOWSER_FALL;
    } else {
      T(1);
    }
  }
  T(3);
  return show_bowser(g, x);
gone:
  T(14);
  Z(EVENT_MUSIC) = 0x80;
  R(MODE_TASK)++;
  erase_enemies(g);
}

static void run_bowser(GAME, u8 x) {
  T(8);
  if (Z(ENEMY_STATE + x) & 0x20) {
    T(8);
    if (Z(OBJ_Y + ENEMY + x) < 0xe0) return T(1), bowser_falls(g, x);
    return erase_enemies(g);
  }
  T(13);
  R(FRENZY) = 0;
  if (R(TIMERS_HELD)) {
    T(6);
    goto fire;
  }
  T(7);
  if (R(BOWSER_BODY) & 0x80) {
    T(3);
    goto hammers;
  }
  T(9);
  if (--R(BOWSER_FEET)) T(1);
  else R(BOWSER_FEET) = 0x20, R(BOWSER_BODY) ^= 1, T(16);
  T(7);
  if (Z(FRAME) & 0xf) T(1);
  else Z(OBJ_DIRECTION + ENEMY + x) = 2, T(6);
  T(6);
  if (!table(g, ENEMY_TIMER, x)) {
    T(1);
  } else {
    T(8);
    int distance;
    CALL(0xd0b5, distance = distance_from_player(g, x));
    if (!(distance >> 8 & 0x80)) {
      T(1);
    } else {
      T(31);
      Z(OBJ_DIRECTION + ENEMY + x) = 1;
      R(BOWSER_SPEED) = 2;
      R(ENEMY_TIMER + x) = 0x20;
      R(FLAME_TIMER) = 0x20;
      if (Z(OBJ_X + ENEMY + x) >= 0xc8) {
        T(2);
        goto hammers;
      }
    }
  }
  T(7);
  if (Z(FRAME) & 3) {
    T(2);
    goto hammers;
  }
  T(10);
  if (Z(OBJ_X + ENEMY + x) == R(BOWSER_START_X)) R(SWIM_RANGE) = table(g, 0xd061, table(g, RANDOM, x) & 3), T(16);
  else T(1);
  T(22);
  Z(OBJ_X + ENEMY + x) += R(BOWSER_SPEED);
  if (Z(OBJ_DIRECTION + ENEMY + x) == 1) {
    T(2);
    goto hammers;
  }
  T(10);
  u8 off = Z(OBJ_X + ENEMY + x) - R(BOWSER_START_X), speed = 0xff;
  if (off & 0x80) off = -off, speed = 1, T(8);
  else T(1);
  T(6);
  if (off >= R(SWIM_RANGE)) R(BOWSER_SPEED) = speed, T(4);
  else T(1);
hammers:
  T(6);
  u8 time = table(g, ENEMY_TIMER, x);
  if (!time) {
    T(14);
    CALL(0xd114, enemy_sinks(g, x));
    if (R(WORLD) < 5) {
      T(1);
    } else {
      T(7);
      if (Z(FRAME) & 3) {
        T(1);
      } else {
        T(6);
        CALL(0xd124, take_hammer(g));
      }
    }
    T(8);
    if (Z(OBJ_Y + ENEMY + x) < 0x80) T(1);
    else R(ENEMY_TIMER + x) = table(g, 0xd061, table(g, RANDOM, x) & 3), T(20);
  } else {
    T(5);
    if (time != 1) {
      T(1);
    } else {
      T(18);
      Z(OBJ_Y + ENEMY + x)--;
      CALL(0xd142, stop_enemy_y(g, x));
      Z(OBJ_Y_SPEED + ENEMY + x) = 0xfe;
    }
  }
fire:
  for (;;) {
    T(8);
    if (R(WORLD) == 7) {
      T(1);
    } else {
      T(4);
      if (R(WORLD) >= 5) {
        T(1);
        break;
      }
    }
    T(6);
    if (R(FLAME_TIMER)) {
      T(1);
      break;
    }
    T(18);
    R(FLAME_TIMER) = 0x20;
    R(BOWSER_BODY) ^= 0x80;
    if (R(BOWSER_BODY) & 0x80) {
      T(1);
      continue;
    }
    T(12);
    u8 next;
    CALL(0xd168, next = next_flame_time(g));
    if (R(HARD)) next -= 0x10, T(4);
    else T(1);
    T(10);
    R(FLAME_TIMER) = next;
    R(FRENZY) = BOWSER_FLAME;
    break;
  }
  show_bowser(g, x);
}

/* A flame: moves and is drawn. */
static void flame_moves(GAME, u8 x) {
  T(6);
  if (R(TIMERS_HELD)) {
    T(2);
  } else {
    T(8);
    Z(0) = 0x40;
    if (R(HARD)) Z(0) = 0x60, T(2);
    else T(1);
    T(51);
    int fraction = table(g, OBJ_X_FRACTION + ENEMY, x) - Z(0);
    R(OBJ_X_FRACTION + ENEMY + x) = (u8)fraction;
    int left = Z(OBJ_X + ENEMY + x) - 1 - (fraction < 0);
    Z(OBJ_X + ENEMY + x) = (u8)left;
    Z(OBJ_PAGE + ENEMY + x) -= left < 0;
    u8 row = table(g, ENEMY_VAR_4, x);
    if (Z(OBJ_Y + ENEMY + x) == table(g, 0xc59d, row)) T(1);
    else Z(OBJ_Y + ENEMY + x) += table(g, OBJ_Y_FORCE + ENEMY, x), T(10);
  }
  T(12);
  CALL(0xd220, locate_enemy(g, x));
  if (Z(ENEMY_STATE + x)) return T(8);
  T(14);
  Z(0) = 0x51;
  u8 look = 2;
  if (Z(FRAME) & 2) look = 0x82, T(2);
  else T(1);
  T(9);
  Z(1) = look;
  u8 at = table(g, ENEMY_SPRITES_AT, x);
  for (int i = 0; i < 3; i++, at += 4) {
    T(62);
    R(SPRITE_Y + at) = R(ENEMY_SCREEN_Y);
    R(SPRITE_TILE + at) = Z(0)++;
    R(SPRITE_LOOK + at) = Z(1);
    R(SPRITE_X + at) = R(ENEMY_SCREEN_X);
    R(ENEMY_SCREEN_X) += 8;
  }
  T(-1);
  T(24);
  x = Z(OBJECT);
  CALL(0xd265, enemy_outside(g, x));
  at = table(g, ENEMY_SPRITES_AT, x);
  u8 bits = R(ENEMY_OFFSCREEN);
  push(g, bits >> 1);
  if (bits & 1) R(SPRITE_Y + 12 + at) = 0xf8, T(7);
  else T(1);
  T(11);
  (void)pop(g);
  push(g, bits >> 2);
  if (bits & 2) R(SPRITE_Y + 8 + at) = 0xf8, T(7);
  else T(1);
  T(11);
  (void)pop(g);
  push(g, bits >> 3);
  if (bits & 4) R(SPRITE_Y + 4 + at) = 0xf8, T(7);
  else T(1);
  T(8);
  (void)pop(g);
  if (!(bits & 8)) return T(7);
  T(13);
  R(SPRITE_Y + at) = 0xf8;
}

/* ---- the end of a level ---- */

static void end_points(GAME) {
  T(8);
  u8 y = 0x0b;
  if (R(PLAYER_NUMBER)) y = 0x11, T(2);
  else T(1);
  T(23);
  CALL(0xd33f, add_digits(g, y));
  update_number(g, (u8)(R(PLAYER_NUMBER) << 4) | 4);
}
static void run_firework(GAME, u8 x) {
  T(8);
  if (--Z(ENEMY_VAR_2 + x)) {
    T(1);
  } else {
    T(20);
    Z(ENEMY_VAR_2 + x) = 8;
    if (++Z(ENEMY_VAR_1 + x) >= 3) {
      T(21);
      Z(ENEMY_ACTIVE + x) = 0;
      Z(SQUARE2_SOUND) = S2_BLAST;
      R(DIGIT_CHANGE + 4) = 5;
      return end_points(g);
    }
  }
  T(42);
  CALL(0xd2a5, locate_enemy(g, x));
  R(FIREBALL_SCREEN_Y) = R(ENEMY_SCREEN_Y);
  R(FIREBALL_SCREEN_X) = R(ENEMY_SCREEN_X);
  u8 at = table(g, ENEMY_SPRITES_AT, x);
  CALL(0xd2b9, draw_explosion(g, Z(ENEMY_VAR_1 + x), at));
}

static void draw_star_flag(GAME, u8 x) {
  T(12);
  CALL(0xd365, locate_enemy(g, x));
  u8 at = table(g, ENEMY_SPRITES_AT, x);
  for (int i = 3; i >= 0; i--, at += 4) {
    T(59);
    R(SPRITE_Y + at) = R(ENEMY_SCREEN_Y) + table(g, 0xd2cd, (u8)i);
    R(SPRITE_TILE + at) = table(g, 0xd2d5, (u8)i);
    R(SPRITE_LOOK + at) = 0x22;
    R(SPRITE_X + at) = R(ENEMY_SCREEN_X) + table(g, 0xd2d1, (u8)i);
  }
  T(-1);
  T(9);
}
static void next_flag_task(GAME) {
  T(12);
  R(FLAG_TASK)++;
}
static void run_star_flag(GAME, u8 x) {
  T(14);
  R(FRENZY) = 0;
  u8 task = R(FLAG_TASK);
  if (task >= 5) return T(8);
  T(6);
  switch (jump_table(g, 0xd2e5, task)) {
  case 0xd311: return T(6);
  case 0xd2f2: {
    T(10);
    u8 digit = R(CLOCK + 2), count = digit, state = 5;
    if (digit == 1) {
      T(2);
    } else {
      T(6);
      state = 3;
      if (digit == 3) {
        T(1);
      } else {
        T(6);
        state = 0;
        if (digit == 6) T(1);
        else count = 0xff, T(2);
      }
    }
    T(8);
    R(FIREWORKS) = count;
    Z(ENEMY_STATE + x) = state;
    return next_flag_task(g);
  }
  case 0xd312:
    T(14);
    if (!(R(CLOCK) | R(CLOCK + 1) | R(CLOCK + 2))) return T(1), next_flag_task(g);
    T(7);
    if (Z(FRAME) & 4) Z(SQUARE2_SOUND) = S2_TIMER_TICK, T(5);
    else T(1);
    T(20);
    R(DIGIT_CHANGE + 5) = 0xff;
    CALL(0xd32e, add_digits(g, 0x23));
    R(DIGIT_CHANGE + 5) = 5;
    return end_points(g);
  case 0xd34e:
    T(8);
    if (Z(OBJ_Y + ENEMY + x) >= 0x72) {
      T(9);
      Z(OBJ_Y + ENEMY + x)--;
      return draw_star_flag(g, x);
    }
    T(7);
    if (!R(FIREWORKS)) {
      T(1);
    } else {
      T(2);
      if (!(R(FIREWORKS) & 0x80)) {
        T(6);
        R(FRENZY) = FIREWORK;
        return draw_star_flag(g, x);
      }
      T(1);
    }
    T(25);
    CALL(0xd396, draw_star_flag(g, x));
    R(ENEMY_SLOW_TIMER + x) = 6;
    R(FLAG_TASK)++;
    return;
  case 0xd3a2:
    T(12);
    CALL(0xd3a2, draw_star_flag(g, x));
    if (table(g, ENEMY_SLOW_TIMER, x)) return T(7);
    T(6);
    if (R(EVENT_MUSIC_PLAYING)) return T(6);
    T(13);
    R(FLAG_TASK)++;
    return;
  default: LEAVE();
  }
}
