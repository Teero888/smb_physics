/* Boxes, and what happens when two of them meet. */

/* ---- boxes ---- */

/* The box of an object, from its place on the screen, which is by kind. */
static u8 find_box(GAME, u8 object, u8 kind) {
  T(113);
  Z(0) = object;
  Z(2) = table(g, PLAYER_SCREEN_Y, kind);
  Z(1) = table(g, PLAYER_SCREEN_X, kind);
  u8 box = (u8)(object << 2);
  push(g, box);
  u8 shape = (u8)(table(g, OBJ_BOX_KIND, object) << 2);
  R(OBJ_BOX + box) = Z(1) + table(g, 0xe1fd, shape);
  R(OBJ_BOX + 2 + box) = Z(1) + table(g, 0xe1ff, shape);
  shape++;
  R(OBJ_BOX + (u8)(box + 1)) = Z(2) + table(g, 0xe1fd, shape);
  R(OBJ_BOX + 2 + (u8)(box + 1)) = Z(2) + table(g, 0xe1ff, shape);
  (void)pop(g);
  return box;
}
/* A box must not wrap around to the other side of the screen. */
static void clip_box(GAME, u8 object, u8 box) {
  T(36);
  int middle = R(LEFT_X) + 0x80;
  Z(2) = (u8)middle;
  Z(1) = R(LEFT_PAGE) + (middle >> 8);
  if ((Z(OBJ_PAGE + object) << 8 | Z(OBJ_X + object)) >= (Z(1) << 8 | Z(2))) {
    T(6);
    if (table(g, OBJ_BOX + 2, box) & 0x80) {
      T(2);
    } else {
      T(8);
      if (table(g, OBJ_BOX, box) & 0x80) T(1);
      else R(OBJ_BOX + box) = 0xff, T(5);
      T(5);
      R(OBJ_BOX + 2 + box) = 0xff;
    }
  } else {
    T(8);
    u8 left = table(g, OBJ_BOX, box);
    if (!(left & 0x80)) {
      T(1);
    } else {
      T(4);
      if (left < 0xa0) {
        T(1);
      } else {
        T(8);
        if (table(g, OBJ_BOX + 2, box) & 0x80) R(OBJ_BOX + 2 + box) = 0, T(5);
        else T(1);
        T(5);
        R(OBJ_BOX + box) = 0;
      }
    }
  }
  T(9);
}
static void find_small_thing_box(GAME, u8 object, u8 kind) {
  T(9);
  u8 box;
  CALL(0xe23d, box = find_box(g, object, kind));
  clip_box(g, object, box);
}
static void find_fireball_box(GAME, u8 x) {
  T(13);
  find_small_thing_box(g, x + FIREBALL, 2);
}
static void find_misc_box(GAME, u8 x) {
  T(10);
  find_small_thing_box(g, x + 9, 6);
}
static void box_on_screen(GAME, u8 x) {
  T(19);
  u8 box;
  CALL(0xe283, box = find_box(g, x + 1, 1));
  clip_box(g, x + 1, box);
}
static void box_off_screen(GAME, u8 x) {
  T(36);
  u8 box = (u8)(x << 2);
  for (int i = 0; i < 4; i++) R(OBJ_BOX + 4 + i + box) = 0xff;
}
static void find_masked_box(GAME, u8 x, u8 inside, u8 left) {
  Z(0) = inside;
  T(23);
  int from_left = (Z(OBJ_PAGE + ENEMY + x) << 8 | Z(OBJ_X + ENEMY + x)) - (R(LEFT_PAGE) << 8 | R(LEFT_X));
  Z(1) = (u8)from_left;
  u8 mask = left;
  if (from_left >> 8 & 0x80) {
    T(1);
  } else {
    T(5);
    if (LIKELY(from_left & 0xffff)) mask = Z(0), T(3);
    else T(1);
  }
  T(13);
  R(ENEMY_OUTSIDE + x) = mask & R(ENEMY_OFFSCREEN);
  if (R(ENEMY_OUTSIDE + x)) return T(1), box_off_screen(g, x);
  T(3);
  box_on_screen(g, x);
}
static void find_enemy_box(GAME, u8 x) {
  T(10);
  find_masked_box(g, x, 0x48, 0x44);
}
static void find_small_box(GAME, u8 x) {
  T(7);
  find_masked_box(g, x, 8, 4);
}
static void find_large_box(GAME, u8 x) {
  T(14);
  u8 outside;
  CALL(0xe274, outside = outside_x(g, x + 1));
  if (outside >= 0xfe) return T(1), box_off_screen(g, x);
  box_on_screen(g, x);
}

/* Whether the boxes a (of x) and b (of y) meet, on both axes. */
static bool boxes_meet(GAME, u8 a, u8 b) {
  T(8);
  Z(6) = b;
  for (Z(7) = 1;; a++, b++) {
    T(10);
    u8 low = table(g, OBJ_BOX, b), low2 = table(g, OBJ_BOX, a);
    bool meet;
    if (low >= low2) {
      T(7);
      w->cycles += (OBJ_BOX & 0xff) + a > 0xff;
      if (UNLIKELY(low == low2)) {
        T(1);
        meet = true;
      } else {
        T(6);
        u8 high2 = table(g, OBJ_BOX + 2, a);
        if (low < high2) {
          T(1);
          meet = true;
        } else {
          T(2);
          if (UNLIKELY(low == high2)) {
            T(1);
            meet = true;
          } else {
            T(6);
            u8 high = table(g, OBJ_BOX + 2, b);
            meet = false;
            if (LIKELY(low < high)) {
              T(1);
            } else {
              T(2);
              if (LIKELY(low == high)) {
                T(1);
              } else {
                T(10);
                high = table(g, OBJ_BOX + 2, b);
                meet = high >= table(g, OBJ_BOX, a);
                if (meet) T(1);
              }
            }
            if (LIKELY(!meet)) return T(11), false;
          }
        }
      }
    } else {
      T(6);
      u8 high2 = table(g, OBJ_BOX + 2, a);
      if (LIKELY(low < high2)) {
        T(11);
        high2 = table(g, OBJ_BOX + 2, a);
        if (UNLIKELY(high2 < table(g, OBJ_BOX, a))) {
          T(1);
        } else {
          T(10);
          u8 high = table(g, OBJ_BOX + 2, b);
          if (high < table(g, OBJ_BOX, a)) return T(9), false;
          T(1);
        }
      } else {
        T(2);
        if (low == high2) {
          T(1);
        } else {
          T(10);
          u8 high = table(g, OBJ_BOX + 2, b);
          if (high < table(g, OBJ_BOX, b)) {
            T(1);
          } else {
            T(6);
            if (high < table(g, OBJ_BOX, a)) return T(9), false;
            T(1);
          }
        }
      }
    }
    T(11);
    if (--Z(7) & 0x80) break;
    T(1);
  }
  T(11);
  return true;
}
static bool meets_player(GAME, u8 box) {
  T(2);
  return boxes_meet(g, 0, box);
}
/* Whether the player is above or below what there is to touch. */
static bool player_away(GAME) {
  T(8);
  if (UNLIKELY(R(PLAYER_OFFSCREEN) >= 0xf0)) return T(7), true;
  T(7);
  if (UNLIKELY(Z(OBJ_Y_PAGE) != 1)) return T(7), false; /* the last comparison's answer */
  T(11);
  return Z(OBJ_Y) >= 0xd0;
}
static u8 enemy_box(GAME, u8 x) {
  T(24);
  return (u8)((x << 2) + 4);
}
static u8 own_box(GAME) {
  T(3);
  return enemy_box(g, Z(OBJECT));
}

/* ---- the player's fate ---- */

static void set_player_task(GAME, u8 task, u8 state) {
  T(27);
  Z(PLAYER_TASK) = task;
  Z(PLAYER_STATE) = state;
  R(TIMERS_HELD) = 0xff;
  R(SCROLL_BY) = 0;
}
static void set_hurt_task(GAME, u8 task) {
  T(2);
  set_player_task(g, task, 1);
}
static void force_injury(GAME, u8 a) {
  T(6);
  if (!R(POWER)) {
    T(19);
    Z(OBJ_X_SPEED) = 0;
    Z(EVENT_MUSIC) = E_DEATH;
    Z(OBJ_Y_SPEED) = 0xfc;
    return set_hurt_task(g, 0x0b);
  }
  T(23);
  R(POWER) = a;
  R(INJURY_TIMER) = 8;
  Z(SQUARE1_SOUND) = S1_PIPE;
  CALL(0xd941, upload_player_colors(g));
  set_hurt_task(g, 0x0a);
}
static void injure_player(GAME) {
  T(6);
  if (R(INJURY_TIMER)) return T(10);
  force_injury(g, 0);
}
static void take_power_up(GAME, u8 x) {
  T(26);
  CALL(0xd800, erase_enemy(g, x));
  CALL(0xd805, show_score(g, x, 6));
  Z(SQUARE2_SOUND) = S2_POWER_UP_GRAB;
  u8 kind = Z(POWER_UP_KIND);
  if (kind < 2) {
    T(7);
    if (!R(POWER)) {
      T(23);
      R(POWER) = 1;
      CALL(0xd849, set_player_task(g, 9, 0));
      return;
    }
    T(4);
    if (R(POWER) != 1) return T(7);
    T(37);
    R(POWER) = 2;
    CALL(0xd830, upload_player_colors(g));
    CALL(0xd849, set_player_task(g, 0x0c, 0));
    return;
  }
  T(4);
  if (kind == 3) {
    T(14);
    R(FLOATEY_KIND + x) = 0x0b;
    return;
  }
  T(17);
  R(STAR_TIMER) = 0x23;
  Z(AREA_MUSIC) = M_STAR;
}

/* ---- enemies ---- */

static void show_score(GAME, u8 x, u8 which) {
  T(36);
  R(FLOATEY_KIND + x) = which;
  R(FLOATEY_TIMER + x) = 0x30;
  R(FLOATEY_Y + x) = Z(OBJ_Y + ENEMY + x);
  R(FLOATEY_X + x) = R(ENEMY_SCREEN_X);
}
static u8 face_player(GAME, u8 x) {
  T(10);
  u8 direction = 1;
  int distance;
  CALL(0xda07, distance = distance_from_player(g, x));
  if (distance >> 8 & 0x80) direction = 2, T(2);
  else T(1);
  T(12);
  Z(OBJ_DIRECTION + ENEMY + x) = direction;
  return direction - 1;
}
static void reverse_enemy(GAME, u8 x) {
  T(30);
  Z(OBJ_X_SPEED + ENEMY + x) = -Z(OBJ_X_SPEED + ENEMY + x);
  Z(OBJ_DIRECTION + ENEMY + x) ^= 3;
}
static void turn_enemy(GAME, u8 x) {
  T(8);
  u8 kind = Z(ENEMY_KIND + x);
  if (kind == PIRANHA) return T(7);
  T(4);
  if (kind == LAKITU) return T(7);
  T(4);
  if (kind == HAMMER_BRO) return T(7);
  T(4);
  if (kind == SPINY) {
    T(1);
  } else {
    T(4);
    if (kind == GREEN_PARATROOPA_JUMP) {
      T(1);
    } else {
      T(4);
      if (kind >= 7) return T(7);
    }
  }
  reverse_enemy(g, x);
}

/* Something hit the enemy: it falls off the screen. */
static void defeat_enemy(GAME, u8 x) {
  T(8);
  u8 a = Z(ENEMY_KIND + x);
  if (a == PIRANHA) a = Z(OBJ_Y + ENEMY + x) += 0x19, T(10);
  else T(1);
  T(28);
  CALL(0xd7a1, demote_enemy(g, x, a));
  Z(ENEMY_STATE + x) = (Z(ENEMY_STATE + x) & 0x1f) | 0x20;
  u8 score = 2, kind = Z(ENEMY_KIND + x);
  if (kind == HAMMER_BRO) score = 6, T(2);
  else T(1);
  T(4);
  if (kind == GOOMBA) score = 1, T(2);
  else T(1);
  T(17);
  CALL(0xd7bc, show_score(g, x, score));
  Z(SQUARE1_SOUND) = S1_SMACK;
}
static void hurt_bowser(GAME, u8 x) {
  T(8);
  if (--R(BOWSER_HIT_POINTS)) return T(7);
  T(38);
  CALL(0xd761, stop_enemy_y(g, x));
  Z(OBJ_X_SPEED + ENEMY + x) = 0;
  R(FRENZY) = 0;
  Z(OBJ_Y_SPEED + ENEMY + x) = 0xfe;
  u8 world = R(WORLD), state = 0x20;
  Z(ENEMY_KIND + x) = table(g, 0xd736, world);
  if (world < 3) state = 0x23, T(2);
  else T(1);
  T(17);
  Z(ENEMY_STATE + x) = state;
  Z(SQUARE2_SOUND) = S2_BOWSER_FALL;
  T(17);
  CALL(0xd7bc, show_score(g, Z(1), 9));
  Z(SQUARE1_SOUND) = S1_SMACK;
}
static void fireball_hits(GAME) {
  T(15);
  CALL(0xd73e, locate_enemy(g, Z(1)));
  u8 x = Z(1);
  if (Z(ENEMY_ACTIVE + x) & 0x80) {
    T(12);
    x = Z(ENEMY_ACTIVE + x) & 0xf;
    if (Z(ENEMY_KIND + x) == BOWSER) return T(1), hurt_bowser(g, x);
    T(3);
    x = Z(1);
  } else {
    T(1);
  }
  T(8);
  u8 kind = Z(ENEMY_KIND + x);
  if (kind == BUZZY_BEETLE) return T(7);
  T(4);
  if (kind == BOWSER) return hurt_bowser(g, x);
  T(5);
  if (kind == BULLET_BILL) return T(7);
  T(4);
  if (kind == PODOBOO) return T(7);
  T(4);
  if (kind >= 0x15) return T(7);
  defeat_enemy(g, x);
}
static void fireball_meets_enemies(GAME, u8 x) {
  T(6);
  u8 state = Z(FIREBALL_STATE + x);
  if (UNLIKELY(!state)) {
    T(11);
    return;
  }
  T(4);
  if (UNLIKELY(state & 0x80)) return T(11);
  T(7);
  if (Z(FRAME) & 1) return T(11);
  T(14);
  u8 box = (u8)((x << 2) + 0x1c);
  for (int i = 4; i >= 0; i--) {
    T(16);
    Z(1) = (u8)i;
    push(g, box);
    if (UNLIKELY(Z(ENEMY_STATE + i) & 0x20)) {
      T(2);
      goto next;
    }
    T(6);
    if (!Z(ENEMY_ACTIVE + i)) {
      T(2);
      goto next;
    }
    T(8);
    u8 kind = Z(ENEMY_KIND + i);
    if (kind < 0x24) {
      T(1);
    } else {
      T(4);
      if (kind < 0x2b) {
        T(1);
        goto next;
      }
    }
    T(4);
    if (kind != GOOMBA) {
      T(1);
    } else {
      T(8);
      if (Z(ENEMY_STATE + i) >= 2) {
        T(1);
        goto next;
      }
    }
    T(6);
    if (table(g, ENEMY_OUTSIDE, (u8)i)) {
      T(1);
      goto next;
    }
    T(23);
    bool meet;
    CALL(0xd71c, meet = boxes_meet(g, (u8)(i * 4 + 4), box));
    if (LIKELY(!meet)) {
      T(1);
      goto next;
    }
    T(15);
    Z(FIREBALL_STATE + Z(OBJECT)) = 0x80;
    CALL(0xd729, fireball_hits(g));
  next:
    T(15);
    (void)pop(g);
  }
  T(-2);
  T(9);
}
static void player_meets_hammer(GAME, u8 x) {
  T(7);
  if (!(Z(FRAME) & 1)) return T(7);
  T(10);
  if (R(TIMERS_HELD) | R(MISC_OFFSCREEN)) return T(7);
  T(23);
  bool meet;
  CALL(0xd7d8, meet = meets_player(g, (u8)((x << 2) + 0x24)));
  RELOAD(x);
  if (LIKELY(!meet)) {
    T(14);
    R(MISC_COLLIDED + x) = 0;
    return;
  }
  T(6);
  if (table(g, MISC_COLLIDED, x)) return T(7);
  T(27);
  R(MISC_COLLIDED + x) = 1;
  Z(OBJ_X_SPEED + MISC + x) = -Z(OBJ_X_SPEED + MISC + x);
  if (R(STAR_TIMER)) return T(7);
  T(3);
  injure_player(g);
}

static void stomp_enemy(GAME, u8 x) {
  T(8);
  u8 kind = Z(ENEMY_KIND + x);
  if (kind == SPINY) return T(1), injure_player(g);
  T(15);
  Z(SQUARE1_SOUND) = S1_STOMP;
  u8 y = 0;
  bool gone = true;
  if (kind == FLYING_CHEEP) {
    T(1);
  } else {
    T(4);
    if (kind == BULLET_BILL) {
      T(1);
    } else {
      T(4);
      if (kind == CANNON_BULLET) {
        T(1);
      } else {
        T(4);
        if (kind == PODOBOO) {
          T(1);
        } else {
          T(6);
          y = 1;
          if (kind == HAMMER_BRO) {
            T(1);
          } else {
            T(6);
            y = 2;
            if (kind == LAKITU) {
              T(1);
            } else {
              T(6);
              y = 3;
              gone = kind == BLOOPER;
              if (!gone) T(1);
            }
          }
        }
      }
    }
  }
  if (gone) {
    T(58);
    CALL(0xd999, show_score(g, x, table(g, 0xd965, y)));
    push(g, Z(OBJ_DIRECTION + ENEMY + x));
    CALL(0xd99f, stun_enemy(g, x));
    Z(OBJ_DIRECTION + ENEMY + x) = pop(g);
    Z(ENEMY_STATE + x) = 0x20;
    CALL(0xd9a9, stop_enemy_y(g, x));
    Z(OBJ_X_SPEED + ENEMY + x) = 0;
    Z(OBJ_Y_SPEED) = 0xfd;
    return;
  }
  T(4);
  if (kind >= 9) { /* loses its wings */
    T(43);
    Z(ENEMY_KIND + x) = kind & 1;
    Z(ENEMY_STATE + x) = 0;
    CALL(0xd9c1, show_score(g, x, 3));
    CALL(0xd9c4, stop_enemy_y(g, x));
    CALL(0xd9c7, y = face_player(g, x));
    Z(OBJ_X_SPEED + ENEMY + x) = table(g, 0xd851, y);
  } else {
    T(48);
    Z(ENEMY_STATE + x) = 4;
    R(STOMP_CHAIN)++;
    CALL(0xd9e2, show_score(g, x, R(STOMP_CHAIN) + R(STOMP_TIMER)));
    R(STOMP_TIMER)++;
    R(ENEMY_SLOW_TIMER + x) = table(g, 0xd9d2, R(HARD_MODE));
  }
  T(11);
  Z(OBJ_Y_SPEED) = 0xfc;
}
static void touch_enemy(GAME, u8 x) {
  T(5);
  u8 speed = Z(OBJ_Y_SPEED);
  if (speed & 0x80) {
    T(1);
  } else {
    T(2);
    if (speed) return T(2), stomp_enemy(g, x);
  }
  T(8);
  if (Z(ENEMY_KIND + x) < BLOOPER) {
    T(1);
  } else {
    T(13);
    if ((u8)(Z(OBJ_Y) + 0x0c) < Z(OBJ_Y + ENEMY + x)) return T(1), stomp_enemy(g, x);
  }
  T(6);
  if (R(STOMP_TIMER)) return T(1), stomp_enemy(g, x);
  T(6);
  if (R(INJURY_TIMER)) return T(10);
  T(10);
  bool turn;
  if (R(PLAYER_SCREEN_X) < R(ENEMY_SCREEN_X)) {
    T(9);
    turn = Z(OBJ_DIRECTION + ENEMY + x) == 1;
    if (turn) T(3);
    else T(1);
  } else {
    T(11);
    turn = Z(OBJ_DIRECTION + ENEMY + x) != 1;
    if (turn) T(1);
    else T(3);
  }
  if (turn) {
    T(9);
    CALL(0xd9ff, turn_enemy(g, x));
  }
  injure_player(g);
}
static void meet_enemy(GAME, u8 x, u8 kind) {
  T(12);
  if ((table(g, OBJ_COLLISION + ENEMY, x) & 1) | table(g, ENEMY_OUTSIDE, x)) return T(7);
  T(15);
  R(OBJ_COLLISION + ENEMY + x) = 1 | table(g, OBJ_COLLISION + ENEMY, x);
  if (kind == SPINY) return T(1), touch_enemy(g, x);
  T(4);
  if (kind == PIRANHA) return T(2), injure_player(g);
  T(4);
  if (kind == PODOBOO) return T(2), injure_player(g);
  T(4);
  if (kind == CANNON_BULLET) return T(1), touch_enemy(g, x);
  T(4);
  if (kind >= 0x15) return T(2), injure_player(g);
  T(6);
  if (!R(AREA_KIND)) return T(2), injure_player(g);
  T(8);
  u8 state = Z(ENEMY_STATE + x);
  if (state & 0x80) return T(1), touch_enemy(g, x);
  T(10);
  if ((state & 7) < 2) return T(1), touch_enemy(g, x);
  T(8);
  if (Z(ENEMY_KIND + x) == GOOMBA) return T(7);
  T(45); /* kicks a shell */
  Z(SQUARE1_SOUND) = S1_SMACK;
  Z(ENEMY_STATE + x) |= 0x80;
  u8 y;
  CALL(0xd8dd, y = face_player(g, x));
  Z(OBJ_X_SPEED + ENEMY + x) = table(g, 0xd84f, y);
  u8 score = 3 + R(STOMP_CHAIN), time = table(g, ENEMY_SLOW_TIMER, x);
  if (time < 3) score = table(g, 0xd892, time), T(4);
  else T(1);
  T(12);
  CALL(0xd8f5, show_score(g, x, score));
}
static void player_meets_enemy(GAME, u8 x) {
  T(7);
  if (Z(FRAME) & 1) return T(7);
  T(8);
  bool away;
  CALL(0xd858, away = player_away(g));
  if (away) return T(7);
  T(6);
  if (table(g, ENEMY_OUTSIDE, x)) return T(7);
  T(7);
  if (Z(PLAYER_TASK) != 8) return T(7);
  T(8);
  if (Z(ENEMY_STATE + x) & 0x20) return T(7);
  T(17);
  u8 box;
  CALL(0xd86e, box = own_box(g));
  bool meet;
  CALL(0xd871, meet = meets_player(g, box));
  RELOAD(x);
  if (LIKELY(!meet)) {
    T(17);
    R(OBJ_COLLISION + ENEMY + x) = table(g, OBJ_COLLISION + ENEMY, x) & 0xfe;
    return;
  }
  T(9);
  u8 kind = Z(ENEMY_KIND + x);
  if (kind == POWER_UP) return T(3), take_power_up(g, x);
  T(7);
  if (R(STAR_TIMER)) return T(3), defeat_enemy(g, x);
  T(1);
  meet_enemy(g, x, kind);
}

/* Two enemies meet: x is the one being worked on, y the other. */
static void enemies_touch(GAME, u8 x, u8 y) {
  T(12);
  if ((table(g, ENEMY_STATE, y) | Z(ENEMY_STATE + x)) & 0x20) return T(7);
  T(8);
  if (Z(ENEMY_STATE + x) >= 6) { /* a moving shell */
    T(8);
    if (Z(ENEMY_KIND + x) == HAMMER_BRO) return T(7);
    T(8);
    if (table(g, ENEMY_STATE, y) & 0x80) {
      T(17);
      CALL(0xdad1, show_score(g, x, 6));
      CALL(0xdad4, defeat_enemy(g, x));
      y = Z(1);
    } else {
      T(1);
    }
    T(46);
    CALL(0xdadb, defeat_enemy(g, y));
    u8 score = table(g, SHELL_CHAIN, Z(OBJECT)) + 4;
    CALL(0xdae8, show_score(g, Z(1), score));
    R(SHELL_CHAIN + Z(OBJECT))++;
    return;
  }
  T(9);
  if (table(g, ENEMY_STATE, y) >= 6) {
    T(8);
    if (table(g, ENEMY_KIND, y) == HAMMER_BRO) return T(7);
    T(42);
    CALL(0xdaff, defeat_enemy(g, x));
    u8 score = table(g, SHELL_CHAIN, Z(1)) + 4;
    CALL(0xdb0c, show_score(g, Z(OBJECT), score));
    R(SHELL_CHAIN + Z(1))++;
    return;
  }
  T(15);
  CALL(0xdb17, turn_enemy(g, y));
  turn_enemy(g, Z(OBJECT));
}
static void enemies_meet(GAME, u8 x) {
  T(7);
  if (!(Z(FRAME) & 1)) return T(7);
  T(6);
  if (!R(AREA_KIND)) return T(7);
  T(8);
  u8 kind = Z(ENEMY_KIND + x);
  if (UNLIKELY(kind >= 0x15)) return T(10);
  T(4);
  if (kind == LAKITU) return T(10);
  T(4);
  if (kind == PIRANHA) return T(10);
  T(6);
  if (table(g, ENEMY_OUTSIDE, x)) return T(10);
  T(10);
  u8 box;
  CALL(0xda50, box = own_box(g));
  if ((u8)(x - 1) & 0x80) return T(10);
  for (int i = x - 1; i >= 0; i--) {
    T(14);
    Z(1) = (u8)i;
    push(g, box);
    if (!Z(ENEMY_ACTIVE + i)) {
      T(1);
      goto next;
    }
    T(8);
    kind = Z(ENEMY_KIND + i);
    if (kind >= 0x15) {
      T(1);
      goto next;
    }
    T(4);
    if (kind == LAKITU) {
      T(1);
      goto next;
    }
    T(4);
    if (kind == PIRANHA) {
      T(1);
      goto next;
    }
    T(6);
    if (table(g, ENEMY_OUTSIDE, (u8)i)) {
      T(1);
      goto next;
    }
    T(26);
    bool meet;
    CALL(0xda78, meet = boxes_meet(g, (u8)(i * 4 + 4), box));
    RELOAD(x);
    u8 y = Z(1);
    if (LIKELY(!meet)) {
      T(14);
      R(OBJ_COLLISION + ENEMY + y) = table(g, OBJ_COLLISION + ENEMY, y) & table(g, 0xda2c, x);
      goto next;
    }
    T(12);
    if ((Z(ENEMY_STATE + x) | table(g, ENEMY_STATE, y)) & 0x80) {
      T(1);
    } else {
      T(10);
      if (table(g, OBJ_COLLISION + ENEMY, y) & table(g, 0xda25, x)) {
        T(1);
        goto next;
      }
      T(13);
      R(OBJ_COLLISION + ENEMY + y) = table(g, OBJ_COLLISION + ENEMY, y) | table(g, 0xda25, x);
    }
    T(9);
    CALL(0xda9b, enemies_touch(g, x, y));
  next:
    T(14);
    (void)pop(g);
  }
  T(-1);
  T(9);
}
