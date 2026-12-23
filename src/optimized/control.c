/* A frame of the game: the player, the scrolling and what runs besides. */

static void find_right_edge(GAME) {
  T(28);
  int x = R(LEFT_X) + 0xff;
  R(RIGHT_X) = (u8)x;
  R(RIGHT_PAGE) = R(LEFT_PAGE) + (x >> 8);
}

/* Builds the next two columns after 32 pixels of scrolling. */
static void update_columns(GAME) {
  T(8);
  if (UNLIKELY(R(UPLOAD_FROM) == 6)) return T(7);
  T(6);
  if (!R(LEVEL_TASK)) {
    T(8);
    if (LIKELY((u8)(R(SCROLL_COUNT) - 0x20) & 0x80)) return T(7);
    T(16);
    /* the comparison left a borrow if 0x20 was not reached; it was */
    R(SCROLL_COUNT) -= 0x20;
    R(UPLOAD2_AT) = 0;
  } else {
    T(1);
  }
  T(12);
  CALL(0xaf8f, build_level(g));
}

/* Keeps the player on the screen. */
static void hold_player(GAME) {
  T(17);
  u8 bits, side = 0;
  CALL(0xb002, bits = outside_x(g, PLAYER));
  Z(0) = bits;
  bool hold = bits & 0x80;
  if (UNLIKELY(hold)) {
    T(1);
  } else {
    T(9);
    side = 1;
    hold = bits & 0x20;
    if (LIKELY(!hold)) T(1);
  }
  if (UNLIKELY(hold)) {
    T(31);
    int x = table(g, LEFT_X, side) - table(g, 0xb034, side);
    Z(OBJ_X) = (u8)x;
    Z(OBJ_PAGE) = table(g, LEFT_PAGE, side) - (x < 0);
    if (Z(LEFT_RIGHT) != table(g, 0xb036, side)) Z(OBJ_X_SPEED) = 0, T(5);
    else T(1);
  }
  T(12);
  R(PLATFORM_SCROLL) = 0;
}

static void scroll_screen(GAME, u8 by) {
  T(75);
  R(SCROLL_BY) = by;
  R(SCROLL_COUNT) += by;
  int x = R(LEFT_X) + by;
  R(LEFT_X) = (u8)x;
  R(SCROLL_X) = (u8)x;
  R(LEFT_PAGE) += x >> 8;
  Z(0) = R(LEFT_PAGE) & 1;
  R(PPU_CONTROL) = (R(PPU_CONTROL) & 0xfe) | Z(0);
  CALL(0xaff0, find_right_edge(g));
  R(SCROLL_TIMER) = 8;
  hold_player(g);
}

static void scroll(GAME) {
  T(20);
  R(PLAYER_SCROLL) += R(PLATFORM_SCROLL);
  if (R(SCROLL_LOCK)) {
    T(1);
    goto none;
  }
  T(8);
  if (R(SCROLL_PLAYER_X) < 0x50) {
    T(1);
    goto none;
  }
  T(6);
  if (R(SIDE_TIMER)) {
    T(1);
    goto none;
  }
  T(8);
  u8 by = R(PLAYER_SCROLL);
  if ((u8)(by - 1) & 0x80) {
    T(1);
    goto none;
  }
  T(14);
  if (by >= 2) by--, T(2);
  else T(1);
  if (R(SCROLL_PLAYER_X) >= 0x70) by = R(PLAYER_SCROLL), T(4);
  else T(1);
  return scroll_screen(g, by);
none:
  T(6);
  R(SCROLL_BY) = 0;
  hold_player(g);
}

/* ---- moving the player ---- */

/* Slows down, or speeds up towards the direction pressed. */
static void apply_friction(GAME, u8 direction) {
  T(8);
  direction &= R(OBJ_COLLISION);
  u8 speed;
  bool right;
  if (direction) {
    T(5);
    right = direction & 1;
    if (!right) T(1);
  } else {
    T(5);
    speed = Z(OBJ_X_SPEED);
    if (!speed) {
      T(2);
      goto done;
    }
    T(2);
    right = speed & 0x80;
    if (right) T(3);
    else T(1);
  }
  if (right) {
    T(30);
    int force = R(PLAYER_X_FORCE) + R(FRICTION_LOW);
    R(PLAYER_X_FORCE) = (u8)force;
    speed = Z(OBJ_X_SPEED) + R(FRICTION_HIGH) + (force >> 8);
    Z(OBJ_X_SPEED) = speed;
    if (!((u8)(speed - R(MAX_RIGHT_SPEED)) & 0x80)) {
      T(10);
      Z(OBJ_X_SPEED) = speed = R(MAX_RIGHT_SPEED);
      goto done;
    }
    T(2);
  } else {
    T(30);
    int force = R(PLAYER_X_FORCE) - R(FRICTION_LOW);
    R(PLAYER_X_FORCE) = (u8)force;
    speed = Z(OBJ_X_SPEED) - R(FRICTION_HIGH) - (force < 0);
    Z(OBJ_X_SPEED) = speed;
    if (UNLIKELY((u8)(speed - R(MAX_LEFT_SPEED)) & 0x80)) T(7), Z(OBJ_X_SPEED) = speed = R(MAX_LEFT_SPEED);
    else T(1);
  }
  T(4);
  if (speed & 0x80) speed = -speed, T(6);
  else T(1);
done:
  T(10);
  R(PLAYER_SPEED) = speed;
}

/* How long a step takes, and whether the player skids. */
static void find_step_time(GAME) {
  T(10);
  u8 y = 0, speed = R(PLAYER_SPEED);
  if (speed >= 0x1c) {
    T(8);
    R(RUNNING_SPEED) = speed;
  } else {
    T(6);
    y = 1;
    if (speed < 0x0e) y = 2, T(2);
    else T(1);
    T(8);
    u8 buttons = R(PADS) & 0x7f;
    if (!buttons) {
      T(1);
    } else {
      T(7);
      if ((buttons & 3) == Z(OBJ_DIRECTION)) {
        T(9);
        R(RUNNING_SPEED) = 0;
      } else {
        T(9);
        if (R(PLAYER_SPEED) < 0x0b) {
          T(15);
          Z(OBJ_DIRECTION) = Z(PLAYER_FACING);
          Z(OBJ_X_SPEED) = 0;
          R(PLAYER_X_FORCE) = 0;
        } else {
          T(1);
        }
      }
    }
  }
  T(14);
  R(PLAYER_STEP_TIME) = table(g, 0xb58c, y);
}

static void on_ground(GAME) {
  T(11);
  CALL(0xb35a, find_step_time(g));
  u8 direction = Z(LEFT_RIGHT);
  if (direction) Z(PLAYER_FACING) = direction, T(3);
  else T(1);
  T(22);
  CALL(0xb363, apply_friction(g, direction));
  u8 moved;
  CALL(0xb366, moved = move_player_x(g));
  R(PLAYER_SCROLL) = moved;
}

static void in_air(GAME) {
  T(5);
  if (Z(LEFT_RIGHT)) {
    T(6);
    CALL(0xb3b0, apply_friction(g, Z(LEFT_RIGHT)));
  } else {
    T(1);
  }
  T(17);
  u8 moved;
  CALL(0xb3b3, moved = move_player_x(g));
  R(PLAYER_SCROLL) = moved;
  if (Z(PLAYER_TASK) == 0x0b) R(GRAVITY) = 0x28, T(6);
  else T(1);
  T(3);
  move_player_y(g);
}
static void falling(GAME) {
  T(11);
  R(GRAVITY) = R(GRAVITY_DOWN);
  in_air(g);
}
static void jumping(GAME) {
  T(5);
  bool cut = true; /* falls faster from now on */
  if (!(Z(OBJ_Y_SPEED) & 0x80)) {
    T(1);
  } else {
    T(10);
    if (Z(AB_BUTTONS) & SMB_A & Z(AB_BEFORE)) {
      T(1);
      cut = false;
    } else {
      T(15);
      cut = (u8)(R(JUMP_START_Y) - Z(OBJ_Y)) >= R(JUMP_CUT_HEIGHT);
      if (!cut) T(1);
    }
  }
  if (cut) R(GRAVITY) = R(GRAVITY_DOWN), T(8);
  T(6);
  if (R(SWIMMING)) {
    T(18);
    CALL(0xb398, find_step_time(g));
    if (Z(OBJ_Y) < 0x14) R(GRAVITY) = 0x18, T(6);
    else T(1);
    if (Z(LEFT_RIGHT)) Z(PLAYER_FACING) = Z(LEFT_RIGHT), T(3);
    else T(1);
  } else {
    T(1);
  }
  in_air(g);
}
static void climbing(GAME) {
  T(48);
  int sum = R(OBJ_Y_FRACTION) + R(OBJ_Y_FORCE);
  R(OBJ_Y_FRACTION) = (u8)sum;
  u8 speed = Z(OBJ_Y_SPEED);
  if (speed & 0x80) Z(0) = 0xff, T(2);
  else Z(0) = 0, T(1);
  sum = Z(OBJ_Y) + speed + (sum >> 8);
  Z(OBJ_Y) = (u8)sum;
  Z(OBJ_Y_PAGE) += Z(0) + (sum >> 8);
  u8 direction = Z(LEFT_RIGHT) & R(OBJ_COLLISION);
  if (!direction) {
    T(12);
    R(CLIMB_TIMER) = 0;
    return;
  }
  T(6);
  if (R(CLIMB_TIMER)) return T(8);
  T(55);
  R(CLIMB_TIMER) = 0x18;
  u8 x = 0; /* to the vine's other side */
  if (direction & 1) T(1);
  else x = 2, T(4);
  if (Z(PLAYER_FACING) != 1) x++, T(2);
  else T(1);
  sum = Z(OBJ_X) + table(g, 0xb3c7, x);
  Z(OBJ_X) = (u8)sum;
  Z(OBJ_PAGE) += table(g, 0xb3cb, x) + (sum >> 8);
  Z(PLAYER_FACING) = Z(LEFT_RIGHT) ^ 3;
}

static void find_climb_speed(GAME) {
  T(11);
  u8 y = 0, buttons = Z(UP_DOWN) & R(OBJ_COLLISION);
  if (!buttons) {
    T(1);
  } else {
    T(6);
    y = 1;
    if (buttons & 8) T(1);
    else y = 2, T(2);
  }
  T(29);
  R(OBJ_Y_FORCE) = table(g, 0xb44d, y);
  Z(OBJ_Y_SPEED) = table(g, 0xb44a, y);
  u8 time = 8;
  if (Z(OBJ_Y_SPEED) & 0x80) T(1);
  else time = 4, T(2);
  R(PLAYER_STEP_TIME) = time;
}

static void start_jump(GAME) {
  T(43);
  R(JUMP_TIMER) = 0x20;
  R(OBJ_Y_FRACTION) = 0;
  R(OBJ_Y_FORCE) = 0;
  R(JUMP_START_Y_PAGE) = Z(OBJ_Y_PAGE);
  R(JUMP_START_Y) = Z(OBJ_Y);
  Z(PLAYER_STATE) = 1;
  u8 speed = R(PLAYER_SPEED), y = 0;
  if (speed < 0x09) {
    T(1);
  } else {
    T(6);
    y = 1;
    if (speed < 0x10) {
      T(1);
    } else {
      T(6);
      y = 2;
      if (speed < 0x19) {
        T(1);
      } else {
        T(6);
        y = 3;
        if (speed < 0x1c) T(1);
        else y = 4, T(2);
      }
    }
  }
  T(12);
  R(JUMP_CUT_HEIGHT) = 1;
  if (R(SWIMMING)) {
    T(8);
    y = 5;
    if (R(CANNON_TIMER)) y = 6, T(2); /* in a whirlpool */
    else T(1);
  } else {
    T(1);
  }
  T(37);
  R(GRAVITY) = table(g, 0xb424, y);
  R(GRAVITY_DOWN) = table(g, 0xb42b, y);
  R(OBJ_Y_FORCE) = table(g, 0xb439, y);
  Z(OBJ_Y_SPEED) = table(g, 0xb432, y);
  if (R(SWIMMING)) {
    T(12);
    Z(SQUARE1_SOUND) = S1_STOMP;
    if (Z(OBJ_Y) < 0x14) Z(OBJ_Y_SPEED) = 0, T(8);
    else T(1);
  } else {
    T(12);
    u8 sound = S1_BIG_JUMP;
    if (R(PLAYER_SMALL)) sound = S1_SMALL_JUMP, T(2);
    else T(1);
    Z(SQUARE1_SOUND) = sound;
  }
}

/* The speeds and forces that hold now. */
static void find_physics(GAME) {
  T(7);
  if (UNLIKELY(Z(PLAYER_STATE) == 3)) return find_climb_speed(g);
  T(7);
  bool jump = false;
  if (R(SPRING_STEP)) {
    T(1);
  } else {
    T(7);
    if (!(Z(AB_BUTTONS) & SMB_A)) {
      T(1);
    } else {
      T(5);
      jump = !(SMB_A & Z(AB_BEFORE));
      if (jump) T(1);
    }
  }
  if (UNLIKELY(jump)) {
    T(5);
    if (!Z(PLAYER_STATE)) {
      T(1);
    } else {
      T(6);
      if (!R(SWIMMING)) {
        T(4);
        jump = false;
      } else {
        T(6);
        if (R(JUMP_TIMER)) {
          T(1);
        } else {
          T(5);
          jump = !(Z(OBJ_Y_SPEED) & 0x80);
          T(jump ? 1 : 3);
        }
      }
    }
    if (LIKELY(jump)) start_jump(g);
  } else {
    T(3);
  }

  T(10);
  Z(0) = 0;
  u8 y = 0;
  enum { WALK, FAST, TIMER } next = WALK;
  if (Z(PLAYER_STATE)) {
    T(8);
    if (R(PLAYER_SPEED) >= 0x19) T(1);
    else T(3), next = FAST;
  } else {
    T(9);
    y = 1;
    next = FAST;
    if (!R(AREA_KIND)) {
      T(1);
    } else {
      T(10);
      y = 0;
      if (Z(LEFT_RIGHT) != Z(OBJ_DIRECTION)) {
        T(1);
      } else {
        T(7);
        if (Z(AB_BUTTONS) & SMB_B) {
          T(1);
          next = TIMER;
        } else {
          T(6);
          if (R(RUNNING_TIMER)) T(1), next = WALK;
        }
      }
    }
  }
  if (next == FAST) {
    T(13);
    y++;
    Z(0)++;
    bool fast = R(RUNNING_SPEED);
    if (fast) {
      T(1);
    } else {
      T(8);
      fast = R(PLAYER_SPEED) >= 0x21;
      if (LIKELY(!fast)) T(1);
    }
    if (fast) Z(0)++, T(8);
  } else if (next == TIMER) {
    T(6);
    R(RUNNING_TIMER) = 10;
  }
  T(48);
  R(MAX_LEFT_SPEED) = table(g, 0xb440, y);
  if (UNLIKELY(Z(PLAYER_TASK) == 7)) y = 3, T(2);
  else T(1);
  R(MAX_RIGHT_SPEED) = table(g, 0xb443, y);
  R(FRICTION_LOW) = table(g, 0xb447, Z(0));
  R(FRICTION_HIGH) = 0;
  if (Z(PLAYER_FACING) == Z(OBJ_DIRECTION)) return T(7);
  T(18);
  R(FRICTION_HIGH) = R(FRICTION_LOW) >> 7;
  R(FRICTION_LOW) <<= 1;
}

static void move_player(GAME) {
  T(20);
  u8 crouch = 0;
  if (R(PLAYER_SMALL)) {
    T(5);
    R(CROUCHING) = 0;
  } else {
    T(5);
    if (Z(PLAYER_STATE)) {
      T(1);
    } else {
      T(9);
      crouch = Z(UP_DOWN) & 4;
      R(CROUCHING) = crouch;
    }
  }
  CALL(0xb33b, find_physics(g));
  if (R(SIZE_CHANGING)) return T(7);
  T(13);
  u8 state = Z(PLAYER_STATE);
  if (LIKELY(state != 3)) R(CLIMB_TIMER) = 0x18, T(6);
  else T(1);
  switch (jump_index(g, 0xb34e, state)) {
  case 0: return on_ground(g);
  case 1: return jumping(g);
  case 2: return falling(g);
  case 3: return climbing(g);
  default: LEAVE();
  }
}

/* ---- what the player is up to ---- */

static void change_area(GAME) {
  T(22);
  R(SCREEN_OFF)++;
  R(MODE_TASK) = 0;
  R(SPLIT_SCREEN) = 0;
}
static void enter_cloud(GAME) {
  T(9);
  R(ENTRANCE_KIND) = 2;
  change_area(g);
}

/* The player in the hole: dies, or falls out of the clouds back down. */
static void in_hole(GAME) {
  T(19);
  R(SCROLL_LOCK) = 1;
  Z(7) = 4;
  u8 depth = Z(OBJ_Y_PAGE);
  bool die = true;
  if (R(TIME_IS_UP)) {
    T(1);
  } else {
    T(6);
    die = !R(CLOUDS);
    if (UNLIKELY(!die)) T(1);
  }
  if (LIKELY(die)) {
    T(9);
    if (LIKELY(Z(PLAYER_TASK) == 0x0b)) {
      T(1);
    } else {
      T(11);
      if (!R(DEATH_MUSIC_ON)) Z(EVENT_MUSIC) = E_DEATH, R(DEATH_MUSIC_ON) = 1, T(9);
      else T(1);
      Z(7) = 6;
    }
  }
  T(5);
  if (LIKELY((u8)(depth - Z(7)) & 0x80)) return T(7);
  T(4);
  if (die) {
    T(6);
    if (R(EVENT_MUSIC_PLAYING)) return T(7);
    T(11);
    Z(PLAYER_TASK) = 6;
    return;
  }
  T(25);
  R(PADS_OVERRIDE) = 0;
  CALL(0xb1c0, enter_cloud(g));
  R(ENTRANCE_KIND)++;
}

static void run_player(GAME) {
  T(7);
  if (Z(PLAYER_TASK) == 0x0b) {
    T(2);
  } else {
    T(6);
    bool off = false; /* above or below the water */
    if (R(AREA_KIND)) {
      T(2);
    } else {
      T(7);
      if (UNLIKELY(Z(OBJ_Y_PAGE) != 1)) {
        T(1);
        off = true;
      } else {
        T(7);
        off = Z(OBJ_Y) >= 0xd0;
        if (LIKELY(!off)) T(2);
      }
    }
    if (UNLIKELY(off)) R(PADS) = 0, T(6);
    T(31);
    Z(AB_BUTTONS) = R(PADS) & 0xc0;
    Z(LEFT_RIGHT) = R(PADS) & 3;
    Z(UP_DOWN) = R(PADS) & 0xc;
    if (LIKELY(!(Z(UP_DOWN) & 4))) {
      T(1);
    } else {
      T(5);
      if (Z(PLAYER_STATE)) {
        T(1);
      } else {
        T(5);
        if (Z(LEFT_RIGHT)) Z(LEFT_RIGHT) = 0, Z(UP_DOWN) = 0, T(8);
        else T(1);
      }
    }
  }
  T(14);
  CALL(0xb12b, move_player(g));
  u8 kind = 1;
  if (R(PLAYER_SMALL)) {
    T(1);
  } else {
    T(8);
    kind = 0;
    if (R(CROUCHING)) kind = 2, T(2);
    else T(1);
  }
  T(11);
  R(OBJ_BOX_KIND) = kind;
  u8 speed = Z(OBJ_X_SPEED);
  if (!speed) {
    T(1);
  } else {
    T(5);
    if (speed & 0x80) Z(OBJ_DIRECTION) = 2, T(2);
    else Z(OBJ_DIRECTION) = 1, T(1);
  }
  T(39);
  CALL(0xb14c, scroll(g));
  CALL(0xb14f, player_outside(g));
  CALL(0xb152, locate_player(g));
  CALL(0xb157, find_box(g, 0, 0));
  CALL(0xb15a, player_meets_level(g));
  if (Z(OBJ_Y) < 0x40) {
    T(1);
  } else {
    T(7);
    u8 task = Z(PLAYER_TASK);
    if (task == 5) {
      T(1);
    } else {
      T(4);
      if (UNLIKELY(task == 7)) {
        T(1);
      } else {
        T(4);
        if (UNLIKELY(task < 4)) T(1);
        else R(PLAYER_LOOK) &= 0xdf, T(10);
      }
    }
  }
  T(7);
  if (LIKELY((u8)(Z(OBJ_Y_PAGE) - 2) & 0x80)) return T(7);
  in_hole(g);
}
static void control_player(GAME, u8 buttons) {
  T(4);
  R(PADS) = buttons;
  run_player(g);
}

static void next_area(GAME) {
  T(39);
  R(AREA_NUMBER)++;
  CALL(0xb318, load_area(g));
  R(NEW_TIME)++;
  CALL(0xb31e, change_area(g));
  R(HALFWAY_PAGE) = 0;
  Z(EVENT_MUSIC) = 0x80;
}

/* A new level begins. */
static void enter_level(GAME) {
  T(58);
  Z(OBJ_PAGE) = R(LEFT_PAGE);
  R(GRAVITY_DOWN) = 0x28;
  Z(PLAYER_FACING) = 1;
  Z(OBJ_Y_PAGE) = 1;
  Z(PLAYER_STATE) = 0;
  R(OBJ_COLLISION)--;
  R(HALFWAY_PAGE) = 0;
  if (R(AREA_KIND)) R(SWIMMING) = 0, T(1);
  else R(SWIMMING) = 1, T(2);
  u8 x = R(ENTRANCE), y = R(ENTRANCE_KIND);
  if (!y) {
    T(1);
  } else {
    T(4);
    if (y == 1) T(1);
    else x = table(g, 0x9118, y), T(4);
  }
  T(34);
  Z(OBJ_X) = table(g, 0x9116, y);
  Z(OBJ_Y) = table(g, 0x911c, x);
  R(PLAYER_LOOK) = table(g, 0x9125, x);
  CALL(0x9175, upload_player_colors(g));
  y = R(TIME_SETTING);
  if (!y) {
    T(1);
  } else {
    T(6);
    if (!R(NEW_TIME)) {
      T(1);
    } else {
      T(28);
      R(CLOCK) = table(g, 0x912d, y);
      R(CLOCK + 2) = 1;
      R(CLOCK + 1) = 0;
      R(NEW_TIME) = 0;
      R(STAR_TIMER) = 0;
    }
  }
  T(6);
  x = R(UPLOAD1_AT) - 7; /* what the colours left there */
  if (R(PADS_OVERRIDE)) { /* up a vine */
    T(28);
    Z(PLAYER_STATE) = 3;
    CALL(0x91a2, place_block(g, 0));
    Z(OBJ_Y + BLOCK) = 0xf0;
    CALL(0x91ad, grow_vine(g, 5, 0));
    x = 5;
  } else {
    T(1);
  }
  T(6);
  if (!R(AREA_KIND)) {
    T(6);
    CALL(0x91b5, start_bubble(g, x));
  } else {
    T(1);
  }
  T(11);
  Z(PLAYER_TASK) = 7;
}

static void enter_side_pipe(GAME) {
  T(28);
  Z(OBJ_X_SPEED) = 8;
  u8 walk = 1;
  if (!(Z(OBJ_X) & 0xf)) Z(OBJ_X_SPEED) = 0, walk = 0, T(5);
  else T(1);
  CALL(0xb22f, control_player(g, walk));
}
static void leave_by_pipe(GAME, u8 entrance) {
  T(8);
  if (--R(CHANGE_AREA_TIMER)) return T(7);
  T(4);
  R(ENTRANCE_KIND) = entrance;
  change_area(g);
}
static void side_pipe_entry(GAME) {
  T(8);
  CALL(0xb206, enter_side_pipe(g));
  leave_by_pipe(g, 2);
}
static void lower_player(GAME, u8 by) {
  T(14);
  Z(OBJ_Y) += by;
}
static void pipe_entry(GAME) {
  T(22);
  CALL(0xb1e7, lower_player(g, 1));
  CALL(0xb1ea, scroll(g));
  u8 entrance = 0;
  if (R(WARP_ZONE)) {
    T(2);
  } else {
    T(10);
    entrance = 1;
    if (R(AREA_KIND) == 3) entrance = 2, T(5);
    else T(2);
  }
  leave_by_pipe(g, entrance);
}

static void climb_out(GAME) {
  T(5);
  if (!Z(OBJ_Y_PAGE)) {
    T(7);
    if (Z(OBJ_Y) < 0xe4) return T(1), enter_cloud(g);
  } else {
    T(1);
  }
  T(14);
  R(PADS_OVERRIDE) = 8;
  Z(PLAYER_STATE) = 3;
  control_player(g, 8);
}

static void player_enters(GAME) {
  T(8);
  if (R(ENTRANCE_KIND) == 2) {
    T(7);
    if (!R(PADS_OVERRIDE)) { /* out of a pipe */
      T(15);
      CALL(0xb0a2, lower_player(g, 0xff));
      if (LIKELY(Z(OBJ_Y) >= 0x91)) return T(6);
      T(1);
    } else {
      T(9);
      if (R(VINE_HEIGHT) != 0x60) return T(7);
      T(28);
      u8 off = 0, buttons = 1;
      if (Z(OBJ_Y) >= 0x99) {
        T(13);
        Z(PLAYER_STATE) = 3;
        off = 1;
        buttons = 8;
        R(LEVEL_1 + 0xb4) = 8;
      } else {
        T(1);
      }
      R(COLLISION_OFF) = off;
      CALL(0xb0ca, control_player(g, buttons));
      if (Z(OBJ_X) < 0x48) return T(7);
    }
  } else {
    T(9);
    if (Z(OBJ_Y) < 0x30) return T(1), control_player(g, 0);
    T(8);
    u8 entrance = R(ENTRANCE);
    bool behind = entrance == 6;
    if (UNLIKELY(behind)) {
      T(1);
    } else {
      T(4);
      behind = entrance == 7;
      if (UNLIKELY(!behind)) T(1);
    }
    if (LIKELY(behind)) {
      T(6);
      if (!R(PLAYER_LOOK)) {
        T(5);
        return control_player(g, 1);
      }
      T(15);
      CALL(0xb08d, enter_side_pipe(g));
      if (--R(CHANGE_AREA_TIMER)) return T(7);
      T(9);
      R(SKIP_INTRO)++;
      return next_area(g);
    }
  }
  T(30);
  Z(PLAYER_TASK) = 8;
  Z(PLAYER_FACING) = 1;
  R(ENTRANCE_KIND) = 0;
  R(COLLISION_OFF) = 0;
  R(PADS_OVERRIDE) = 0;
}

static void back_to_play(GAME) {
  T(17);
  R(TIMERS_HELD) = 0;
  Z(PLAYER_TASK) = 8;
}
static void change_size(GAME) {
  T(6);
  if (R(SIZE_CHANGING)) return T(7);
  T(26);
  R(PLAYER_STEP) = 0;
  R(SIZE_CHANGING)++;
  R(PLAYER_SMALL) ^= 1;
}
static void player_changes_size(GAME) {
  T(8);
  u8 time = R(TIMERS_HELD);
  if (UNLIKELY(time == 0xf8)) {
    T(3);
    return change_size(g);
  }
  T(5);
  if (LIKELY(time != 0xc4)) return T(7);
  T(12);
  CALL(0xb241, back_to_play(g));
}
static void player_is_hurt(GAME) {
  T(8);
  u8 time = R(TIMERS_HELD);
  if (time >= 0xf0) {
    T(3);
    if (time != 0xf0) return T(7);
    return change_size(g);
  }
  T(4);
  if (UNLIKELY(time == 0xc8)) return T(1), back_to_play(g);
  T(3);
  run_player(g);
}
static void player_dies(GAME) {
  T(8);
  if (R(TIMERS_HELD) >= 0xf0) return T(7);
  T(3);
  run_player(g);
}
static void cycle_colors(GAME, u8 which) {
  T(24);
  Z(0) = which & 3;
  R(PLAYER_LOOK) = (R(PLAYER_LOOK) & 0xfc) | Z(0);
}
static void reset_colors(GAME) {
  T(16);
  R(PLAYER_LOOK) &= 0xfc;
}
static void player_gets_fire(GAME) {
  T(8);
  if (R(TIMERS_HELD) == 0xc0) {
    T(7);
    CALL(0xb297, back_to_play(g));
    return reset_colors(g);
  }
  T(7);
  cycle_colors(g, Z(FRAME) >> 2);
}

static void slide_down_flagpole(GAME) {
  T(7);
  if (Z(ENEMY_KIND + 5) != FLAGPOLE_FLAG) {
    T(12);
    Z(PLAYER_TASK)++;
    return;
  }
  T(23);
  Z(SQUARE1_SOUND) = R(FLAGPOLE_SOUND);
  R(FLAGPOLE_SOUND) = 0;
  u8 buttons = 0;
  if (Z(OBJ_Y) < 0x9e) buttons = 4, T(2);
  else T(1);
  control_player(g, buttons);
}

static void end_level(GAME) {
  T(15);
  CALL(0xb2cc, control_player(g, 1));
  if (Z(OBJ_Y) < 0xae) {
    T(1);
  } else {
    T(6);
    if (R(SCROLL_LOCK)) Z(EVENT_MUSIC) = E_LEVEL_DONE, R(SCROLL_LOCK) = 0, T(11);
    else T(1);
  }
  T(8);
  if (R(OBJ_COLLISION) & 1) {
    T(1);
  } else {
    T(12);
    if (!R(FLAG_TASK)) R(FLAG_TASK)++, T(6);
    else T(1);
    R(PLAYER_LOOK) = 0x20;
  }
  T(8);
  if (LIKELY(R(FLAG_TASK) != 5)) return T(8);
  T(14);
  R(LEVEL_NUMBER)++;
  if (R(LEVEL_NUMBER) != 3) {
    T(1);
  } else {
    T(14);
    if (R(COINS_TO_1UP) >= table(g, 0xb2c2, R(WORLD))) R(HIDDEN_1UP)++, T(6);
    else T(1);
  }
  next_area(g);
}

static void run_player_task(GAME) {
  T(9);
  switch (jump_index(g, 0xb04c, Z(PLAYER_TASK))) {
  case 0: return enter_level(g);
  case 1: return climb_out(g);
  case 2: return side_pipe_entry(g);
  case 3: return pipe_entry(g);
  case 4: return slide_down_flagpole(g);
  case 5: return end_level(g);
  case 6: return lose_life(g);
  case 7: return player_enters(g);
  case 8: return run_player(g);
  case 9: return player_changes_size(g);
  case 10: return player_is_hurt(g);
  case 11: return player_dies(g);
  case 12: return player_gets_fire(g);
  default: LEAVE();
  }
}

/* A star's colours, and the music it changes. */
static void run_star(GAME) {
  T(7);
  u8 time = R(STAR_TIMER);
  if (UNLIKELY(!((u8)(Z(OBJ_Y_PAGE) - 2) & 0x80))) {
    T(1);
  } else {
    T(6);
    if (LIKELY(!time)) {
      T(7);
      CALL(0xaf64, reset_colors(g));
      return;
    }
    T(4);
    if (time != 4) {
      T(1);
    } else {
      T(6);
      if (!R(TIMERS_SLOW)) {
        T(6);
        CALL(0xaf4f, choose_music(g));
      } else {
        T(1);
      }
    }
  }
  T(22);
  u8 which = Z(FRAME);
  if (LIKELY(time < 8)) which >>= 2, T(4);
  else T(1);
  CALL(0xaf5e, cycle_colors(g, which >> 1));
}

static void run_game(GAME) {
  T(26);
  R(PADS) = table(g, PADS, R(PLAYER_NUMBER));
  CALL(0xaef3, run_player_task(g));
  if (UNLIKELY(R(MODE_TASK) < 3)) return T(6);
  T(9);
  CALL(0xaefe, run_fireballs(g));
  for (u8 x = 0; x < 6; x++) {
    T(22);
    Z(OBJECT) = x;
    CALL(0xaf05, run_enemy(g, x));
    if (UNLIKELY(Z(OBJECT) != x)) x = Z(OBJECT); /* a power-up always sees itself in the last slot */
    CALL(0xaf08, run_score(g, x));
  }
  T(-1);
  T(82);
  CALL(0xaf10, player_outside(g));
  CALL(0xaf13, locate_player(g));
  CALL(0xaf16, draw_player(g));
  CALL(0xaf19, replace_bumped(g));
  Z(OBJECT) = 1;
  CALL(0xaf20, run_block(g, 1));
  Z(OBJECT) = 0;
  CALL(0xaf26, run_block(g, 0));
  CALL(0xaf29, run_misc(g));
  CALL(0xaf2c, run_cannons(g));
  CALL(0xaf2f, run_whirlpools(g));
  CALL(0xaf32, run_flagpole(g));
  CALL(0xaf35, run_clock(g));
  CALL(0xaf38, rotate_colors(g));
  run_star(g);
  T(11);
  Z(AB_BEFORE) = Z(AB_BUTTONS);
  Z(LEFT_RIGHT) = 0;
  update_columns(g);
}
