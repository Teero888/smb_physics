/* Leaves recorded movies at random places and plays on with random buttons,
   the backend and the console side by side. Every tick has to end alike.
   --poke also throws random bytes at the memory, which leads the game into
   places where no player gets.

     smb_check_random [--poke] ROM ROLLOUTS THREADS SEED TRACE... */
#define _POSIX_C_SOURCE 200809L
#include "../src/common/console.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct movie {
  const char *name;
  smb_input *inputs;
  smb_world *stops; /* the world at every STOP ticks */
  int ticks, stop_count;
} movie;
enum { STOP = 100, LONGEST = 1200 };

static smb_rom rom;
static movie *movies;
static int movie_count;
static bool poke;
static uint64_t seed;
static int rollouts;
static atomic_int next_rollout, bad;
static atomic_llong ticks_done;

static uint64_t draw(uint64_t *state) { /* splitmix64 */
  uint64_t z = (*state += 0x9e3779b97f4a7c15u);
  z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9u;
  z = (z ^ z >> 27) * 0x94d049bb133111ebu;
  return z ^ z >> 31;
}

static bool load_movie(movie *m, const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) return perror(path), false;
  static uint8_t head[12 + 0x800];
  if (fread(head, 1, sizeof head, f) != sizeof head || memcmp(head, "SMBT\1", 5)) return fclose(f), false;
  int room = 0;
  m->name = path;
  for (uint8_t p[16]; fread(p, 1, 16, f) == 16;) {
    if (m->ticks == room) m->inputs = realloc(m->inputs, sizeof(smb_input) * (size_t)(room = room * 2 + 4096));
    if (p[8] & 2) break;
    m->inputs[m->ticks++] = (smb_input){{p[9], p[10]}, p[8] == 1};
    if (fseek(f, (p[12] | p[13] << 8) * 3, SEEK_CUR)) break;
  }
  fclose(f);
  m->stop_count = m->ticks / STOP + 1;
  m->stops = malloc(sizeof(smb_world) * (size_t)m->stop_count);
  smb_world w;
  smb_world_init(&w, &rom, head + 12);
  for (int i = 0; i < m->ticks; i++) {
    if (i % STOP == 0) m->stops[i / STOP] = w;
    smb_world_tick(&w, &rom, m->inputs[i]);
  }
  if (m->ticks % STOP == 0) m->stops[m->ticks / STOP] = w;
  return true;
}

/* What anything could ever notice: all but registers and latches that are
   written before they are read again. */
static const char *difference(const smb_world *first, const smb_world *second) {
  smb_world x = *first, y = *second, *a = &x, *b = &y;
  smb_console_catch_up(a, &rom);
  smb_console_catch_up(b, &rom);
#define SAME(field) \
  if (memcmp(&a->field, &b->field, sizeof a->field)) return #field;
  SAME(ram) SAME(oam) SAME(vram) SAME(palette) SAME(cycles) SAME(dot) SAME(next) SAME(event) SAME(pc) SAME(sp)
  SAME(jammed) SAME(nmi_line) SAME(nmi_last) SAME(nmi_need) SAME(nmi_ready) SAME(nmi_active) SAME(dma) SAME(odd)
  SAME(vblank) SAME(no_vblank) SAME(hit) SAME(control) SAME(mask) SAME(oam_address) SAME(second_write) SAME(fine_x)
  SAME(t) SAME(rendering) SAME(rendering_last) SAME(shift) SAME(strobe) SAME(drawn) SAME(frame_ended) SAME(frame_late) SAME(held) SAME(polled)
  SAME(read_pads) SAME(overflow) SAME(second) SAME(copied) SAME(sprite_at) SAME(sprite_byte) SAME(zero_visible)
  SAME(frame) SAME(interruptible) SAME(irq_last) SAME(irq_ready) SAME(busy) SAME(sound_time) SAME(sequence_start) SAME(step)
  SAME(step_block) SAME(sequence_wait) SAME(five_steps) SAME(no_frame_irq) SAME(frame_flag) SAME(frame_irq) SAME(length)
  SAME(enabled) SAME(reloads) SAME(halted) SAME(halted_next) SAME(sample_timer) SAME(sample_bits) SAME(sample_irq)
  SAME(sample_left) SAME(sample_on)
  if (a->pc == 0x8057) {
    SAME(bus_ppu) SAME(bus_age)
  } else if (a->pc < 0x8178 || a->pc > 0x8181) { /* the interrupt's end gets them all anew */
    SAME(a) SAME(x) SAME(y) SAME(p)
  }
  return NULL;
}

static void rollout(int number) {
  uint64_t state = seed * 1000003u + (uint64_t)number;
  const movie *m = &movies[draw(&state) % (uint64_t)movie_count];
  int at = (int)(draw(&state) % (uint64_t)m->ticks);
  smb_world a = m->stops[at / STOP];
  for (int i = at / STOP * STOP; i < at; i++) smb_world_tick(&a, &rom, m->inputs[i]);
  int length = 60 + (int)(draw(&state) % LONGEST), hold = 0, style = (int)(draw(&state) % 4);
  smb_input input = {{0, 0}, false};
  smb_world b = a;
  for (int i = 0; i < length; i++) {
    if (!hold--) {
      uint64_t r = draw(&state);
      hold = (int)(r >> 40) % (style ? 30 : 3);
      input.pad[0] = (uint8_t)r;
      if (style) input.pad[0] &= (uint8_t)~(SMB_SELECT | (r >> 16 & 31 ? SMB_START : 0));
      if (style == 2) input.pad[0] = (uint8_t)((input.pad[0] | SMB_RIGHT | SMB_B) & ~(SMB_LEFT | SMB_DOWN));
      input.pad[1] = r >> 24 & 7 ? 0 : (uint8_t)(r >> 8);
      input.reset = !(r >> 32 & 0xff) && !style;
    }
    if (poke && draw(&state) % 40 == 0) {
      uint64_t r = draw(&state);
      unsigned where = r & 3 ? r >> 8 & 0xff : r >> 8 & 0x7ff;
      if (where < 0x160 || where >= 0x200) a.ram[where] = b.ram[where] = (uint8_t)(r >> 32 & (r >> 40 & 1 ? 0xff : 0x3f)); /* kinds are small */
    }
    smb_world last = b;
    if (number % 16 == 0) { /* the tick with sound has to do the same */
      smb_world c = a;
      smb_sound sound;
      static _Thread_local smb_picture picture;
      smb_world_tick_full(&c, &rom, &input, 1, &sound, number % 32 ? NULL : &picture);
      smb_world_tick(&a, &rom, input);
      const char *what = difference(&a, &c);
      if (what || (a.read_pads && !sound.count)) {
        bad++;
        printf("rollout %d tick %d: %s differs with sound\n", number, i, what ? what : "nothing");
      }
    } else {
      smb_world_tick(&a, &rom, input);
    }
    smb_console_tick(&b, &rom, input);
    input.reset = false;
    const char *what = difference(&a, &b);
    if (what) {
      static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
      pthread_mutex_lock(&lock);
      if (bad++ < 12) {
        printf("rollout %d (%s from %d, tick %d): %s differs, mode %02x/%02x, cycles %lld/%lld, pc %04x/%04x:", number, m->name, at, i,
               what, last.ram[0x770], last.ram[0x772], (long long)(a.cycles - last.cycles), (long long)(b.cycles - last.cycles), a.pc, b.pc);
        for (int j = 0, n = 0; j < 0x800 && n < 10; j++)
          if (a.ram[j] != b.ram[j]) printf(" %04x:%02x/%02x", j, a.ram[j], b.ram[j]), n++;
        printf("\n");
      }
      pthread_mutex_unlock(&lock);
      return;
    }
    ticks_done++;
  }
}

static void *work(void *unused) {
  (void)unused;
  for (int i; (i = next_rollout++) < rollouts;) rollout(i);
  return NULL;
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "--poke")) poke = true, argv++, argc--;
  if (argc < 6) return fprintf(stderr, "usage: smb_check_random [--poke] ROM ROLLOUTS THREADS SEED TRACE...\n"), 2;
  static uint8_t file[0x10000];
  FILE *f = fopen(argv[1], "rb");
  if (!f || !smb_rom_load(&rom, file, fread(file, 1, sizeof file, f))) return fprintf(stderr, "%s: not the ROM\n", argv[1]), 1;
  fclose(f);
  setvbuf(stdout, NULL, _IOLBF, 0);
  rollouts = atoi(argv[2]);
  int threads = atoi(argv[3]);
  seed = strtoull(argv[4], NULL, 0);
  movies = calloc((size_t)argc, sizeof *movies);
  for (int i = 5; i < argc; i++)
    if (load_movie(&movies[movie_count], argv[i]) && movies[movie_count].ticks) movie_count++;
  if (!movie_count || threads < 1 || threads > 64) return 1;
  pthread_t ids[64];
  for (int i = 0; i < threads; i++) pthread_create(&ids[i], NULL, work, NULL);
  for (int i = 0; i < threads; i++) pthread_join(ids[i], NULL);
  printf("%s: %d rollouts, %lld ticks, %d differ\n", smb_backend(), rollouts, (long long)ticks_done, (int)bad);
  return bad != 0;
}
