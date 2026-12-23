/* How things move, where they are on the screen, and which parts are off it.
   "object" counts over all things, player first. */

/* Adds the horizontal speed; returns by how much it moved, in pixels. */
static u8 move_x(GAME, u8 object) {
  T(103);
  u8 speed = Z(OBJ_X_SPEED + object), pixels = speed >> 4;
  Z(1) = (u8)(speed << 4);
  if (pixels >= 8) pixels |= 0xf0, T(2);
  else T(1);
  Z(0) = pixels;
  if (pixels & 0x80) Z(2) = 0xff, T(2);
  else Z(2) = 0, T(1);
  int fraction = table(g, OBJ_X_FRACTION, object) + Z(1);
  R(OBJ_X_FRACTION + object) = (u8)fraction;
  u8 carry = fraction >> 8 & 1;
  push(g, carry);
  int x = Z(OBJ_X + object) + pixels + carry;
  Z(OBJ_X + object) = (u8)x;
  Z(OBJ_PAGE + object) += Z(2) + (x >> 8);
  return pop(g) + pixels;
}
static u8 move_player_x(GAME) {
  T(6);
  u8 step = R(SPRING_STEP);
  if (UNLIKELY(step)) return T(7), step;
  T(2);
  return move_x(g, PLAYER);
}
static u8 move_enemy_x(GAME, u8 x) {
  T(17);
  u8 moved;
  CALL(0xbf03, moved = move_x(g, x + 1));
  return moved;
}

/* Adds the vertical speed and pulls it down by (0), up to the speed in (2);
   or, if up, also the other way by (1). */
static void apply_gravity(GAME, u8 up, u8 object) {
  T(77);
  push(g, up);
  int sum = table(g, OBJ_Y_FRACTION, object) + table(g, OBJ_Y_FORCE, object);
  R(OBJ_Y_FRACTION + object) = (u8)sum;
  u8 speed = Z(OBJ_Y_SPEED + object);
  if (speed & 0x80) Z(7) = 0xff, T(2);
  else Z(7) = 0, T(1);
  sum = Z(OBJ_Y + object) + speed + (sum >> 8);
  Z(OBJ_Y + object) = (u8)sum;
  Z(OBJ_Y_PAGE + object) += Z(7) + (sum >> 8);
  sum = table(g, OBJ_Y_FORCE, object) + Z(0);
  R(OBJ_Y_FORCE + object) = (u8)sum;
  speed += sum >> 8;
  Z(OBJ_Y_SPEED + object) = speed;
  if ((u8)(speed - Z(2)) & 0x80) {
    T(1);
  } else {
    T(8);
    if (table(g, OBJ_Y_FORCE, object) >= 0x80) {
      T(14);
      Z(OBJ_Y_SPEED + object) = Z(2);
      R(OBJ_Y_FORCE + object) = 0;
    } else {
      T(1);
    }
  }
  T(6);
  if (!pop(g)) return T(7);
  T(41);
  Z(7) = -Z(2);
  sum = table(g, OBJ_Y_FORCE, object) - Z(1);
  R(OBJ_Y_FORCE + object) = (u8)sum;
  speed = Z(OBJ_Y_SPEED + object) - (sum < 0);
  Z(OBJ_Y_SPEED + object) = speed;
  if (!((u8)(speed - Z(7)) & 0x80)) return T(7);
  T(8);
  if (table(g, OBJ_Y_FORCE, object) >= 0x80) return T(7);
  T(20);
  Z(OBJ_Y_SPEED + object) = Z(7);
  R(OBJ_Y_FORCE + object) = 0xff;
}

static void fall(GAME, u8 max_speed, u8 object) {
  T(8);
  Z(2) = max_speed;
  apply_gravity(g, 0, object);
}
static void move_player_y(GAME) {
  T(8);
  if (R(TIMERS_HELD)) {
    T(1);
  } else {
    T(6);
    if (R(SPRING_STEP)) return T(7);
  }
  T(12);
  Z(0) = R(GRAVITY);
  fall(g, 4, PLAYER);
}
static void move_block_y(GAME, u8 object) {
  T(11);
  Z(0) = 0x50;
  fall(g, table(g, 0xbf9f, 1), object);
}

static void enemy_falls(GAME, u8 x, u8 gravity, u8 max_speed) {
  T(20);
  Z(0) = gravity;
  CALL(0xbf99, fall(g, max_speed, x + 1));
}
static void enemy_falls_fast(GAME, u8 x, u8 gravity) {
  T(2);
  enemy_falls(g, x, gravity, 3);
}
static void enemy_falls_defeated(GAME, u8 x) {
  T(10);
  if (Z(ENEMY_STATE + x) == 5) return falling_platform_moves(g, x);
  T(4);
  enemy_falls_fast(g, x, 0x3d);
}
static void falling_platform_moves(GAME, u8 x) {
  T(5);
  enemy_falls_fast(g, x, 0x20);
}
static void enemy_jumps(GAME, u8 x) {
  T(2);
  enemy_falls_fast(g, x, 0x1c);
}
static void enemy_falls_slowly(GAME, u8 x, u8 gravity) {
  T(5);
  enemy_falls(g, x, gravity, 2);
}
static void drop_platform_moves(GAME, u8 x) {
  T(5);
  enemy_falls_slowly(g, x, 0x7f);
}
static void enemy_sinks(GAME, u8 x) {
  T(2);
  enemy_falls_slowly(g, x, 0x0f);
}

static void both_ways(GAME, u8 up, u8 object) {
  T(15);
  CALL(0xbfd1, apply_gravity(g, up, object));
}
/* Red paratroopas go up and down. */
static void paratroopa_moves(GAME, u8 x, bool up) {
  T(up ? 2 : 5);
  T(22);
  Z(0) = 3;
  Z(1) = 6;
  Z(2) = 2;
  both_ways(g, up, x + 1);
}
static void platform_moves(GAME, u8 x, bool up) {
  T(up ? 2 : 2 + 4);
  T(34);
  push(g, up);
  u8 force = 5;
  if (Z(ENEMY_KIND + x) == 0x29) force = 9, T(2);
  else T(1);
  Z(0) = force;
  Z(1) = 10;
  Z(2) = 3;
  (void)pop(g);
  both_ways(g, up, x + 1);
}

/* ---- where on the screen ---- */

static void locate(GAME, u8 object, u8 kind) {
  T(30);
  R(PLAYER_SCREEN_Y + kind) = Z(OBJ_Y + object);
  R(PLAYER_SCREEN_X + kind) = Z(OBJ_X + object) - R(LEFT_X);
}
static void locate_kind(GAME, u8 object, u8 kind) {
  T(15);
  CALL(0xf142, locate(g, object, kind));
}
static void locate_from(GAME, u8 x, u8 first, u8 kind) {
  T(25);
  Z(0) = x;
  CALL(0xf16b, locate(g, x + first, kind));
}
static u8 object_of(GAME, u8 x, u8 which) {
  T(16);
  return x + ROM(0xf1a5 + which);
}
static void locate_player(GAME) {
  T(7);
  locate_kind(g, PLAYER, 0);
}
static void locate_bubble(GAME, u8 x) {
  T(13);
  u8 object;
  CALL(0xf133, object = object_of(g, x, 1));
  locate_kind(g, object, 3);
}
static void locate_fireball(GAME, u8 x) {
  T(10);
  u8 object;
  CALL(0xf13d, object = object_of(g, x, 0));
  locate_kind(g, object, 2);
}
static void locate_misc(GAME, u8 x) {
  T(13);
  u8 object;
  CALL(0xf14a, object = object_of(g, x, 2));
  locate_kind(g, object, 6);
}
static void locate_enemy(GAME, u8 x) {
  T(7);
  locate_from(g, x, ENEMY, 1);
}
static void locate_blocks(GAME, u8 x) {
  T(18);
  CALL(0xf15d, locate_from(g, x, BLOCK, 4));
  locate_from(g, Z(OBJECT) + 2, BLOCK, 5);
}

/* ---- which parts are outside ---- */

static u8 part_outside(GAME, u8 step, u8 y, u8 entry) {
  T(11);
  Z(5) = step;
  u8 distance = Z(7);
  if (distance >= Z(6)) return T(7), entry;
  T(20);
  distance = distance >> 3 & 7;
  if (y >= 1) return T(1), distance;
  T(3);
  return distance + step;
}

static u8 outside_x(GAME, u8 object) {
  /* nearly always it is well within the screen */
  unsigned at = (unsigned)Z(OBJ_PAGE + object) << 8 | Z(OBJ_X + object);
  unsigned right = ((unsigned)R(RIGHT_PAGE) << 8 | R(RIGHT_X)) - at, left = ((unsigned)R(LEFT_PAGE) << 8 | R(LEFT_X)) - at;
  if ((right & 0xffff) - 0x38 < 0x100 - 0x38 && left & 0x8000) {
    put_return(w, sp, 0xf21d);
    Z(4) = object;
    Z(5) = 8;
    Z(6) = 0x38;
    Z(7) = (u8)left;
    T(141);
    return 0;
  }
  T(5);
  Z(4) = object;
  for (u8 y = 1;; y--) {
    T(29);
    int low = table(g, LEFT_X, y) - Z(OBJ_X + object);
    Z(7) = (u8)low;
    u8 pages = table(g, LEFT_PAGE, y) - Z(OBJ_PAGE + object) - (low < 0), entry = table(g, 0xf1f3, y);
    if (pages & 0x80) {
      T(1);
    } else {
      T(8);
      entry = table(g, 0xf1f4, y);
      if (!((u8)(pages - 1) & 0x80)) {
        T(1);
      } else {
        T(13);
        Z(6) = 0x38;
        CALL(0xf21b, entry = part_outside(g, 8, y, entry));
      }
    }
    T(11);
    u8 bits = table(g, 0xf1e3, entry);
    if (bits) return T(7), bits;
    T(4);
    if (UNLIKELY(!y)) return T(6), 0;
    T(2);
  }
}
static u8 outside_y(GAME, u8 object) {
  u8 down = Z(OBJ_Y + object);
  if (Z(OBJ_Y_PAGE + object) == 1 && (u8)(down - 1) < 0xdf) {
    put_return(w, sp, 0xf25f);
    Z(4) = object;
    Z(5) = 4;
    Z(6) = 0x20;
    Z(7) = 0xff - down;
    T(136);
    return 0;
  }
  T(5);
  Z(4) = object;
  for (u8 y = 1;; y--) {
    T(27);
    int low = table(g, 0xf237, y) - Z(OBJ_Y + object);
    Z(7) = (u8)low;
    u8 pages = 1 - Z(OBJ_Y_PAGE + object) - (low < 0), entry = table(g, 0xf234, y);
    if (pages & 0x80) {
      T(1);
    } else {
      T(8);
      entry = table(g, 0xf235, y);
      if (!((u8)(pages - 1) & 0x80)) {
        T(1);
      } else {
        T(13);
        Z(6) = 0x20;
        CALL(0xf25d, entry = part_outside(g, 4, y, entry));
      }
    }
    T(11);
    u8 bits = table(g, 0xf22b, entry);
    if (bits) return T(7), bits;
    T(4);
    if (!y) return T(6), 0;
    T(1);
  }
}

static u8 outside_both(GAME, u8 object) {
  T(20);
  u8 x;
  CALL(0xf1d7, x = outside_x(g, object));
  Z(0) = x >> 4;
  return outside_y(g, object);
}
static void find_outside(GAME, u8 object, u8 kind) {
  T(48);
  push(g, kind);
  u8 y;
  CALL(0xf1c2, y = outside_both(g, object));
  Z(0) |= (u8)(y << 4);
  (void)pop(g);
  R(PLAYER_OFFSCREEN + kind) = Z(0);
}
static void find_outside_from(GAME, u8 x, u8 first, u8 kind) {
  T(10);
  Z(0) = x;
  find_outside(g, x + first, kind);
}
static void player_outside(GAME) {
  T(7);
  find_outside(g, PLAYER, 0);
}
static void fireball_outside(GAME, u8 x) {
  T(13);
  u8 object;
  CALL(0xf189, object = object_of(g, x, 0));
  find_outside(g, object, 2);
}
static void bubble_outside(GAME, u8 x) {
  T(13);
  u8 object;
  CALL(0xf193, object = object_of(g, x, 1));
  find_outside(g, object, 3);
}
static void misc_outside(GAME, u8 x) {
  T(13);
  u8 object;
  CALL(0xf19d, object = object_of(g, x, 2));
  find_outside(g, object, 6);
}
static void enemy_outside(GAME, u8 x) {
  T(7);
  find_outside_from(g, x, ENEMY, 1);
}
static void block_outside(GAME, u8 x) {
  T(4);
  find_outside_from(g, x, BLOCK, 4);
}
