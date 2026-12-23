#ifndef SMB_OPTIMIZED_GAME_H
#define SMB_OPTIMIZED_GAME_H

/*
 * The game's code as C, for speed. Every path still adds up its cycles, as
 * they decide which frames are dropped, and leaves the bytes the original
 * leaves, used stack included. What a frame does to the picture unit is worked
 * out as a whole (frame.c). Frames that are out of the ordinary go to the
 * console, which runs the ROM itself: ABANDON says so.
 */

#include "../common/console.h"
#include "ram.h"

#include <string.h>

typedef uint8_t u8;
typedef int8_t s8;
typedef uint16_t u16;

/* Sixteen bytes at a time. Comparing gives 0xff for true. */
typedef u8 bytes16 __attribute__((vector_size(16)));
static inline int count16(bytes16 flags) { /* how many are not 0 */
  uint64_t half[2];
  memcpy(half, &flags, 16);
  const uint64_t ones = 0x0101010101010101u;
  return (int)((((half[0] & ones) + (half[1] & ones)) * ones) >> 56);
}

/* Measured on whole movies. What runs in most ticks is inlined where it is
   used (code.h), what hardly ever runs is kept out of the way: a tick is
   thousands of different instructions, and fetching them takes the time. */
#define COLD __attribute__((cold, noinline))
#define INLINE inline __attribute__((always_inline))
#define LIKELY(x) __builtin_expect(!!(x), 1)
#define UNLIKELY(x) __builtin_expect(!!(x), 0)

/* Every routine gets the world, the ROM and how deep the stack is, under one
   name: void f(GAME, u8 x) is called with f(g, x). */
#define UNUSED __attribute__((unused))
#define GAME smb_world *restrict w UNUSED, const smb_rom *restrict rom UNUSED, unsigned sp UNUSED
#define g w, rom, sp

/* RAM: anywhere, and in the zero page, where an index wraps around. */
#define R(address) (w->ram[(address) & 0x7ff])
#define Z(address) (w->ram[(address) & 0xff])
/* The ROM's tables. */
#define ROM(address) (rom->prg[(address) & 0x7fff])

#define T(n) ((void)(w->cycles += (uint64_t)(int64_t)(n)))

/* More cycles than a frame has: it will be undone. The code goes on with
   whatever it has, so every loop has to end by itself. */
#define ABANDON_CYCLES (1u << 24)
#define LEAVE() T(ABANDON_CYCLES)
/* For loops that need not end: since then, a frame is over anyway. */
#define TOO_LONG(since) (w->cycles - (since) > 0x10000)

/* The stack: values, and what a call from the instruction at the address
   leaves there. */
#define push(game, value) (w->ram[0x100 + sp] = (u8)(value), sp--)
#define pop(game) (sp++, w->ram[0x100 + sp])
#define call_push(game, address) (put_return(w, sp, (u16)(address)), sp -= 2)
#define call_pop(game) (sp += 2)
#define CALL(from, call)                 \
  do {                                   \
    call_push(g, (from) + 2);            \
    call;                                \
    call_pop(g);                         \
  } while (0)

static inline void put_return(smb_world *restrict w, unsigned sp, u16 address) {
  w->ram[0x100 + sp] = (u8)(address >> 8);
  w->ram[0xff + sp] = (u8)address;
}

/* Reading a table with an index takes a cycle more when it leaves the page. */
static inline u8 table(GAME, u16 base, u8 index) {
  unsigned address = (unsigned)base + index;
  w->cycles += ((base & 0xffu) + index) >> 8;
  return base < 0x2000 || address > 0xffff ? R(address) : ROM(address);
}

static inline u8 memory(GAME, u16 address) {
  if (address >= 0x8000) return ROM(address);
  if (address >= 0x2000) LEAVE();
  return R(address);
}
static inline u16 pointer(GAME, u8 zero) {
  return (u16)(Z(zero) | Z(zero + 1) << 8);
}
/* Through a pointer in the zero page. */
static inline u8 load(GAME, u8 zero, u8 index) {
  u16 base = pointer(g, zero);
  w->cycles += ((base & 0xffu) + index) >> 8;
  return memory(g, (u16)(base + index));
}
static inline void store(GAME, u8 zero, u8 index, u8 value) {
  u16 address = (u16)(pointer(g, zero) + index);
  if (address >= 0x2000) LEAVE();
  R(address) = value;
}

/* The jump table behind the call at the address: where it leads. */
static inline u16 jump_table(GAME, u16 from, u8 index) {
  put_return(w, sp, (u16)(from + 2));
  T(43);
  Z(4) = (u8)(from + 2);
  Z(5) = (u8)((from + 2) >> 8);
  u8 y = (u8)(index << 1);
  Z(6) = load(g, 4, ++y);
  Z(7) = load(g, 4, ++y);
  return pointer(g, 6);
}

/* The same, to switch on the index itself. */
static inline u8 jump_index(GAME, u16 from, u8 index) {
  (void)jump_table(g, from, index);
  return index;
}

/* The slot being worked on, read back: the code that follows may count on a
   small one, as nothing else happens but in broken memory. */
#define RELOAD(x) ((x) = Z(OBJECT), (x) > 8 ? ((x) = 0, LEAVE()) : (void)0)

#endif
