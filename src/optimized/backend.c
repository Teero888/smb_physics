/* The interface. */

const char *smb_backend(void) { return "optimized"; }

void smb_world_init(smb_world *world, const smb_rom *rom, const uint8_t *ram) { smb_console_init(world, rom, ram); }

#ifdef SMB_STATS /* for the tools: how many frames ran here, and how many not */
long smb_stats[2];
#define COUNT(which) (smb_stats[which]++)
#else
#define COUNT(which) ((void)0)
#endif

/* What a frame changes that running it once more would not change alike: all
   but picture memory. */
typedef struct saved {
  u8 ram[0x900]; /* and the sprites */
  u8 rest[sizeof(smb_world) - offsetof(smb_world, palette)];
} saved;

void smb_world_tick(smb_world *world, const smb_rom *rom, smb_input input) {
  if (!input.reset && ordinary(world)) {
    saved before;
    memcpy(before.ram, world->ram, sizeof before.ram);
    memcpy(before.rest, world->palette, sizeof before.rest);
    world->pad[0] = input.pad[0];
    world->pad[1] = input.pad[1];
    world->late_count = 0;
    if (LIKELY(run_frame(world, rom))) {
      COUNT(0);
      return;
    }
    memcpy(world->ram, before.ram, sizeof before.ram);
    memcpy(world->palette, before.rest, sizeof before.rest);
  }
  COUNT(1);
  smb_console_tick(world, rom, input);
}
