/* The title screen, the ends of worlds and of the game, and starting levels. */
#include "code.h"

/* Clears RAM up to page 7's byte, but not the stack. */
static void clear_memory(G *g, u8 from) {
  T(7);
  Z(6) = 0;
  u8 y = from;
  for (int x = 7; x >= 0; x--) {
    T(3);
    Z(7) = (u8)x;
    do {
      T(11);
      if (x == 1) {
        T(4);
        if (y < 0x60) T(6), R(0x100 + y) = 0;
        else T(1);
      } else {
        T(7);
        R(Z(7) << 8 | y) = 0;
      }
      y--;
    } while (y != 0xff);
    T(-1);
    T(5);
  }
  T(-1);
  T(6);
}

static u8 area_kind(G *g, u8 pointer) {
  T(20);
  R(AREA_KIND) = pointer >> 5 & 3;
  return R(AREA_KIND);
}

/* Which level it is, from the world and the place in it. */
static u8 find_area(G *g) {
  T(26);
  u8 y = table(g, 0x9cb4, R(WORLD)) + R(AREA_NUMBER);
  return table(g, 0x9cbc, y);
}
void load_area(G *g) {
  T(10);
  u8 pointer;
  CALL(0x9c03, pointer = find_area(g));
  R(AREA_POINTER) = pointer;
  area_kind(g, pointer);
}

/* Finds the level's data and reads its first two bytes. */
static void load_area_data(G *g) {
  T(218);
  u8 y;
  CALL(0x9c25, y = area_kind(g, R(AREA_POINTER)));
  u8 number = R(AREA_POINTER) & 0x1f;
  R(AREA_ADDRESS_LOW) = number;
  y = table(g, 0x9ce0, y) + number;
  Z(ENEMY_DATA) = table(g, 0x9ce4, y);
  Z(ENEMY_DATA + 1) = table(g, 0x9d06, y);
  y = table(g, 0x9d28, R(AREA_KIND)) + number;
  Z(AREA_DATA) = table(g, 0x9d2c, y);
  Z(AREA_DATA + 1) = table(g, 0x9d4e, y);
  u8 a = load(g, AREA_DATA, 0), scenery = a & 7;
  push(g, a);
  if (scenery >= 4) R(BACKGROUND_COLOR) = scenery, scenery = 0, T(6);
  else T(1);
  R(FOREGROUND) = scenery;
  R(ENTRANCE) = a >> 3 & 7;
  R(TIME_SETTING) = a >> 6;
  a = load(g, AREA_DATA, 1);
  g->w->ram[0x100 | (u8)(g->w->sp + 1)] = a;
  pop(g);
  R(GROUND_PATTERN) = a & 0xf;
  R(BACKGROUND) = a >> 4 & 3;
  u8 style = a >> 6;
  if (style == 3) R(CLOUDS) = style, style = 0, T(6);
  else T(1);
  R(LEVEL_STYLE) = style;
  u16 data = pointer(g, AREA_DATA) + 2;
  Z(AREA_DATA) = (u8)data;
  Z(AREA_DATA + 1) = (u8)(data >> 8);
}

static void init_area(G *g) {
  T(12);
  CALL(0x8fe6, clear_memory(g, 0x4b));
  for (int x = 0x21; x >= 0; x--) {
    T(10);
    R(TIMERS + x) = 0;
  }
  T(-1);
  T(121);
  u8 page = R(HALFWAY_PAGE);
  if (R(ENTRANCE_KIND)) page = R(ENTRANCE_PAGE), T(4);
  else T(1);
  R(LEFT_PAGE) = page;
  R(LEVEL_PAGE) = page;
  R(BACKLOADING) = page;
  CALL(0x9007, find_right_edge(g));
  page &= 1;
  u8 high = 0x20;
  if (page) high = 0x24, T(2);
  else T(1);
  R(VRAM_COLUMN_HIGH) = high;
  R(VRAM_COLUMN_LOW) = 0x80;
  R(COLUMN_AT) = (u8)(page << 4);
  R(LEVEL_OBJECT_LENGTH)--;
  R(LEVEL_OBJECT_LENGTH + 1)--;
  R(LEVEL_OBJECT_LENGTH + 2)--;
  R(COLUMN_SETS) = 0xb;
  CALL(0x902f, load_area_data(g));
  bool hard = true;
  if (R(HARD_MODE)) {
    T(1);
  } else {
    T(8);
    u8 world = R(WORLD);
    if (world < 4) {
      T(1);
      hard = false;
    } else {
      T(2);
      if (world > 4) {
        T(1);
      } else {
        T(8);
        hard = R(LEVEL_NUMBER) >= 2;
        if (!hard) T(1);
      }
    }
  }
  if (hard) R(HARD)++, T(6);
  if (R(HALFWAY_PAGE)) R(ENTRANCE) = 2, T(6);
  else T(1);
  Z(AREA_MUSIC) = 0x80;
  R(SCREEN_OFF) = 1;
  R(MODE_TASK)++;
}

static void init_game(G *g) {
  T(10);
  CALL(0x8fd1, clear_memory(g, 0x6f));
  for (int y = 0x1f; y >= 0; y--) {
    T(10);
    R(SOUND + y) = 0;
  }
  T(-1);
  T(12);
  R(DEMO_TIMER) = 0x18;
  CALL(0x8fe1, load_area(g));
  init_area(g);
}

void choose_music(G *g) {
  T(6);
  if (!R(MODE)) return T(8);
  T(8);
  u8 which = 0;
  bool by_area = true;
  if (R(ENTRANCE_KIND) == 2) {
    T(2);
  } else {
    T(10);
    which = 5;
    u8 entrance = R(ENTRANCE);
    if (entrance == 6) {
      T(1);
      by_area = false;
    } else {
      T(4);
      if (entrance == 7) T(1), by_area = false;
    }
  }
  if (by_area) {
    T(10);
    which = R(AREA_KIND);
    if (R(CLOUDS)) which = 4, T(2);
    else T(1);
  }
  T(13);
  Z(AREA_MUSIC) = table(g, 0x90e7, which);
}

static void level_setup(G *g) {
  T(8);
  R(SCREEN_OFF) = 0;
  for (int y = 0; y < 256; y++) {
    T(10);
    R(UPLOAD1 - 1 + y) = 0;
  }
  T(-1);
  T(64);
  R(TIME_IS_UP) = 0;
  R(SKIP_INTRO) = 0;
  R(BACKLOADING) = 0;
  R(BALANCE_PARTNER) = 0xff;
  R(PPU_CONTROL) = (R(PPU_CONTROL) & 0xfe) | (R(LEFT_PAGE) & 1);
  CALL(0x9097, choose_music(g));
  R(SHUFFLE_BY + 2) = 0x38;
  R(SHUFFLE_BY + 1) = 0x48;
  R(SHUFFLE_BY) = 0x58;
  for (int x = 14; x >= 0; x--) {
    T(14);
    R(SPRITES_AT + x) = ROM(0x8fbc + x);
  }
  T(-1);
  T(2);
  for (int y = 3; y >= 0; y--) {
    T(14);
    R(SPRITES + y) = ROM(0x8fcb + y);
  }
  T(-1);
  T(30);
  CALL(0x90bf, T(6));
  CALL(0x90c2, (T(12), R(0x6c9) = 0xff));
  R(SPLIT_SCREEN)++;
  R(MODE_TASK)++;
}
static void game_setup(G *g) {
  T(20);
  R(NEW_TIME) = 1;
  R(PLAYER_SMALL) = 1;
  R(LIVES) = 2;
  R(OTHER_LIVES) = 2;
  level_setup(g);
}

/* ---- title screen ---- */

static void reset_title(G *g) {
  T(26);
  R(MODE) = 0;
  R(MODE_TASK) = 0;
  R(SPLIT_SCREEN) = 0;
  R(SCREEN_OFF)++;
}

static void set_world(G *g, u8 world) {
  T(24);
  R(WORLD) = world;
  R(OTHER_WORLD) = world;
  R(AREA_NUMBER) = 0;
  R(OTHER_AREA_NUMBER) = 0;
}

static void start_game(G *g, u8 buttons) {
  T(6);
  if (!R(DEMO_TIMER)) return T(1), reset_title(g);
  T(4);
  if (buttons & SMB_A) {
    T(10);
    CALL(0x82e3, set_world(g, R(CONTINUE_WORLD)));
  } else {
    T(1);
  }
  T(52);
  CALL(0x82e6, load_area(g));
  R(HIDDEN_1UP)++;
  R(OTHER_HIDDEN_1UP)++;
  R(NEW_TIME)++;
  R(MODE)++;
  R(HARD_MODE) = R(WORLD_SELECT);
  R(MODE_TASK) = 0;
  R(DEMO_TIMER) = 0;
  for (int x = 0x17; x >= 0; x--) {
    T(10);
    R(SCORES + x) = 0;
  }
  T(-1);
  T(6);
}

/* The recorded play. True when it is over. */
static bool play_demo(G *g) {
  T(10);
  u8 step = R(DEMO_STEP);
  if (!R(DEMO_STEP_TIMER)) {
    T(20);
    step++;
    R(DEMO_STEP)++;
    R(DEMO_STEP_TIMER) = table(g, 0x8354, step);
    if (!R(DEMO_STEP_TIMER)) return T(7), true;
  } else {
    T(1);
  }
  T(22);
  R(PADS) = table(g, 0x833f, step);
  R(DEMO_STEP_TIMER)--;
  return false;
}

static void run_menu(G *g) {
  T(14);
  u8 buttons = R(PADS) | R(PADS + 1);
  bool world_select = false, choose = false;
  if (buttons == SMB_START) {
    T(4);
    return start_game(g, buttons);
  }
  T(4);
  if (buttons == (SMB_A | SMB_START)) {
    T(3);
    return start_game(g, buttons);
  }
  T(5);
  if (buttons == SMB_SELECT) {
    T(1);
    choose = true;
  } else {
    T(6);
    if (R(DEMO_TIMER)) {
      T(7);
      if (R(WORLD_SELECT)) {
        T(4);
        if (buttons == SMB_B) T(2), choose = world_select = true;
        else T(1);
      } else {
        T(1);
      }
    } else {
      T(12);
      R(SELECT_TIMER) = buttons;
      bool over;
      CALL(0x8264, over = play_demo(g));
      if (over) return T(1), reset_title(g);
      T(3);
      goto play;
    }
  }
  if (choose) {
    T(6);
    if (!R(DEMO_TIMER)) return T(1), reset_title(g);
    T(12);
    R(DEMO_TIMER) = 0x18;
    if (R(SELECT_TIMER)) {
      T(1);
    } else {
      T(10);
      R(SELECT_TIMER) = 0x10;
      if (!world_select) {
        T(19);
        R(PLAYERS) ^= 1;
        CALL(0x8296, draw_mushroom(g));
      } else {
        T(21);
        R(SELECTED_WORLD) = (R(SELECTED_WORLD) + 1) & 7;
        CALL(0x82a6, set_world(g, R(SELECTED_WORLD)));
        for (int x = 0; x < 6; x++) {
          T(16);
          R(UPLOAD1 - 1 + x) = ROM(0x823f + x);
        }
        T(-1);
        T(10);
        R(UPLOAD1 + 3) = R(WORLD) + 1;
      }
    }
  }
  T(6);
  R(PADS) = 0;
play:
  T(13);
  CALL(0x82c0, run_game(g));
  if (Z(PLAYER_TASK) != 6) return T(8);
  reset_title(g);
}

static void title_mode(G *g) {
  T(10);
  switch (jump_table(g, 0x8234, R(MODE_TASK))) {
  case 0x8fcf: return init_game(g);
  case 0x8567: return run_screen(g);
  case 0x9061: return game_setup(g);
  case 0x8245: return run_menu(g);
  default: LEAVE();
  }
}

static void game_mode(G *g) {
  T(10);
  switch (jump_table(g, 0xaedf, R(MODE_TASK))) {
  case 0x8fe4: return init_area(g);
  case 0x8567: return run_screen(g);
  case 0x9071: return level_setup(g);
  case 0xaeea: return run_game(g);
  default: LEAVE();
  }
}

/* ---- the end of a castle ---- */

static void victory_task_done(G *g) {
  T(12);
  R(MODE_TASK)++;
}

static void setup_victory(G *g) {
  T(17);
  Z(WALK_TO_PAGE) = R(RIGHT_PAGE) + 1;
  Z(EVENT_MUSIC) = E_CASTLE_DONE;
  next_mode_task(g);
}

static void victory_walk(G *g) {
  T(13);
  Z(WALK_CONTROL) = 0;
  u8 walk = 1;
  if (Z(OBJ_PAGE) != Z(WALK_TO_PAGE)) {
    T(1);
  } else {
    T(7);
    if (Z(OBJ_X) >= 0x60) walk = 0, T(1);
  }
  if (walk) T(7), Z(WALK_CONTROL)++;
  T(17);
  CALL(0x83d1, control_player(g, walk));
  if (R(LEFT_PAGE) != Z(WALK_TO_PAGE)) {
    T(35);
    int fraction = R(SCROLL_FRACTION) + 0x80;
    R(SCROLL_FRACTION) = (u8)fraction;
    CALL(0x83e9, scroll_screen(g, 1 + (fraction >> 8)));
    CALL(0x83ec, update_columns(g));
    Z(WALK_CONTROL)++;
  } else {
    T(1);
  }
  T(5);
  if (Z(WALK_CONTROL)) return T(6);
  T(2);
  victory_task_done(g);
}

/* Which message to show now, if any; -1 for the last one being over. */
static int next_message(G *g) {
  T(6);
  if (R(MESSAGE_FRACTION)) return T(2), 0;
  T(6);
  u8 a = R(MESSAGE), world = R(WORLD), y;
  if (!a) {
    T(1);
  } else {
    T(4);
    if (a >= 9) return T(1), 0;
    T(8);
    if (world == 7) {
      T(4);
      if (a < 3) return T(1), 0;
      T(5);
      a--;
    } else {
      T(5);
      if (a < 2) return T(1), 0;
    }
  }
  T(4);
  y = a;
  if (!a) {
    T(6);
    if (R(PLAYER_NUMBER)) y = 1, T(5);
    else T(1);
  } else {
    T(11);
    y++;
    if (world == 7) {
      T(1);
    } else {
      T(6);
      y--;
      if (y >= 4) return T(1), -1;
      T(4);
      if (y >= 3) return T(1), 0;
    }
  }
  T(4);
  if (y == 3) Z(EVENT_MUSIC) = E_VICTORY, T(5);
  else T(1);
  T(10);
  return y + 12;
}
static void victory_messages(G *g) {
  int message = next_message(g);
  if (message >= 0) {
    if (message) R(UPLOAD_FROM) = (u8)message;
    T(24);
    int fraction = R(MESSAGE_FRACTION) + 4;
    R(MESSAGE_FRACTION) = (u8)fraction;
    R(MESSAGE) += fraction >> 8;
  }
  T(2);
  if (message >= 0 && R(MESSAGE) < 7) return T(7);
  T(6);
  R(WORLD_END_TIMER) = 6;
  victory_task_done(g);
}

/* Loses the turn to the other player, if there is one with lives left. False
   if not. */
static bool swap_players(G *g) {
  T(8);
  if (!R(PLAYERS)) return T(7), false;
  T(6);
  if (R(OTHER_LIVES) & 0x80) return T(7), false;
  T(12);
  R(PLAYER_NUMBER) ^= 1;
  for (int x = 6; x >= 0; x--) {
    T(30);
    u8 mine = R(LIVES + x);
    push(g, mine);
    R(LIVES + x) = R(OTHER_LIVES + x);
    R(OTHER_LIVES + x) = pop(g);
  }
  T(-1);
  T(8);
  return true;
}

static void continue_game(G *g) {
  T(47);
  CALL(0x9264, load_area(g));
  R(PLAYER_SMALL) = 1;
  R(NEW_TIME)++;
  R(TIMERS_HELD) = 0;
  R(POWER) = 0;
  Z(PLAYER_TASK) = 0;
  R(MODE_TASK) = 0;
  R(MODE) = 1;
}

static void end_game(G *g) {
  T(13);
  Z(EVENT_MUSIC) = 0x80;
  bool swapped;
  CALL(0x924c, swapped = swap_players(g));
  if (swapped) return T(1), continue_game(g);
  T(30);
  R(CONTINUE_WORLD) = R(WORLD);
  R(MODE_TASK) = 0;
  R(SCREEN_TIMER) = 0;
  R(MODE) = 0;
}

static void end_world(G *g) {
  T(6);
  if (R(WORLD_END_TIMER)) return T(7);
  T(8);
  if (R(WORLD) < 7) {
    T(44);
    R(AREA_NUMBER) = 0;
    R(LEVEL_NUMBER) = 0;
    R(MODE_TASK) = 0;
    R(WORLD)++;
    CALL(0x847b, load_area(g));
    R(NEW_TIME)++;
    R(MODE) = 1;
    return;
  }
  T(13);
  if (!((R(PADS) | R(PADS + 1)) & SMB_B)) return T(7);
  T(24);
  R(WORLD_SELECT) = 1;
  R(LIVES) = 0xff;
  CALL(0x849b, end_game(g));
}

static void victory_task(G *g) {
  T(10);
  switch (jump_table(g, 0x83a3, R(MODE_TASK))) {
  case 0xcfec: return collapse_bridge(g);
  case 0x83b0: return setup_victory(g);
  case 0x83bd: return victory_walk(g);
  case 0x83f6: return victory_messages(g);
  case 0x8461: return end_world(g);
  default: LEAVE();
  }
}
static void victory_mode(G *g) {
  T(12);
  CALL(0x838b, victory_task(g));
  if (R(MODE_TASK)) {
    T(11);
    Z(OBJECT) = 0;
    CALL(0x8397, run_enemy(g, 0));
  } else {
    T(1);
  }
  T(9);
  CALL(0x839a, locate_player(g));
  draw_player(g);
}

/* ---- losing ---- */

void lose_life(G *g) {
  T(25);
  R(SCREEN_OFF)++;
  R(SPLIT_SCREEN) = 0;
  Z(EVENT_MUSIC) = 0x80;
  if (--R(LIVES) & 0x80) {
    T(18);
    R(MODE_TASK) = 0;
    R(MODE) = 3;
    return;
  }
  T(54);
  u8 x = (u8)(R(WORLD) << 1);
  if (R(LEVEL_NUMBER) & 2) x++, T(2);
  else T(1);
  u8 page = table(g, 0x91bd, x);
  if (R(LEVEL_NUMBER) & 1) T(1);
  else page >>= 4, T(8);
  page &= 0xf;
  if (page == R(LEFT_PAGE)) {
    T(-1);
  } else if (page < R(LEFT_PAGE)) {
    T(1);
  } else {
    page = 0;
    T(2);
  }
  R(HALFWAY_PAGE) = page;
  CALL(0x9212, swap_players(g));
  continue_game(g);
}

static void setup_game_over(G *g) {
  T(33);
  R(SCREEN_TASK) = 0;
  R(SPLIT_SCREEN) = 0;
  Z(EVENT_MUSIC) = E_GAME_OVER;
  R(SCREEN_OFF)++;
  R(MODE_TASK)++;
}
static void run_game_over(G *g) {
  T(14);
  R(SCREEN_OFF) = 0;
  if (R(PADS) & SMB_START) return T(1), end_game(g);
  T(6);
  if (R(SCREEN_TIMER)) return T(7);
  end_game(g);
}
static void game_over_mode(G *g) {
  T(10);
  switch (jump_table(g, 0x921b, R(MODE_TASK))) {
  case 0x9224: return setup_game_over(g);
  case 0x8567: return run_screen(g);
  case 0x9237: return run_game_over(g);
  default: LEAVE();
  }
}

void run_mode(G *g) {
  T(10);
  switch (jump_table(g, 0x8215, R(MODE))) {
  case 0x8231: return title_mode(g);
  case 0xaedc: return game_mode(g);
  case 0x838b: return victory_mode(g);
  case 0x9218: return game_over_mode(g);
  default: LEAVE();
  }
}
