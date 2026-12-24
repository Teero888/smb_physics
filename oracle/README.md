# Oracle

Records TAS movies on Mesen2, the emulator the library is checked against, and
compares the library with it on every video frame. A development tool; it never
ships.

## Setup

Needs clang, lld, CMake, Ninja, Python 3, zstd and the ROM.

```sh
git clone https://github.com/SourMesen/Mesen2 mesen   # used: b9fa69dd
cmake -G Ninja -S oracle -B build-oracle -DFAST=ON -DMESEN_DIR=$PWD/mesen \
  -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
ninja -C build-oracle
```

## Use

1. `corpus.py import MOVIES INPUTS` converts downloaded movies (fm2, fm3, fcm,
   fmv, bk2, bkm) and lists in `corpus.tsv` what was left out and why.
2. `run_corpus.sh ROM INPUTS OUT TOOLS` lines each movie up, records it and
   checks it.

Movies of BizHawk's SubNESHawk have an input for each time the pads are taken,
not for each frame. `smb_latches` prepares them, and `smb_oracle` then needs to
be told the length with `--frames`:

```sh
smb_latches ROM MOVIE.inp MOVIE.ram OUT.inp
smb_oracle ROM OUT.inp OUT.trace --ram MOVIE.ram --frames 21600
smb_check_trace ROM OUT.trace
```

`smb_oracle --reads FILE` lists every read of a register with the state of the
picture unit, to find where two runs part.

### Picture and sound

RAM does not show everything. `smb_oracle --video FILE` also writes digests of
the background, the colors, the sprites, the scroll position and every write to
the sound unit with its cycle, and the checker compares them:

```sh
smb_oracle ROM MOVIE.inp MOVIE.trace --video MOVIE.video
smb_check_trace --video MOVIE.video ROM MOVIE.trace
```

### The rest of the console

`hardware.py` writes cartridges with random programs, which use the console in
ways the game does not: sprite and picture memory while drawing, samples,
interrupts, copies from registers, resets of a stopped processor. What they
read ends up in RAM.

```sh
hardware.py DIR 0 100
smb_oracle DIR/h0.nes DIR/h0.inp DIR/h0.trace
smb_check_trace --any DIR/h0.nes DIR/h0.trace
```

### Other emulators

`others/` plays a movie on the emulator it was made for, and `smb_follow` plays
the library beside it and names each frame they disagree on.

```sh
git clone https://github.com/TASEmulators/fceux           # used: 19e60b6
others/build_fceux.sh fceux build-fceux
cc -O2 -I../include others/follow.c libsmb_physics.a -o smb_follow
build-fceux/smb_fceux ROM MOVIE.inp | smb_follow ROM MOVIE.inp --say
```

BizHawk (used: b477505) needs the .NET SDK. Build its
`src/BizHawk.Emulation.Cores`, then `others/bizhawk` with
`-p:Cores=` that build's directory, and put `Assets/gamedb` and
`libblip_buf.so`, `libbizhash.so` and `libquicknes.so` from `Assets/dll` beside
the program. QuickNes also needs that directory in `LD_LIBRARY_PATH`.

```sh
smb_bizhawk ROM MOVIE.inp [quicknes] | smb_follow ROM MOVIE.inp --say --late-reset
```

These take the movies as `corpus.py import` wrote them, before `smb_align`.

## Files

All numbers are little endian.

- `.inp`: `SMBI`, a 32-bit count, then per frame a command (1 reset, 2 power)
  and both pads as the game stores them.
- `.inp` from `smb_latches`: `SMBL`, a 32-bit 0, the alignment, then the first
  pad for each time the pads are taken.
- `.trace`: `SMBT`, a version (2: of an `SMBL` movie), the alignment, two zeros,
  a 32-bit count and RAM at power-on. Then per frame: cycles since the last one
  (32 bits), pc (16), flags (1 lag, 2 busy), sp, the frame's input (command,
  both pads, 0), the number of changed bytes (16), how often the last frame took
  the pads (16), each change as an address (16) and a value, and what the pads
  held each time.

## Findings

- A tick runs from line 241, dot 0 (just before the vertical blank) to the next.
- FCEUX movies: the first vertical blank reads frame 2 of the movie.
- FCEUX misses a lag frame that Mesen and BizHawk have, with both of its picture
  units: the game is done 16 cycles too late there (movie
  5975, frame 17407). `smb_align` gives the movie a frame more.
- After a reset FCEUX has two dead frames more than Mesen, and NesHawk one.
  NesHawk also resets a frame later than FCEUX (`smb_follow --late-reset`).
- FCEUX and BizHawk end a frame about a line before a tick ends. In a lag frame
  they can catch the game at an earlier step, and agree again right after.
- Mesen's rewind saves its state every 30 frames, and that moves the start of a
  sample by a cycle. The oracle turns it off.
- Mesen counts the delays of samples once more when a frame ends. The library
  does the same.
- In a lag frame the recorded RAM is that of a routine still running.
- Old iNES headers do not say whether a cartridge has memory at 0x6000, and
  Mesen then assumes it does. This one has none, which a crash in world 9 tells
  apart, so the oracle writes its own header.
- FCEUX and BizHawk movies made with cheat codes (AISSON, AEPLLG, TEYIUT and
  others) do not play out on the plain cartridge. They still compare equal.
- The "Bad Apple" movie depends on how the picture unit is aligned to the
  processor at power-on: it needs 2 dots more than Mesen starts with.
