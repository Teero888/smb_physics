/* The console once more, writing down what goes to the sound unit. */
#include "console.h"

typedef struct recording {
  smb_world world; /* first: the console only knows this */
  uint64_t start;
  smb_sound *sound;
} recording;

static void record(smb_world *world, uint16_t address, uint8_t value) {
  recording *r = (recording *)world;
  if (address > 0x4017 || address == 0x4014 || address == 0x4016 || r->sound->count == SMB_SOUND_WRITES) return;
  r->sound->writes[r->sound->count++] = (smb_sound_write){(uint32_t)(world->cycles - r->start), (uint8_t)address, value};
}

#define SMB_RECORD
#define smb_console_init smb_record_init
#define smb_console_begin smb_record_begin
#define smb_console_end smb_record_end
#define smb_console_tick smb_record_tick
#include "console.c"

void smb_world_tick_sound(smb_world *world, const smb_rom *rom, smb_input input, smb_sound *sound) {
  recording r = {.world = *world, .start = world->cycles, .sound = sound};
  sound->count = 0;
  smb_record_tick(&r.world, rom, input);
  *world = r.world;
}
