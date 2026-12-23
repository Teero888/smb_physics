#ifndef SMB_REFERENCE_RAM_H
#define SMB_REFERENCE_RAM_H

/*
 * Where the game keeps things. RAM stays one array on purpose: the game
 * indexes across the borders of its variables, and movies make use of that.
 */

/* Things that move come in one list, each property in an array over it. */
enum {
  PLAYER = 0,
  ENEMY = 1, /* six; the last is for power-ups, the flag and the like */
  FIREBALL = 7, /* two */
  BLOCK = 9,    /* bumped blocks and their pieces: four */
  MISC = 13,    /* hammers and coins: nine */
  BUBBLE = 22,  /* three */
};
enum {
  OBJ_DIRECTION = 0x45, /* 1 right, 2 left */
  OBJ_X_SPEED = 0x57,
  OBJ_PAGE = 0x6d,
  OBJ_X = 0x86,
  OBJ_Y_SPEED = 0x9f,
  OBJ_Y_PAGE = 0xb5, /* 1 on the screen, 0 above it */
  OBJ_Y = 0xce,
  OBJ_X_FRACTION = 0x400,
  OBJ_Y_FRACTION = 0x416,
  OBJ_Y_FORCE = 0x433,
  OBJ_COLLISION = 0x490,
  OBJ_BOX_KIND = 0x499,
  MISC_BOX_KIND = 0x4a2, /* blocks have none */
  OBJ_BOX = 0x4ac, /* left, top, right, bottom */
};

/* The zero page. The first bytes are scratch. */
enum {
  OBJECT = 0x08, /* the object being worked on */
  FRAME = 0x09,
  AB_BUTTONS = 0x0a,
  UP_DOWN = 0x0b,
  LEFT_RIGHT = 0x0c,
  AB_BEFORE = 0x0d,
  PLAYER_TASK = 0x0e,
  ENEMY_ACTIVE = 0x0f,
  ENEMY_KIND = 0x16,
  PLAYER_STATE = 0x1d, /* 0 ground, 1 jump, 2 fall, 3 climb */
  ENEMY_STATE = 0x1e,
  FIREBALL_STATE = 0x24,
  BLOCK_STATE = 0x26,
  MISC_STATE = 0x2a,
  PLAYER_FACING = 0x33,
  WALK_TO_PAGE = 0x34,
  FIREBAR_DIRECTION = 0x34,
  WALK_CONTROL = 0x35,
  POWER_UP_KIND = 0x39,
  FIREBALL_BOUNCING = 0x3a,
  HAMMER_BRO_JUMP_TIMER = 0x3c,
  /* properties enemies use for other things */
  ENEMY_VAR_1 = 0x58, /* the X speed */
  ENEMY_VAR_2 = 0xa0, /* the Y speed */
  AREA_DATA = 0xe7,
  ENEMY_DATA = 0xe9,
  NOTE_LENGTH_BASE = 0xf0,
  SQUARE1_PLAYING = 0xf1,
  SQUARE2_PLAYING = 0xf2,
  NOISE_PLAYING = 0xf3,
  AREA_MUSIC_PLAYING = 0xf4,
  MUSIC_DATA = 0xf5,
  MUSIC_SQUARE2_AT = 0xf7,
  MUSIC_SQUARE1_AT = 0xf8,
  MUSIC_TRIANGLE_AT = 0xf9,
  PAUSE_SOUND = 0xfa, /* sounds to start */
  AREA_MUSIC = 0xfb,
  EVENT_MUSIC = 0xfc,
  NOISE_SOUND = 0xfd,
  SQUARE2_SOUND = 0xfe,
  SQUARE1_SOUND = 0xff,
};

/* The unused end of the stack. */
enum {
  ENEMY_FLIP = 0x109,
  FLAG_SCORE_Y = 0x10d,
  FLAG_SCORE_FRACTION = 0x10e,
  FLAG_SCORE = 0x10f,
  FLOATEY_KIND = 0x110, /* the scores that float up */
  FLOATEY_X = 0x117,
  FLOATEY_Y = 0x11e,
  SHELL_CHAIN = 0x125,
  FLOATEY_TIMER = 0x12c,
  DIGIT_CHANGE = 0x134,
};

enum {
  SPRITES = 0x200, /* four bytes each: Y, tile, attributes, X */
  SPRITE_Y = 0x200,
  SPRITE_TILE = 0x201,
  SPRITE_LOOK = 0x202,
  SPRITE_X = 0x203,
  UPLOAD1_AT = 0x300, /* what to write to picture memory */
  UPLOAD1 = 0x301,
  UPLOAD2_AT = 0x340,
  UPLOAD2 = 0x341,
};

enum {
  BOWSER_BODY = 0x363,
  BOWSER_FEET = 0x364,
  BOWSER_SPEED = 0x365,
  BOWSER_START_X = 0x366,
  BOWSER_FLAME_CONTROL = 0x367,
  BOWSER_FRONT = 0x368,
  BRIDGE_STEP = 0x369,
  BOWSER_HALF = 0x36a,
  FIREBAR_SPEED = 0x388,
  VINE_COUNT = 0x398,
  VINE_HEIGHT = 0x399,
  VINE_OBJECT_AT = 0x39a,
  VINE_START_Y = 0x39d,
  BALANCE_PARTNER = 0x3a0,
  PLATFORM_SCROLL = 0x3a1,
  PLATFORM_TOUCHED = 0x3a2,
  HAMMER_TIMER = 0x3a2,
  /* on the screen: by kind of object, not by object */
  PLAYER_SCREEN_X = 0x3ad,
  ENEMY_SCREEN_X = 0x3ae,
  FIREBALL_SCREEN_X = 0x3af,
  BUBBLE_SCREEN_X = 0x3b0,
  BLOCK_SCREEN_X = 0x3b1,
  MISC_SCREEN_X = 0x3b3,
  PLAYER_SCREEN_Y = 0x3b8,
  ENEMY_SCREEN_Y = 0x3b9,
  FIREBALL_SCREEN_Y = 0x3ba,
  BUBBLE_SCREEN_Y = 0x3bb,
  BLOCK_SCREEN_Y = 0x3bc,
  MISC_SCREEN_Y = 0x3be,
  PLAYER_LOOK = 0x3c4,
  ENEMY_LOOK = 0x3c5,
  PLAYER_OFFSCREEN = 0x3d0, /* a bit for each part that is off the screen */
  ENEMY_OFFSCREEN = 0x3d1,
  FIREBALL_OFFSCREEN = 0x3d2,
  BUBBLE_OFFSCREEN = 0x3d3,
  BLOCK_OFFSCREEN = 0x3d4,
  MISC_OFFSCREEN = 0x3d6,
  ENEMY_OUTSIDE = 0x3d8,
  BLOCK_START_Y = 0x3e4,
  BLOCK_COLUMN = 0x3e6,
  BLOCK_TILE = 0x3e8,
  BLOCK_PAGE2 = 0x3ea,
  BLOCK_REPLACE = 0x3ec,
  BLOCK_WHICH = 0x3ee,
  BLOCK_COUNTER = 0x3f0,
  BLOCK_START_X = 0x3f1,
  ATTRIBUTES = 0x3f9,
  /* properties enemies use for other things */
  ENEMY_VAR_3 = 0x401, /* the X fraction */
  ENEMY_VAR_4 = 0x417, /* the Y fraction */
  ENEMY_VAR_5 = 0x434, /* the Y force */
  MAX_LEFT_SPEED = 0x450,
  MAX_RIGHT_SPEED = 0x456,
  CANNON_AT = 0x46a, /* whirlpools use the same */
  CANNON_PAGE = 0x46b,
  CANNON_X = 0x471,
  CANNON_Y = 0x477,
  CANNON_TIMER = 0x47d,
  BOWSER_HIT_POINTS = 0x483,
  STOMP_CHAIN = 0x484,
  LEVEL_1 = 0x500, /* what the blocks near the screen are, 13 rows of 16 */
  LEVEL_2 = 0x5d0,
};

enum {
  COLUMN_AT = 0x6a0,
  COLUMN = 0x6a1, /* the 13 blocks being built */
  HAMMER_OWNER = 0x6ae,
  COIN_AT = 0x6b7,
  BRICK_COIN_FLAG = 0x6bc,
  MISC_COLLIDED = 0x6be,
  FRENZY = 0x6cb, /* enemies that keep coming */
  HARD = 0x6cc,   /* from 5-3 on */
  FRENZY_NEXT = 0x6cd,
  FIREBALL_COUNT = 0x6ce,
  DUPLICATE_OF = 0x6cf,
  LAKITU_TIMER = 0x6d1,
  GROUP_SIZE = 0x6d3,
  COLOR_ROTATION = 0x6d4,
  PLAYER_TILES = 0x6d5,
  WARP_ZONE = 0x6d6,
  FIREWORKS = 0x6d7,
  LOOP_CORRECT = 0x6d9,
  LOOP_PASSES = 0x6da,
  SPRING_FORCE = 0x6db,
  SWIM_RANGE = 0x6dc,
  FLYING_FILTER = 0x6dd,
  CHANGE_AREA_TIMER = 0x6de,
  SHUFFLE_AT = 0x6e0,
  SHUFFLE_BY = 0x6e1,
  SPRITES_AT = 0x6e4, /* where each object draws its sprites */
  ENEMY_SPRITES_AT = 0x6e5,
  BLOCK_SPRITES_AT = 0x6ec,
  BUBBLE_SPRITES_AT = 0x6ee,
  FIREBALL_SPRITES_AT = 0x6f1,
  MISC_SPRITES_AT = 0x6f3,
  PADS = 0x6fc,
  PLAYER_SCROLL = 0x6ff,
};

enum {
  PLAYER_SPEED = 0x700, /* without its sign */
  FRICTION_HIGH = 0x701,
  FRICTION_LOW = 0x702,
  RUNNING_SPEED = 0x703,
  SWIMMING = 0x704,
  PLAYER_X_FORCE = 0x705,
  JUMP_CUT_HEIGHT = 0x706,
  JUMP_START_Y_PAGE = 0x707,
  JUMP_START_Y = 0x708,
  GRAVITY = 0x709,
  GRAVITY_DOWN = 0x70a,
  SIZE_CHANGING = 0x70b,
  PLAYER_STEP_TIME = 0x70c,
  PLAYER_STEP = 0x70d,
  SPRING_STEP = 0x70e,
  FLAGPOLE_Y = 0x70f,
  ENTRANCE = 0x710,
  THROW_TIMER = 0x711,
  DEATH_MUSIC_ON = 0x712,
  FLAGPOLE_SOUND = 0x713,
  CROUCHING = 0x714,
  TIME_SETTING = 0x715,
  COLLISION_OFF = 0x716,
  DEMO_STEP = 0x717,
  DEMO_STEP_TIMER = 0x718,
  MESSAGE = 0x719,
  LEFT_PAGE = 0x71a, /* the edges of the screen */
  RIGHT_PAGE = 0x71b,
  LEFT_X = 0x71c,
  RIGHT_X = 0x71d,
  COLUMN_SETS = 0x71e,
  LEVEL_TASK = 0x71f,
  VRAM_COLUMN_HIGH = 0x720,
  VRAM_COLUMN_LOW = 0x721,
  SPLIT_SCREEN = 0x722, /* wait for sprite 0 */
  SCROLL_LOCK = 0x723,
  LEVEL_PAGE = 0x725, /* where the level is being built */
  LEVEL_COLUMN = 0x726,
  GROUND_PATTERN = 0x727,
  BACKLOADING = 0x728,
  BEHIND_LEVEL = 0x729,
  LEVEL_DATA_PAGE = 0x72a,
  LEVEL_DATA_PAGE_SET = 0x72b,
  LEVEL_DATA_AT = 0x72c,
  LEVEL_OBJECT_AT = 0x72d,
  LEVEL_OBJECT_LENGTH = 0x730,
  LEVEL_STYLE = 0x733,
  STAIRS_AT = 0x734,
  LEVEL_OBJECT_HEIGHT = 0x735,
  LEDGE_HALF = 0x736,
  ENEMY_DATA_AT = 0x739,
  ENEMY_DATA_PAGE = 0x73a,
  ENEMY_DATA_PAGE_SET = 0x73b,
  SCREEN_TASK = 0x73c,
  SCROLL_COUNT = 0x73d,
  SCROLL_X = 0x73f,
  SCROLL_Y = 0x740,
  FOREGROUND = 0x741,
  BACKGROUND = 0x742,
  CLOUDS = 0x743,
  BACKGROUND_COLOR = 0x744,
  LOOP_COMMAND = 0x745,
  FLAG_TASK = 0x746,
  TIMERS_HELD = 0x747,
  COINS_TO_1UP = 0x748,
  MESSAGE_FRACTION = 0x749,
  PADS_HELD = 0x74a,
  AREA_KIND = 0x74e, /* 0 water, 1 ground, 2 underground, 3 castle */
  AREA_ADDRESS_LOW = 0x74f,
  AREA_POINTER = 0x750,
  ENTRANCE_PAGE = 0x751,
  ENTRANCE_KIND = 0x752,
  PLAYER_NUMBER = 0x753,
  PLAYER_SMALL = 0x754,
  SCROLL_PLAYER_X = 0x755,
  POWER = 0x756, /* 0 small, 1 big, 2 fire */
  NEW_TIME = 0x757,
  PADS_OVERRIDE = 0x758,
  TIME_IS_UP = 0x759,
  LIVES = 0x75a, /* seven bytes for the player on the screen */
  HALFWAY_PAGE = 0x75b,
  LEVEL_NUMBER = 0x75c,
  HIDDEN_1UP = 0x75d,
  COINS = 0x75e,
  WORLD = 0x75f,
  AREA_NUMBER = 0x760,
  OTHER_LIVES = 0x761, /* and for the other one */
  OTHER_HIDDEN_1UP = 0x764,
  OTHER_WORLD = 0x766,
  OTHER_AREA_NUMBER = 0x767,
  SCROLL_FRACTION = 0x768,
  SKIP_INTRO = 0x769,
  HARD_MODE = 0x76a, /* the second round */
  SELECTED_WORLD = 0x76b,
  MODE = 0x770, /* 0 title, 1 game, 2 victory, 3 game over */
  MODE_TASK = 0x772,
  UPLOAD_FROM = 0x773,
  SCREEN_OFF = 0x774,
  SCROLL_BY = 0x775,
  PAUSED = 0x776,
  PAUSE_TIMER = 0x777,
  PPU_CONTROL = 0x778,
  PPU_MASK = 0x779,
  PLAYERS = 0x77a,
};

/* Timers: the first ones run every frame, the later ones every 21st. */
enum {
  TIMERS_SLOW = 0x77f,
  TIMERS = 0x780,
  SELECT_TIMER = 0x780,
  STEP_TIMER = 0x781,
  JUMP_TIMER = 0x782,
  RUNNING_TIMER = 0x783,
  BUMP_TIMER = 0x784,
  SIDE_TIMER = 0x785,
  SPRING_TIMER = 0x786,
  CLOCK_TIMER = 0x787,
  CLIMB_TIMER = 0x789,
  ENEMY_TIMER = 0x78a,
  FRENZY_TIMER = 0x78f,
  FLAME_TIMER = 0x790,
  STOMP_TIMER = 0x791,
  BUBBLE_TIMER = 0x792,
  SCROLL_TIMER = 0x795,
  ENEMY_SLOW_TIMER = 0x796,
  BRICK_COIN_TIMER = 0x79d,
  INJURY_TIMER = 0x79e,
  STAR_TIMER = 0x79f,
  SCREEN_TIMER = 0x7a0,
  WORLD_END_TIMER = 0x7a1,
  DEMO_TIMER = 0x7a2,
  RANDOM = 0x7a7, /* seven bytes, shifted every frame */
};

enum {
  SOUND = 0x7b0, /* the sound player's own */
  MUSIC_NOISE_AT = 0x7b0,
  EVENT_MUSIC_PLAYING = 0x7b1,
  PAUSE_PLAYING = 0x7b2,
  SQUARE2_LENGTH = 0x7b3,
  SQUARE2_COUNTER = 0x7b4,
  SQUARE2_ENVELOPE = 0x7b5,
  SQUARE1_COUNTER = 0x7b6,
  SQUARE1_ENVELOPE = 0x7b7,
  TRIANGLE_LENGTH = 0x7b8,
  TRIANGLE_COUNTER = 0x7b9,
  NOISE_COUNTER = 0x7ba,
  SQUARE1_SFX_COUNTER = 0x7bb,
  SQUARE2_SFX_COUNTER = 0x7bd,
  SFX_COUNTER = 0x7be,
  NOISE_SFX_COUNTER = 0x7bf,
  DAC_COUNTER = 0x7c0,
  MUSIC_NOISE_START = 0x7c1,
  NOTE_LENGTH_OFFSET = 0x7c4,
  AREA_MUSIC_AFTER = 0x7c5,
  PAUSE_MODE = 0x7c6,
  GROUND_MUSIC_AT = 0x7c7,
  ALT_CONTROL = 0x7ca,
};

/* Decimal digits, one to a byte. */
enum {
  TOP_SCORE = 0x7d7,
  SCORES = 0x7dd,
  CLOCK = 0x7f8,
  WORLD_SELECT = 0x7fc,
  CONTINUE_WORLD = 0x7fd,
  BOOTED = 0x7ff,
};

/* What an enemy slot can hold. */
enum {
  GREEN_KOOPA = 0x00,
  BUZZY_BEETLE = 0x02,
  RED_KOOPA = 0x03,
  HAMMER_BRO = 0x05,
  GOOMBA = 0x06,
  BLOOPER = 0x07,
  BULLET_BILL = 0x08,
  TALL = 0x09, /* the kinds from here on are drawn higher */
  GREY_CHEEP = 0x0a,
  RED_CHEEP = 0x0b,
  PODOBOO = 0x0c,
  PIRANHA = 0x0d,
  GREEN_PARATROOPA_JUMP = 0x0e,
  RED_PARATROOPA = 0x0f,
  GREEN_PARATROOPA_FLY = 0x10,
  LAKITU = 0x11,
  SPINY = 0x12,
  FLYING_CHEEP = 0x14,
  BOWSER_FLAME = 0x15,
  FIREWORK = 0x16,
  BULLET_CHEEP_FRENZY = 0x17,
  STOP_FRENZY = 0x18,
  BOWSER = 0x2d,
  POWER_UP = 0x2e,
  VINE = 0x2f,
  FLAGPOLE_FLAG = 0x30,
  STAR_FLAG = 0x31,
  SPRING = 0x32,
  CANNON_BULLET = 0x33,
  RETAINER = 0x35,
};

/* Bits of the sound queues. */
enum {
  S1_SMALL_JUMP = 0x80,
  S1_FLAGPOLE = 0x40,
  S1_FIREBALL = 0x20,
  S1_PIPE = 0x10, /* and being hurt */
  S1_SMACK = 0x08,
  S1_STOMP = 0x04, /* and swimming */
  S1_BUMP = 0x02,
  S1_BIG_JUMP = 0x01,
  S2_BOWSER_FALL = 0x80,
  S2_1UP = 0x40,
  S2_POWER_UP_GRAB = 0x20,
  S2_TIMER_TICK = 0x10,
  S2_BLAST = 0x08,
  S2_VINE = 0x04,
  S2_POWER_UP_APPEARS = 0x02,
  S2_COIN = 0x01,
  N_FLAME = 0x02,
  N_BRICK = 0x01,
  M_STAR = 0x40,
  M_PIPE_INTRO = 0x20,
  M_CLOUD = 0x10,
  M_CASTLE = 0x08,
  M_UNDERGROUND = 0x04,
  M_WATER = 0x02,
  M_GROUND = 0x01,
  E_HURRY = 0x40,
  E_LEVEL_DONE = 0x20,
  E_ALT_GAME_OVER = 0x10,
  E_CASTLE_DONE = 0x08,
  E_VICTORY = 0x04,
  E_GAME_OVER = 0x02,
  E_DEATH = 0x01,
};

#endif
