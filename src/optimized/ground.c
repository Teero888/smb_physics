/* The blocks of the level: what the player, enemies and fireballs do there. */

/* The block at one of the points around an object. Leaves the row in (2), the
   column's address in (6), and in (4) how far into the block the point is,
   down or across. */
static u8 block_at(GAME, u8 across, u8 object, u8 point) {
  if (UNLIKELY(point > 0x1b)) return LEAVE(), 0;
  unsigned left = Z(OBJ_X + object) + ROM(0xe3b0 + point), page = (Z(OBJ_PAGE + object) + (left >> 8)) & 1;
  u8 column = (u8)(page << 4 | (left & 0xff) >> 4), low = (u8)((column & 0xf) + ROM(0x9bdd + page));
  u8 row = ((Z(OBJ_Y + object) + ROM(0xe3cc + point)) & 0xf0) - 0x20;
  unsigned from = (unsigned)ROM(0x9bdf + page) << 8 | low;
  w->ram[0x100 + sp] = across;
  put_return(w, sp - 1, 0xe40a);
  w->ram[0xfd + sp] = column;
  Z(5) = (u8)left;
  Z(7) = (u8)(from >> 8);
  Z(6) = low;
  Z(2) = row;
  u8 block = R(from + row);
  Z(3) = block;
  Z(4) = Z((across ? OBJ_X : OBJ_Y) + object) & 0xf;
  T(87 + 41 + 14 + 7 - 2 * !!across + ((low + row) >> 8));
  return block;
}
static u8 block_above(GAME, u8 point) {
  T(8); /* skips an instruction by making it an operand */
  return block_at(g, 0, PLAYER, point);
}
static u8 block_below(GAME, u8 point) {
  T(2);
  return block_above(g, point);
}
static u8 block_beside(GAME, u8 point) {
  T(4);
  return block_at(g, 1, PLAYER, point);
}
static u8 block_near_enemy(GAME, u8 across, u8 x, u8 point) {
  T(35);
  u8 block;
  CALL(0xe3a5, block = block_at(g, across, x + 1, point));
  return block;
}
static u8 block_near_fireball(GAME, u8 x) {
  T(29);
  u8 block;
  CALL(0xe3a5, block = block_at(g, 0, x + FIREBALL, 0x1a));
  return block;
}

/* ---- kinds of blocks ---- */

static bool at_least(GAME, u8 block, u16 kinds) {
  T(20);
  return block >= table(g, kinds, block >> 6);
}
static bool is_solid(GAME, u8 block) {
  T(16);
  bool is;
  CALL(0xdf8f, is = at_least(g, block, 0xdf8b));
  return is;
}
static bool is_climbable(GAME, u8 block) {
  T(16);
  bool is;
  CALL(0xdf9a, is = at_least(g, block, 0xdf96));
  return is;
}
static bool is_coin(GAME, u8 block) {
  T(4);
  if (UNLIKELY(block == 0xc2)) {
    T(1);
  } else {
    T(4);
    if (LIKELY(block != 0xc3)) return T(8), false;
    T(1);
  }
  T(11);
  Z(SQUARE2_SOUND) = S2_COIN;
  return true;
}
static bool is_hidden(GAME, u8 block) {
  T(4);
  if (UNLIKELY(block == 0x5f)) return T(7), true;
  T(8);
  return block == 0x60;
}
static bool is_spring(GAME, u8 block) {
  T(4);
  if (UNLIKELY(block == 0x67)) {
    T(1);
  } else {
    T(6);
    if (LIKELY(block != 0x68)) return T(7), false;
  }
  T(8);
  return true;
}
static bool is_passable(GAME, u8 block) {
  T(4);
  if (UNLIKELY(block == 0x26)) return T(7), true;
  T(4);
  if (UNLIKELY(block == 0xc2)) return T(7), true;
  T(4);
  if (UNLIKELY(block == 0xc3)) return T(7), true;
  T(4);
  if (UNLIKELY(block == 0x5f)) return T(7), true;
  T(8);
  return block == 0x60;
}

/* ---- the player ---- */

/* Stops at a wall on the side (0): 1 right, else left. */
static void stop_player(GAME) {
  T(12);
  u8 speed = Z(OBJ_X_SPEED), side;
  s8 by;
  if (Z(0) == 1) {
    T(6);
    side = 1;
    if (speed & 0x80) {
      T(1);
      goto done;
    }
    T(5);
    by = -1;
  } else {
    T(7);
    side = 2;
    if (LIKELY(!((u8)(speed - 1) & 0x80))) {
      T(1);
      goto done;
    }
    T(2);
    by = 1;
  }
  T(15);
  R(SIDE_TIMER) = 0x10;
  Z(OBJ_X_SPEED) = 0;
  if (by < 0) T(2);
  else T(1);
  T(20);
  Z(0) = by < 0 ? 0xff : 0;
  int left = Z(OBJ_X) + (u8)by;
  Z(OBJ_X) = (u8)left;
  Z(OBJ_PAGE) += Z(0) + (left >> 8);
done:
  T(18);
  R(OBJ_COLLISION) &= ~side;
}
static void take_block(GAME) {
  T(14);
  store(g, 6, Z(2), 0);
  remove_block(g);
}
static void take_coin(GAME) {
  T(15);
  CALL(0xde05, take_block(g));
  R(COINS_TO_1UP)++;
  add_coin(g);
}
static void take_axe(GAME) {
  T(17);
  R(MODE_TASK) = 0;
  R(MODE) = 2;
  Z(OBJ_X_SPEED) = 0x18;
  take_block(g);
}
static void grab(GAME, u8 block) {
  T(7);
  if (Z(4) < 6) return T(7);
  T(4);
  if (Z(4) >= 0x0a) return T(6);
  T(5);
  bool pole = block == 0x24;
  if (pole) {
    T(1);
  } else {
    T(4);
    pole = block == 0x25;
    if (!pole) T(1);
  }
  if (pole) {
    T(7);
    if (Z(PLAYER_TASK) == 5) {
      T(1);
    } else {
      T(18);
      Z(PLAYER_FACING) = 1;
      R(SCROLL_LOCK)++;
      if (Z(PLAYER_TASK) == 4) {
        T(1);
      } else {
        T(28);
        CALL(0xde56, remove_enemies(g, CANNON_BULLET));
        Z(EVENT_MUSIC) = 0x80;
        R(FLAGPOLE_SOUND) = S1_FLAGPOLE;
        R(FLAGPOLE_Y) = Z(OBJ_Y);
        u8 score = 4;
        for (;;) {
          T(6);
          if (Z(OBJ_Y) >= table(g, 0xde29, score)) {
            T(1);
            break;
          }
          T(4);
          if (!--score) break;
          T(1);
        }
        T(4);
        R(FLAG_SCORE) = score;
      }
      T(8);
      Z(PLAYER_TASK) = 4;
    }
  } else {
    T(4);
    if (block != 0x26) {
      T(1);
    } else {
      T(7);
      if (Z(OBJ_Y) >= 0x20) T(1);
      else Z(PLAYER_TASK) = 1, T(5);
    }
  }
  T(27);
  Z(PLAYER_STATE) = 3;
  Z(OBJ_X_SPEED) = 0;
  R(PLAYER_X_FORCE) = 0;
  if ((u8)(Z(OBJ_X) - R(LEFT_X)) < 0x10) Z(PLAYER_FACING) = 2, T(5);
  else T(1);
  T(28);
  u8 y = Z(PLAYER_FACING);
  Z(OBJ_X) = (u8)(Z(6) << 4) + table(g, 0xde24, y);
  if (Z(6)) return T(7);
  T(19);
  Z(OBJ_PAGE) = R(RIGHT_PAGE) + table(g, 0xde26, y);
}
static void land_on_spring(GAME, u8 block) {
  T(8);
  bool spring;
  CALL(0xdec4, spring = is_spring(g, block));
  if (LIKELY(!spring)) return T(7);
  T(30);
  R(GRAVITY) = 0x70;
  R(SPRING_FORCE) = 0xf9;
  R(SPRING_TIMER) = 3;
  R(SPRING_STEP) = 1;
}
static void enter_pipe(GAME) {
  T(7);
  if (LIKELY(!(Z(UP_DOWN) & 4))) return T(8);
  T(7);
  if (LIKELY(Z(0) != 0x11)) return T(8);
  T(7);
  if (Z(1) != 0x10) return T(8);
  T(28);
  R(CHANGE_AREA_TIMER) = 0x30;
  Z(PLAYER_TASK) = 3;
  Z(SQUARE1_SOUND) = S1_PIPE;
  R(PLAYER_LOOK) = 0x20;
  if (!R(WARP_ZONE)) return T(7);
  T(15);
  u8 which = (R(WARP_ZONE) & 3) << 2;
  if (Z(OBJ_X) < 0x60) {
    T(1);
  } else {
    T(6);
    which++;
    if (Z(OBJ_X) < 0xa0) T(1);
    else which++, T(2);
  }
  T(63);
  u8 world = table(g, 0x87f2, which) - 1;
  R(WORLD) = world;
  R(AREA_POINTER) = table(g, 0x9cbc, table(g, 0x9cb4, world));
  Z(EVENT_MUSIC) = 0x80;
  R(ENTRANCE_PAGE) = 0;
  R(AREA_NUMBER) = 0;
  R(LEVEL_NUMBER) = 0;
  R(ENTRANCE_KIND) = 0;
  R(HIDDEN_1UP)++;
  R(NEW_TIME)++;
}
static void meet_wall(GAME, u8 block) {
  T(8);
  bool is;
  CALL(0xdd9c, is = is_hidden(g, block));
  if (UNLIKELY(is)) return T(8);
  T(8);
  CALL(0xdda1, is = is_climbable(g, block));
  if (UNLIKELY(is)) return T(3), grab(g, block);
  T(9);
  CALL(0xdda9, is = is_coin(g, block));
  if (UNLIKELY(is)) return T(2), take_coin(g);
  T(8);
  CALL(0xddae, is = is_spring(g, block));
  if (UNLIKELY(is)) {
    T(6);
    if (R(SPRING_STEP)) return T(8);
    T(3);
    goto stop;
  }
  T(8);
  if (Z(PLAYER_STATE)) {
    T(1);
    goto stop;
  }
  T(7);
  if (Z(PLAYER_FACING) != 1) {
    T(1);
    goto stop;
  }
  T(4);
  if (UNLIKELY(block == 0x6c)) {
    T(1);
  } else {
    T(4);
    if (block != 0x1f) {
      T(1);
      goto stop;
    }
  }
  T(6); /* a pipe to walk into */
  if (R(PLAYER_LOOK)) T(1);
  else Z(SQUARE1_SOUND) = S1_PIPE, T(5);
  T(13);
  R(PLAYER_LOOK) |= 0x20;
  if (!(Z(OBJ_X) & 0xf)) {
    T(1);
  } else {
    T(8);
    u8 y = 0;
    if (R(LEFT_PAGE)) y = 1, T(2);
    else T(1);
    T(8);
    R(CHANGE_AREA_TIMER) = table(g, 0xde03, y);
  }
  T(7);
  if (LIKELY(Z(PLAYER_TASK) == 7)) return T(8);
  T(4);
  if (Z(PLAYER_TASK) != 8) return T(8);
  T(11);
  Z(PLAYER_TASK) = 2;
  return;
stop:
  T(12);
  CALL(0xddff, stop_player(g));
}
static void meet_sides(GAME) {
  T(12);
  Z(0) = 2;
  u8 y = Z(0xeb) + 2;
  do {
    T(12);
    Z(0xeb) = ++y;
    u8 block;
    bool is;
    if (UNLIKELY(Z(OBJ_Y) < 0x20)) {
      T(1);
    } else {
      T(4);
      if (UNLIKELY(Z(OBJ_Y) >= 0xe4)) return T(7);
      T(8);
      CALL(0xdd73, block = block_beside(g, y));
      if (LIKELY(!block)) {
        T(1);
      } else {
        T(4);
        if (block == 0x1c) {
          T(1);
        } else {
          T(4);
          if (UNLIKELY(block == 0x6b)) {
            T(1);
          } else {
            T(8);
            CALL(0xdd80, is = is_climbable(g, block));
            if (!is) return T(1), meet_wall(g, block);
          }
        }
      }
    }
    T(12);
    y = Z(0xeb) + 1;
    if (UNLIKELY(Z(OBJ_Y) < 8)) return T(7);
    T(4);
    if (UNLIKELY(Z(OBJ_Y) >= 0xd0)) return T(7);
    T(8);
    CALL(0xdd92, block = block_beside(g, y));
    if (block) return T(1), meet_wall(g, block);
    T(8);
  } while (--Z(0));
  T(-1);
  T(6);
}
/* What is under the feet; false if the player has walked into it instead. */
static bool meet_ground(GAME, u8 block) {
  T(8);
  bool is;
  CALL(0xdd1d, is = is_climbable(g, block));
  if (UNLIKELY(is)) return T(1), true;
  T(5);
  if (UNLIKELY(Z(OBJ_Y_SPEED) & 0x80)) return T(1), true;
  T(4);
  if (UNLIKELY(block == 0xc5)) return T(3), take_axe(g), false;
  T(9);
  CALL(0xdd2d, is = is_hidden(g, block));
  if (UNLIKELY(is)) return T(1), true;
  T(6);
  if (R(SPRING_STEP)) {
    T(1);
  } else {
    T(7);
    if (UNLIKELY(Z(4) >= 5)) {
      T(9);
      Z(0) = Z(OBJ_DIRECTION);
      return stop_player(g), false;
    }
    T(34);
    CALL(0xdd44, land_on_spring(g, block));
    Z(OBJ_Y) &= 0xf0;
    CALL(0xdd4d, enter_pipe(g));
    Z(OBJ_Y_SPEED) = 0;
    R(OBJ_Y_FORCE) = 0;
    R(STOMP_CHAIN) = 0;
  }
  T(5);
  Z(PLAYER_STATE) = 0;
  return true;
}
/* True if there was a coin at the head. */
static bool meet_ceiling(GAME) {
  T(8);
  u8 block;
  CALL(0xdcc1, block = block_above(g, Z(0xeb)));
  if (!block) return T(1), false;
  T(8);
  bool is;
  CALL(0xdcc6, is = is_coin(g, block));
  if (UNLIKELY(is)) return T(2), true;
  T(5);
  if (LIKELY(!(Z(OBJ_Y_SPEED) & 0x80))) return T(1), false;
  T(7);
  if (Z(4) < 4) return T(1), false;
  T(8);
  CALL(0xdcd5, is = is_solid(g, block));
  if (is) {
    T(5);
    if (block == 0x26) T(1);
    else Z(SQUARE1_SOUND) = S1_BUMP, T(5);
  } else {
    T(6);
    if (!R(AREA_KIND)) {
      T(1);
    } else {
      T(6);
      if (!R(BUMP_TIMER)) {
        T(9);
        CALL(0xdce4, hit_block(g, block));
        return false;
      }
      T(1);
    }
  }
  T(5);
  Z(OBJ_Y_SPEED) = 1;
  return false;
}
static void player_meets_level(GAME) {
  T(6);
  if (R(COLLISION_OFF)) return T(7);
  T(7);
  if (Z(PLAYER_TASK) == 0x0b) return T(7);
  T(4);
  if (UNLIKELY(Z(PLAYER_TASK) < 4)) return T(7);
  T(8);
  if (R(SWIMMING)) {
    T(4);
    Z(PLAYER_STATE) = 1;
  } else {
    T(5);
    bool falls = !Z(PLAYER_STATE);
    if (falls) {
      T(1);
    } else {
      T(4);
      falls = Z(PLAYER_STATE) == 3;
      if (LIKELY(!falls)) T(1);
    }
    if (falls) Z(PLAYER_STATE) = 2, T(5);
  }
  T(7);
  if (UNLIKELY(Z(OBJ_Y_PAGE) != 1)) return T(7);
  T(13);
  R(OBJ_COLLISION) = 0xff;
  if (UNLIKELY(Z(OBJ_Y) >= 0xcf)) return T(6);
  T(9);
  u8 size = 2;
  if (R(CROUCHING)) {
    T(1);
  } else {
    T(6);
    if (R(PLAYER_SMALL)) {
      T(1);
    } else {
      T(8);
      size = 1;
      if (R(SWIMMING)) T(1);
      else size = 0, T(2);
    }
  }
  T(19);
  Z(0xeb) = table(g, 0xe3ad, size);
  u8 x = R(PLAYER_SMALL);
  if (R(CROUCHING)) x++, T(2);
  else T(1);
  T(9);
  bool coin = false;
  if (LIKELY(Z(OBJ_Y) >= table(g, 0xdc62, x))) coin = meet_ceiling(g);
  else T(1);
  if (UNLIKELY(coin)) goto coin;

  T(10);
  if (UNLIKELY(Z(OBJ_Y) >= 0xcf)) return T(2), meet_sides(g);
  T(14);
  u8 point = Z(0xeb), block, block2;
  CALL(0xdcfe, block = block_below(g, ++point));
  CALL(0xdd01, coin = is_coin(g, block));
  if (UNLIKELY(coin)) {
    T(1);
    goto coin;
  }
  T(21);
  push(g, block);
  CALL(0xdd07, block2 = block_below(g, ++point));
  Z(0) = block2;
  Z(1) = pop(g);
  if (block) {
    T(1);
  } else {
    T(5);
    block = block2;
    if (!block) return T(1), meet_sides(g);
    T(8);
    CALL(0xdd15, coin = is_coin(g, block));
    if (UNLIKELY(coin)) goto coin;
    T(1);
  }
  if (LIKELY(meet_ground(g, block))) meet_sides(g);
  return;
coin:
  T(3);
  take_coin(g);
}

/* ---- enemies ---- */

/* Turns it over; what has wings loses them. */
static void stun_enemy(GAME, u8 x) {
  T(32);
  Z(ENEMY_STATE + x) = (Z(ENEMY_STATE + x) & 0xf0) | 2;
  Z(OBJ_Y + ENEMY + x) -= 2;
  u8 speed = 0xff;
  if (Z(ENEMY_KIND + x) == BLOOPER) {
    T(3);
  } else {
    T(8);
    if (R(AREA_KIND)) speed = 0xfd, T(1);
    else T(2);
  }
  T(14);
  Z(OBJ_Y_SPEED + ENEMY + x) = speed;
  u8 direction = 1;
  int distance;
  CALL(0xe04e, distance = distance_from_player(g, x));
  if (distance >> 8 & 0x80) direction = 2, T(2);
  else T(1);
  T(8);
  if (Z(ENEMY_KIND + x) == CANNON_BULLET) {
    T(1);
  } else {
    T(4);
    if (Z(ENEMY_KIND + x) == BULLET_BILL) T(1);
    else Z(OBJ_DIRECTION + ENEMY + x) = direction, T(4);
  }
  T(16);
  Z(OBJ_X_SPEED + ENEMY + x) = table(g, 0xdfbf, direction - 1);
}
static void demote_enemy(GAME, u8 x, u8 kind) {
  T(4);
  if (kind < 9) return T(1), stun_enemy(g, x);
  T(4);
  if (kind >= 0x11) return T(1), stun_enemy(g, x);
  T(4);
  if (kind < 0x0a) {
    T(1);
  } else {
    T(4);
    if (kind < PIRANHA) return T(1), stun_enemy(g, x);
  }
  T(6);
  Z(ENEMY_KIND + x) = kind & 1;
  stun_enemy(g, x);
}

static u8 block_under(GAME, u8 x) {
  T(7);
  return block_near_enemy(g, 0, x, 0x15);
}
static void land_enemy(GAME, u8 x) {
  T(24);
  CALL(0xe14f, stop_enemy_y(g, x));
  Z(OBJ_Y + ENEMY + x) = (Z(OBJ_Y + ENEMY + x) & 0xf0) | 8;
}
static bool in_view_y(GAME, u8 x) {
  T(16);
  return (u8)(Z(OBJ_Y + ENEMY + x) + 0x3e) >= 0x44;
}
static void kill_above_block(GAME, u8 x) {
  T(18);
  CALL(0xe18e, defeat_enemy(g, x));
  Z(OBJ_Y_SPEED + ENEMY + x) = 0xfc;
}
static void bump_enemy(GAME, u8 x) {
  T(4);
  if (x == 5) {
    T(1);
  } else {
    T(8);
    if (Z(ENEMY_STATE + x) & 0x80) Z(SQUARE1_SOUND) = S1_BUMP, T(5);
    else T(1);
  }
  T(8);
  if (Z(ENEMY_KIND + x) == HAMMER_BRO) {
    T(10);
    Z(0) = 0;
    return hammer_bro_jumps(g, x, 0xfa);
  }
  T(4);
  reverse_enemy(g, x);
}
static void enemy_meets_wall(GAME, u8 x) {
  T(8);
  if (UNLIKELY(Z(OBJ_Y + ENEMY + x) < 0x20)) return T(7);
  T(7);
  Z(0xeb) = 2;
  for (u8 point = 0x16; point < 0x18; point++) {
    T(9);
    if (Z(0xeb) != Z(OBJ_DIRECTION + ENEMY + x)) {
      T(1);
    } else {
      T(10);
      u8 block;
      CALL(0xe112, block = block_near_enemy(g, 1, x, point));
      if (LIKELY(!block)) {
        T(1);
      } else {
        T(8);
        bool pass;
        CALL(0xe117, pass = is_passable(g, block));
        if (!pass) return T(1), bump_enemy(g, x);
      }
    }
    T(12);
    Z(0xeb)--;
  }
  T(-1);
  T(6);
}
/* Nothing under it, or it is in the air: red ones turn at the edge. */
static void enemy_at_edge(GAME, u8 x) {
  T(8);
  if (LIKELY(Z(ENEMY_KIND + x) != RED_KOOPA)) {
    T(1);
  } else {
    T(6);
    if (!Z(ENEMY_STATE + x)) return T(2), bump_enemy(g, x);
  }
  T(10);
  u8 state = Z(ENEMY_STATE + x);
  if (state & 0x80) state |= 0x40, T(9);
  else T(1), state = table(g, 0xdfb9, state), T(4);
  T(4);
  Z(ENEMY_STATE + x) = state;
  enemy_meets_wall(g, x);
}
static void enemy_lands(GAME, u8 x) {
  T(14);
  CALL(0xe0cd, land_enemy(g, x));
  if (Z(ENEMY_STATE + x) & 0x80) {
    T(17);
    Z(ENEMY_STATE + x) &= 0xbf;
    return;
  }
  T(12);
  Z(ENEMY_STATE + x) = 0;
}
static void enemy_on_block(GAME, u8 x) {
  T(11);
  if (UNLIKELY((u8)(Z(4) - 8) >= 5)) return T(1), enemy_at_edge(g, x);
  T(8);
  u8 state = Z(ENEMY_STATE + x);
  if (UNLIKELY(state & 0x40)) return T(1), enemy_lands(g, x);
  T(8);
  if (UNLIKELY(state & 0x80)) return T(3), enemy_meets_wall(g, x);
  T(7);
  if (!state) return T(4), enemy_meets_wall(g, x);
  T(4);
  if (UNLIKELY(state == 5)) {
    T(1);
  } else {
    T(4);
    if (LIKELY(state >= 3)) return T(7);
    T(8);
    if (state == 2) {
      T(10);
      u8 time = 0x10;
      if (Z(ENEMY_KIND + x) == SPINY) time = 0, T(2);
      else T(1);
      T(23);
      R(ENEMY_SLOW_TIMER + x) = time;
      Z(ENEMY_STATE + x) = 3;
      CALL(0xe0a1, land_enemy(g, x));
      return;
    }
    T(1);
  }
  T(8);
  u8 kind = Z(ENEMY_KIND + x);
  if (kind == GOOMBA) return T(1), enemy_lands(g, x);
  T(4);
  if (kind == SPINY) {
    T(19);
    Z(OBJ_DIRECTION + ENEMY + x) = 1;
    Z(OBJ_X_SPEED + ENEMY + x) = 8;
    if (!(Z(FRAME) & 7)) return T(1), enemy_lands(g, x);
  } else {
    T(1);
  }
  T(10);
  u8 direction = 1;
  int distance;
  CALL(0xe0bf, distance = distance_from_player(g, x));
  if (distance >> 8 & 0x80) direction = 2, T(2);
  else T(1);
  T(8);
  if (direction != Z(OBJ_DIRECTION + ENEMY + x)) {
    T(1);
  } else {
    T(6);
    CALL(0xe0ca, bump_enemy(g, x));
  }
  enemy_lands(g, x);
}
static void enemy_bounces(GAME, u8 x) {
  T(8);
  bool is;
  CALL(0xe163, is = in_view_y(g, x));
  if (UNLIKELY(!is)) {
    T(1);
    goto side;
  }
  T(12);
  if ((u8)(Z(OBJ_Y_SPEED + ENEMY + x) + 2) < 3) {
    T(1);
    goto side;
  }
  T(8);
  u8 block;
  CALL(0xe171, block = block_under(g, x));
  if (LIKELY(!block)) {
    T(1);
    goto side;
  }
  T(8);
  CALL(0xe176, is = is_passable(g, block));
  if (is) {
    T(1);
    goto side;
  }
  T(12);
  CALL(0xe17b, land_enemy(g, x));
  Z(OBJ_Y_SPEED + ENEMY + x) = 0xfd;
side:
  T(3);
  enemy_meets_wall(g, x);
}
static void hammer_bro_meets_level(GAME, u8 x) {
  T(8);
  u8 block;
  CALL(0xe185, block = block_under(g, x));
  if (!block) {
    T(1);
  } else {
    T(4);
    if (UNLIKELY(block == 0x23)) return kill_above_block(g, x);
    T(7);
    if (LIKELY(!table(g, ENEMY_TIMER, x))) {
      T(19);
      Z(ENEMY_STATE + x) &= 0x88;
      CALL(0xe1a1, land_enemy(g, x));
      return enemy_meets_wall(g, x);
    }
    T(1);
  }
  T(16);
  Z(ENEMY_STATE + x) |= 1;
}
static void enemy_meets_level(GAME, u8 x) {
  T(8);
  if (Z(ENEMY_STATE + x) & 0x20) return T(7);
  T(8);
  bool is;
  CALL(0xdfc7, is = in_view_y(g, x));
  if (!is) return T(7);
  T(8);
  u8 kind = Z(ENEMY_KIND + x);
  if (kind != SPINY) {
    T(1);
  } else {
    T(8);
    if (Z(OBJ_Y + ENEMY + x) < 0x25) return T(7);
  }
  T(4);
  if (UNLIKELY(kind == GREEN_PARATROOPA_JUMP)) return T(3), enemy_bounces(g, x);
  T(5);
  if (UNLIKELY(kind == HAMMER_BRO)) return T(3), hammer_bro_meets_level(g, x);
  T(5);
  if (kind == SPINY) {
    T(1);
  } else {
    T(4);
    if (UNLIKELY(kind == POWER_UP)) {
      T(1);
    } else {
      T(4);
      if (kind >= 7) return T(8);
    }
  }
  T(8);
  u8 block;
  CALL(0xdff2, block = block_under(g, x));
  if (!block) return T(3), enemy_at_edge(g, x);
  T(9);
  CALL(0xdffa, is = is_passable(g, block));
  if (UNLIKELY(is)) return T(4), enemy_at_edge(g, x);
  T(4);
  if (LIKELY(block != 0x23)) return T(1), enemy_on_block(g, x);
  T(19); /* the block is being bumped */
  store(g, 6, Z(2), 0);
  kind = Z(ENEMY_KIND + x);
  if (kind >= 0x15) return T(1), demote_enemy(g, x, kind);
  T(4);
  if (kind == GOOMBA) {
    T(6);
    CALL(0xe013, kill_above_block(g, x));
  } else {
    T(1);
  }
  T(8);
  CALL(0xe018, show_score(g, x, 1));
  demote_enemy(g, x, R(ENEMY_SCREEN_X)); /* not its kind: the score's place is what it looks at */
}

static void fireball_meets_level(GAME, u8 x) {
  T(8);
  if (UNLIKELY(Z(OBJ_Y + FIREBALL + x) < 0x18)) {
    T(1);
    goto clear;
  }
  T(8);
  u8 block;
  CALL(0xe1ce, block = block_near_fireball(g, x));
  if (!block) {
    T(1);
    goto clear;
  }
  T(8);
  bool pass;
  CALL(0xe1d3, pass = is_passable(g, block));
  if (pass) {
    T(1);
    goto clear;
  }
  T(6);
  bool explode = Z(OBJ_Y_SPEED + FIREBALL + x) & 0x80;
  if (explode) {
    T(1);
  } else {
    T(6);
    explode = Z(FIREBALL_BOUNCING + x);
    if (explode) T(1);
  }
  if (explode) {
    T(17);
    Z(FIREBALL_STATE + x) = 0x80;
    Z(SQUARE1_SOUND) = S1_BUMP;
    return;
  }
  T(28);
  Z(OBJ_Y_SPEED + FIREBALL + x) = 0xfd;
  Z(FIREBALL_BOUNCING + x) = 1;
  Z(OBJ_Y + FIREBALL + x) &= 0xf8;
  return;
clear:
  T(12);
  Z(FIREBALL_BOUNCING + x) = 0;
}
