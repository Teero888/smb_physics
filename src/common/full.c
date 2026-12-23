/* The console once more, with inputs that change within a frame, and writing
   down what goes to the sound unit. */
#include "console.h"

typedef struct full {
  smb_world world; /* first: the console only knows this */
  uint64_t start;
  smb_sound *sound;
  const smb_input *inputs;
  int count, used;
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

#define SMB_FULL
#define SMB_MARKS
#define smb_console_init smb_full_init
#define smb_console_begin smb_full_begin
#define smb_console_end smb_full_end
#define smb_console_tick smb_full_tick
#define smb_console_catch_up smb_full_catch_up
#include "console.c"

int smb_world_tick_full(smb_world *world, const smb_rom *rom, const smb_input *inputs, int count, smb_sound *sound) {
  full f = {.world = *world, .start = world->cycles, .sound = sound, .inputs = inputs, .count = count};
  if (sound) sound->count = 0;
  smb_full_tick(&f.world, rom, inputs[0]);
  *world = f.world;
  return f.used;
}
