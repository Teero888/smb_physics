/* The console once more, with inputs that change within a frame, writing down
   what goes to the sound unit, and drawing. */
#include "console.h"

typedef struct full {
  smb_world world; /* first: the console only knows this */
  uint64_t start;
  smb_sound *sound;
  const smb_input *inputs;
  int count, used;
  /* What the picture takes beyond what the game can tell of it. */
  smb_picture *picture;
  uint8_t color, color_now, color_before; /* of the tile fetched, and the two on their way out */
  struct sprite { uint8_t x, look, low, high; } coming[8], shown[8];
  int coming_count, shown_count;
} full;

static void record(smb_world *world, uint16_t address, uint8_t value) {
  full *f = (full *)world;
  if (!f->sound || address > 0x4017 || address == 0x4014 || address == 0x4016 || f->sound->count == SMB_SOUND_WRITES) return;
  f->sound->writes[f->sound->count++] = (smb_sound_write){(uint32_t)(world->cycles - f->start), (uint8_t)address, value};
}

/* The pads show what is held for as long as the game asks them to, and keep the
   last of it: then they are taken. */
static void take_pads(smb_world *world, bool taken) {
  full *f = (full *)world;
  const smb_input *now = &f->inputs[f->used < f->count ? f->used : f->count - 1];
  world->pad[0] = now->pad[0];
  world->pad[1] = now->pad[1];
  f->used += taken;
}

typedef struct mark { int used, count; } mark;
static mark get_mark(const smb_world *world) {
  const full *f = (const full *)world;
  return (mark){f->used, f->sound ? f->sound->count : 0};
}
static void go_back(smb_world *world, mark to) {
  full *f = (full *)world;
  f->used = to.used;
  if (f->sound) f->sound->count = to.count;
}

static inline void picture_color(smb_world *world) {
  uint16_t v = world->v;
  uint8_t four = world->vram[(0x3c0 | (v & 0xc00) | (v >> 4 & 0x38) | (v >> 2 & 7)) & 0x7ff];
  ((full *)world)->color = four >> ((v >> 4 & 4) | (v & 2)) & 3;
}

static inline void picture_tile(smb_world *world) {
  full *f = (full *)world;
  f->color_before = f->color_now;
  f->color_now = f->color;
}

static inline void picture_line(smb_world *world) {
  full *f = (full *)world;
  for (int i = 0; i < f->coming_count; i++) f->shown[i] = f->coming[i];
  f->shown_count = f->coming_count;
  f->coming_count = 0;
}

static inline void picture_sprite(smb_world *world, const smb_rom *rom, const uint8_t *sprite, uint16_t address) {
  full *f = (full *)world;
  if (sprite && f->coming_count < 8)
    f->coming[f->coming_count++] = (struct sprite){sprite[3], sprite[2], rom->chr[address & 0x1fff], rom->chr[(address + 8) & 0x1fff]};
}

static void picture_dot(smb_world *world, int32_t line, int32_t dot) {
  full *f = (full *)world;
  if (!f->picture) return;
  uint8_t at = 0; /* in the palette */
  if (!world->rendering && (world->v & 0x3f00) == 0x3f00) {
    at = world->v & 0x1f;
  } else {
    if (world->mask & 8 && (dot > 8 || world->mask & 2)) {
      unsigned bit = 15 - world->fine_x;
      uint8_t dots = (uint8_t)((world->shift_low >> bit & 1) | (world->shift_high >> bit & 1) << 1);
      if (dots) at = (uint8_t)((((dot - 1) & 7) + world->fine_x < 8 ? f->color_before : f->color_now) << 2 | dots);
    }
    if (world->mask & 0x10 && (dot > 8 || world->mask & 4)) {
      for (int i = 0; i < f->shown_count; i++) {
        const struct sprite *s = &f->shown[i];
        int column = dot - 1 - s->x;
        if (column < 0 || column > 7) continue;
        if (!(s->look & 0x40)) column = 7 - column;
        uint8_t dots = (uint8_t)((s->low >> column & 1) | (s->high >> column & 1) << 1);
        if (!dots) continue;
        if (!at || !(s->look & 0x20)) at = (uint8_t)(0x10 | (s->look & 3) << 2 | dots);
        break;
      }
    }
  }
  if ((at & 0x13) == 0x10) at &= 0xf;
  f->picture->dots[line][dot - 1] = (uint16_t)((world->palette[at] & (world->mask & 1 ? 0x30 : 0x3f)) | (world->mask & 0xe0) << 1);
}

#define PICTURE(c) (((full *)(c))->picture != NULL)
#define PICTURE_TILE(c) picture_tile(c)
#define PICTURE_COLOR(c) picture_color(c)
#define PICTURE_SPRITE(c, rom, sprite, address) picture_sprite(c, rom, sprite, address)
#define PICTURE_LINE(c) picture_line(c)
#define PICTURE_DOT(c, line, dot) picture_dot(c, line, dot)

#define SMB_FULL
#define SMB_MARKS
#define smb_console_init smb_full_init
#define smb_console_begin smb_full_begin
#define smb_console_end smb_full_end
#define smb_console_tick smb_full_tick
#define smb_console_catch_up smb_full_catch_up
#include "console.c"

int smb_world_tick_full(smb_world *world, const smb_rom *rom, const smb_input *inputs, int count, smb_sound *sound,
                        smb_picture *picture) {
  full f = {.world = *world, .start = world->cycles, .sound = sound, .inputs = inputs, .count = count};
  if (sound) sound->count = 0;
  if (picture) { /* what is left of the last one is not this one's */
    smb_full_catch_up(&f.world, rom);
    f.picture = picture;
  }
  smb_full_tick(&f.world, rom, inputs[0]);
  *world = f.world;
  if (picture) smb_full_catch_up(&f.world, rom);
  return f.used;
}
