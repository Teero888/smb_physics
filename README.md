# smb_physics

Super Mario Bros. (NES, NTSC cartridge) as a C library. It plays the game
exactly as the console does: after every video frame all 2 KB of RAM hold what
they hold on an accurate emulator, dropped frames, glitch worlds and code run
through glitches included. On request a tick also hands over the picture and
what it wrote to the sound unit.

There are two implementations of the same game, one of which is compiled in:

| Backend     | Directory        | Purpose                                         |
| ----------- | ---------------- | ----------------------------------------------- |
| `reference` | `src/reference/` | Readable, follows the game routine by routine   |
| `optimized` | `src/optimized/` | Fast; has to stay in parity with `reference`    |

They share no file. `src/common/` has what both need: the ROM check, and the
console itself (processor, picture unit timing, controllers), which takes over
for the frames that are not in C: loading levels, frames the game is too slow
for, and whatever a glitch leads to.

## Status

- The truth is [Mesen2](https://github.com/SourMesen/Mesen2). Every byte of RAM,
  every dot of the picture and every write to the sound unit is compared, frame
  by frame.
- All 301 distinct movies of the cartridge on TASVideos (submissions and user
  files, FCEUX, BizHawk, FCEU and Famtasia) match on both backends: 8.4 million
  frames. Movies made with cheat codes or for a loose emulator do not finish
  the game here, nor on Mesen2, but match all the same.
- OnehundredthCoin's "Bad Apple" movie, which writes its own program into RAM
  and feeds it 5.77 million controller reads, matches to the end.
- The same movies, played on the emulator each was made for (FCEUX, NesHawk,
  QuickNes), agree with the library to the end. The few frames where emulators
  disagree are [listed with their causes](oracle/README.md#findings).
- The console is complete, not only what the game uses: 2,800 cartridges with
  random programs (samples, interrupts, sprite memory while drawing) match
  Mesen2's RAM for 600 frames each.
- Random play in each of the 256 worlds the title screen can be made to start
  in, and random buttons with resets and power cycles, match on Mesen2 too:
  3.3 million frames.
- The backends are also run beside the console with random buttons and random
  bytes thrown at memory: over 16 million frames without a
  difference.
- Speed: see [below](#speed).

## Requirements

- GCC or Clang (MinGW too), CMake 3.18+
- Your own ROM file of the NTSC cartridge, with or without an iNES header
  (PRG CRC32 `5cf548d3`, CHR CRC32 `867b51ad`). None comes with the library.

## Build

```sh
cmake -S . -B build -DSMB_PHYSICS_BACKEND=optimized
cmake --build build
```

`SMB_PHYSICS_TOOLS=ON` builds the development tools in `tools/`, and
`SMB_PHYSICS_ROM=/path/to/rom.nes` the tests (`ctest --test-dir build`).

## Usage

```c
#include <smb_physics/smb_physics.h>

static smb_rom rom; /* only read: one for all threads */
if (!smb_rom_load(&rom, data, size)) return; /* not the NTSC cartridge's */

smb_world world;
smb_world_init(&world, &rom, NULL);
smb_world_tick(&world, &rom, (smb_input){{SMB_START, 0}, false});

smb_world branch = world; /* the whole state: a plain copy */
```

`smb_world_tick_full(&world, &rom, inputs, count, &sound, &picture)` is the same
tick with inputs that change within a frame, its writes to the sound unit and
its picture. `sound` and `picture` can be NULL. It is much slower.

## Speed

One core of an Intel Core i5-7500, whole movies, level loads included:

| | time per tick | with a copy of the state | state |
| --- | --- | --- | --- |
| `optimized` | 0.70 to 0.77 µs | 0.81 to 0.88 µs | 4672 bytes |
| `reference` | 49 µs | 50 µs | 4672 bytes |
| quickerNES (c797e73, no picture) | 34 to 38 µs | 36 to 39 µs | 14744 bytes |

That is 1.3 to 1.4 million ticks a second. A frame that loads a level takes
50 µs on average and up to 135, since the console runs it.

## Tools

- `smb_check_trace`: a recorded movie against the emulator's RAM
- `smb_check_random`: random play from places in movies, backend beside console
- `smb_check_routines`: each routine of the reference against the console
- `smb_bench`: time per tick and per copy
- `smb_align`, `smb_latches`: prepare movies made on other emulators

`oracle/` records movies on Mesen2; see [its README](oracle/README.md).

## License

AGPL-3.0. Super Mario Bros. is Nintendo's; nothing of it is in this repository.
