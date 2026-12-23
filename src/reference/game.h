#ifndef SMB_REFERENCE_GAME_H
#define SMB_REFERENCE_GAME_H

/*
 * The game's code as C. Everything it leaves in RAM is reproduced, scratch
 * bytes and used stack included, and every path adds up the cycles the original
 * takes, since those decide which frames are dropped.
 *
 * What the original can only do when a glitch leads it out of its own code
 * and data is not here: LEAVE gives the whole frame back to the console.
 */

#include "../common/console.h"
#include "ram.h"

#include <setjmp.h>

typedef uint8_t u8;
typedef int8_t s8;
typedef uint16_t u16;

typedef struct game {
  smb_world *w;
  const smb_rom *rom;
  int cycles; /* since the console last heard of them */
  jmp_buf leave;
} G;

/* RAM: anywhere, and in the zero page, where an index wraps around. */
#define R(address) (g->w->ram[(address) & 0x7ff])
#define Z(address) (g->w->ram[(address) & 0xff])
/* The ROM's tables. */
#define ROM(address) (g->rom->prg[(address) & 0x7fff])

#define T(n) ((void)(g->cycles += (n)))
#define LEAVE() longjmp(g->leave, 1)

/* A call from the instruction at the address: it leaves its return address on
   the stack. Cycles are counted by the code on both sides. */
#define CALL(from, call) (call_push(g, (u16)((from) + 2)), (call), call_pop(g))

static inline void push(G *g, u8 value) {
  g->w->ram[0x100 | g->w->sp] = value;
  g->w->sp--;
}
static inline u8 pop(G *g) {
  g->w->sp++;
  return g->w->ram[0x100 | g->w->sp];
}
static inline void call_push(G *g, u16 address) {
  push(g, (u8)(address >> 8));
  push(g, (u8)address);
}
static inline void call_pop(G *g) { g->w->sp += 2; }

/* Reading a table with an index takes a cycle more when it leaves the page. */
static inline u8 table(G *g, u16 base, u8 index) {
  u16 address = (u16)(base + index);
  g->cycles += (address ^ base) >> 8 & 1;
  return address < 0x2000 ? R(address) : ROM(address);
}

static inline u8 memory(G *g, u16 address) {
  if (address < 0x2000) return R(address);
  if (address < 0x8000) LEAVE();
  return ROM(address);
}
static inline u16 pointer(G *g, u8 zero) { return (u16)(Z(zero) | Z(zero + 1) << 8); }
/* Through a pointer in the zero page. */
static inline u8 load(G *g, u8 zero, u8 index) {
  u16 base = pointer(g, zero), address = (u16)(base + index);
  g->cycles += (address ^ base) >> 8 & 1;
  return memory(g, address);
}
static inline void store(G *g, u8 zero, u8 index, u8 value) {
  u16 address = (u16)(pointer(g, zero) + index);
  if (address >= 0x2000) LEAVE();
  R(address) = value;
}

/* One access to a register, with which the cycles counted so far end. */
static inline u8 port_read(G *g, u16 address) {
  smb_console_elapse(g->w, g->rom, g->cycles - 1);
  g->cycles = 0;
  return smb_console_read(g->w, g->rom, address);
}
static inline void port_write(G *g, u16 address, u8 value) {
  smb_console_elapse(g->w, g->rom, g->cycles - 1);
  g->cycles = 0;
  smb_console_write(g->w, g->rom, address, value);
}

/* The jump table behind the call at the address: where it leads. */
u16 jump_table(G *g, u16 from, u8 index);

/* Runs the original's routine, up to its return. For what has no C yet. */
void original(G *g, u16 pc, u8 a, u8 x, u8 y);

/* The whole interrupt, up to its last few instructions. */
void run_frame(G *g);

#endif
