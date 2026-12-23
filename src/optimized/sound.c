/* The sound player. Nobody hears it here, but it takes its time and counts in
   RAM. apu() writes to its registers. */

enum { SQUARE1 = 0x4000, SQUARE2 = 0x4004, TRIANGLE = 0x4008, NOISE = 0x400c, DAC = 0x4011, CHANNELS = 0x4015 };

static inline void apu(GAME, u16 address, u8 value) { sound_game_write(w, address, value); }

static void set_square1(GAME, u8 volume, u8 sweep) {
  T(14);
  apu(g, SQUARE1 + 1, sweep);
  apu(g, SQUARE1, volume);
}
static void set_square2(GAME, u8 volume, u8 sweep) {
  T(14);
  apu(g, SQUARE2, volume);
  apu(g, SQUARE2 + 1, sweep);
}
/* False for a rest. */
static bool set_note(GAME, u16 channel, u8 note) {
  T(8);
  u8 low = table(g, 0xff01, note);
  if (!low) return T(7), false;
  T(22);
  apu(g, channel + 2, low);
  apu(g, channel + 3, table(g, 0xff00, note) | 8);
  return true;
}
static bool set_note1(GAME, u8 note) {
  T(2);
  return set_note(g, SQUARE1, note);
}
static bool set_note2(GAME, u8 note) {
  T(5);
  return set_note(g, SQUARE2, note);
}
static bool set_note3(GAME, u8 note) {
  T(5);
  return set_note(g, TRIANGLE, note);
}
static void play1(GAME, u8 note, u8 volume, u8 sweep) {
  T(6);
  CALL(0xf388, set_square1(g, volume, sweep));
  set_note1(g, note);
}
static void play2(GAME, u8 note, u8 volume, u8 sweep) {
  T(6);
  CALL(0xf3a6, set_square2(g, volume, sweep));
  set_note2(g, note);
}

/* ---- effects on the first square ---- */

static void stop1(GAME) {
  T(23);
  Z(SQUARE1_PLAYING) = 0;
  apu(g, CHANNELS, 0x0e);
  apu(g, CHANNELS, 0x0f);
}
static void count1(GAME) {
  T(8);
  if (--R(SQUARE1_SFX_COUNTER)) return T(7);
  stop1(g);
}
static void hop_to_count1(GAME) {
  T(3);
  count1(g);
}
static void jump_goes_on(GAME, bool flagpole) {
  u8 volume = 0x99, sweep = 0xbc;
  if (LIKELY(!flagpole)) {
    T(8);
    u8 count = R(SQUARE1_SFX_COUNTER);
    if (UNLIKELY(count == 0x25)) {
      T(7);
      volume = 0x5f, sweep = 0xf6;
    } else {
      T(5);
      if (LIKELY(count != 0x20)) return T(5), hop_to_count1(g);
      T(4);
      volume = 0x48;
    }
  } else {
    T(2);
  }
  T(13);
  CALL(0xf3f4, set_square1(g, volume, sweep));
  hop_to_count1(g);
}
static void play_jump(GAME, u8 note) {
  T(16);
  CALL(0xf3d7, play1(g, note, 0x82, 0xa7));
  R(SQUARE1_SFX_COUNTER) = 0x28;
  jump_goes_on(g, false);
}
static void bump_goes_on(GAME) {
  T(8);
  if (UNLIKELY(R(SQUARE1_SFX_COUNTER) == 6)) apu(g, SQUARE1 + 1, 0xbb), T(6);
  else T(1);
  T(3);
  hop_to_count1(g);
}
static void play_bump(GAME, u8 length, u8 sweep) {
  T(14);
  R(SQUARE1_SFX_COUNTER) = length;
  CALL(0xf40a, play1(g, 0x0c, 0x9e, sweep));
  bump_goes_on(g);
}
static void stomp_goes_on(GAME) {
  T(16);
  u8 count = R(SQUARE1_SFX_COUNTER);
  apu(g, SQUARE1, table(g, 0xf3b0, count));
  if (count == 6) apu(g, SQUARE1 + 2, 0x9e), T(6);
  else T(1);
  hop_to_count1(g);
}
static void smack_goes_on(GAME) {
  T(8);
  u8 volume = 0x90;
  if (R(SQUARE1_SFX_COUNTER) == 8) apu(g, SQUARE1 + 2, 0xa0), volume = 0x9f, T(11);
  else T(3);
  T(4);
  apu(g, SQUARE1, volume);
  count1(g);
}
static void pipe_goes_on(GAME) {
  T(8);
  u8 count = R(SQUARE1_SFX_COUNTER);
  if (count & 1) {
    T(1);
  } else {
    T(4);
    if (count & 2) {
      T(1);
    } else {
      T(4);
      if (!(count & 8)) {
        T(1);
      } else {
        T(12);
        CALL(0xf4ce, play1(g, 0x44, 0x9a, 0x91));
      }
    }
  }
  T(3);
  count1(g);
}
static void run_square1(GAME) {
  T(5);
  u8 sound = Z(SQUARE1_SOUND);
  if (UNLIKELY(sound)) {
    T(5);
    Z(SQUARE1_PLAYING) = sound;
    if (sound & S1_SMALL_JUMP) return T(7), play_jump(g, 0x26);
    T(7);
    if (sound & S1_BIG_JUMP) return T(4), play_jump(g, 0x18);
    T(7);
    if (sound & S1_BUMP) return T(6), play_bump(g, 0x0a, 0x93);
    T(7);
    if (sound & S1_STOMP) {
      T(19);
      R(SQUARE1_SFX_COUNTER) = 0x0e;
      CALL(0xf466, play1(g, 0x26, 0x9e, 0x9c));
      return stomp_goes_on(g);
    }
    T(7);
    if (sound & S1_SMACK) {
      T(22);
      R(SQUARE1_SFX_COUNTER) = 0x0e;
      CALL(0xf488, play1(g, 0x28, 0x9f, 0xcb));
      return count1(g);
    }
    T(7);
    if (sound & S1_PIPE) {
      T(7);
      R(SQUARE1_SFX_COUNTER) = 0x2f;
      return pipe_goes_on(g);
    }
    T(7);
    if (sound & S1_FIREBALL) return T(10), play_bump(g, 5, 0x99);
    T(28);
    R(SQUARE1_SFX_COUNTER) = 0x40;
    CALL(0xf3c6, set_note1(g, 0x62));
    return jump_goes_on(g, true);
  }
  T(6);
  sound = Z(SQUARE1_PLAYING);
  if (!sound) return T(7);
  T(2);
  if (sound & S1_SMALL_JUMP) return T(2), jump_goes_on(g, false);
  T(4);
  if (sound & S1_BIG_JUMP) return T(2), jump_goes_on(g, false);
  T(4);
  if (sound & S1_BUMP) return T(1), bump_goes_on(g);
  T(4);
  if (sound & S1_STOMP) return T(1), stomp_goes_on(g);
  T(4);
  if (sound & S1_SMACK) return T(1), smack_goes_on(g);
  T(4);
  if (sound & S1_PIPE) return T(1), pipe_goes_on(g);
  T(4);
  if (sound & S1_FIREBALL) return T(1), bump_goes_on(g);
  T(5);
  count1(g);
}

/* ---- effects on the second square ---- */

static void stop2(GAME) {
  T(18);
  apu(g, CHANNELS, 0x0d);
  apu(g, CHANNELS, 0x0f);
}
static void end2(GAME) {
  T(5);
  Z(SQUARE2_PLAYING) = 0;
  stop2(g);
}
static void count2(GAME) {
  T(8);
  if (--R(SQUARE2_SFX_COUNTER)) return T(7);
  end2(g);
}
static void play_and_count2(GAME, u8 note, u8 volume, u8 sweep) {
  T(6);
  CALL(0xf565, play2(g, note, volume, sweep));
  count2(g);
}
static void play_low(GAME, u8 note, u8 sweep) {
  T(5);
  play_and_count2(g, note, 0x9f, sweep);
}
static void coin_goes_on(GAME) {
  T(8);
  if (UNLIKELY(R(SQUARE2_SFX_COUNTER) == 0x30)) apu(g, SQUARE2 + 2, 0x54), T(6);
  else T(1);
  T(3);
  count2(g);
}
static void play_tick(GAME, u8 length, u8 volume) {
  T(14);
  R(SQUARE2_SFX_COUNTER) = length;
  CALL(0xf529, play2(g, 0x42, volume, 0x7f));
  coin_goes_on(g);
}
static void play_blast(GAME, u8 note, u8 sweep) {
  T(6);
  play_low(g, note, sweep);
}
static void blast_goes_on(GAME) {
  T(8);
  if (R(SQUARE2_SFX_COUNTER) != 0x18) return T(1), count2(g);
  T(4);
  play_blast(g, 0x18, 0x93);
}
static void grab_goes_on(GAME) {
  T(8);
  u8 count = R(SQUARE2_SFX_COUNTER);
  if (count & 1) return T(1), count2(g);
  T(10);
  play_and_count2(g, table(g, 0xf4d9, count >> 1), 0x5d, 0x7f);
}
static void fall_goes_on(GAME) {
  T(8);
  if (R(SQUARE2_SFX_COUNTER) != 8) return T(1), count2(g);
  T(4);
  play_low(g, 0x5a, 0xa4);
}
static void life_goes_on(GAME) {
  T(6);
  u8 count = R(SQUARE2_SFX_COUNTER);
  for (int i = 0; i < 3; i++, count >>= 1) {
    T(4);
    if (count & 1) return T(4), count2(g);
    T(5);
  }
  T(-1);
  T(16);
  play_and_count2(g, table(g, 0xf4d3, count), 0x82, 0x7f);
}
static void growth_goes_on(GAME) {
  T(20);
  u8 step = ++R(SFX_COUNTER) >> 1;
  if (step == R(SQUARE2_SFX_COUNTER)) return T(4), end2(g);
  T(22);
  apu(g, SQUARE2, 0x9d);
  CALL(0xf624, set_note2(g, table(g, 0xf4f8, step)));
}
static void play_growth(GAME, u8 length) {
  T(16);
  R(SQUARE2_SFX_COUNTER) = length;
  apu(g, SQUARE2 + 1, 0x7f);
  R(SFX_COUNTER) = 0;
  growth_goes_on(g);
}
static void run_square2(GAME) {
  T(7);
  if (UNLIKELY(Z(SQUARE2_PLAYING) & S2_1UP)) return T(1), life_goes_on(g);
  T(5);
  u8 sound = Z(SQUARE2_SOUND);
  if (UNLIKELY(sound)) {
    T(5);
    Z(SQUARE2_PLAYING) = sound;
    if (UNLIKELY(sound & S2_BOWSER_FALL)) {
      T(14);
      R(SQUARE2_SFX_COUNTER) = 0x38;
      return play_low(g, 0x18, 0xc4);
    }
    T(7);
    if (sound & S2_COIN) return T(8), play_tick(g, 0x35, 0x8d);
    T(7);
    if (UNLIKELY(sound & S2_POWER_UP_APPEARS)) return T(6), play_growth(g, 0x10);
    T(7);
    if (UNLIKELY(sound & S2_VINE)) return T(4), play_growth(g, 0x20);
    T(7);
    if (UNLIKELY(sound & S2_BLAST)) {
      T(14);
      R(SQUARE2_SFX_COUNTER) = 0x20;
      return play_blast(g, 0x5e, 0x94);
    }
    T(7);
    if (LIKELY(sound & S2_TIMER_TICK)) return T(5), play_tick(g, 6, 0x98);
    T(7);
    if (sound & S2_POWER_UP_GRAB) {
      T(7);
      R(SQUARE2_SFX_COUNTER) = 0x36;
      return grab_goes_on(g);
    }
    T(14);
    R(SQUARE2_SFX_COUNTER) = 0x30;
    return life_goes_on(g);
  }
  T(6);
  sound = Z(SQUARE2_PLAYING);
  if (!sound) return T(7);
  T(2);
  if (UNLIKELY(sound & S2_BOWSER_FALL)) return T(1), fall_goes_on(g);
  T(4);
  if (sound & S2_COIN) return T(4), coin_goes_on(g);
  T(4);
  if (sound & S2_POWER_UP_APPEARS) return T(2), growth_goes_on(g);
  T(4);
  if (UNLIKELY(sound & S2_VINE)) return T(2), growth_goes_on(g);
  T(4);
  if (sound & S2_BLAST) return T(1), blast_goes_on(g);
  T(4);
  if (sound & S2_TIMER_TICK) return T(4), coin_goes_on(g);
  T(5);
  grab_goes_on(g);
}

/* ---- effects with noise ---- */

static void count3(GAME) {
  T(8);
  if (--R(NOISE_SFX_COUNTER)) return T(7);
  T(17);
  apu(g, NOISE, 0xf0);
  Z(NOISE_PLAYING) = 0;
}
static void make_noise(GAME, u8 volume, u8 pitch) {
  T(14);
  apu(g, NOISE, volume);
  apu(g, NOISE + 2, pitch);
  apu(g, NOISE + 3, 0x18);
  count3(g);
}
static void brick_goes_on(GAME) {
  T(8);
  u8 count = R(NOISE_SFX_COUNTER);
  if (!(count & 1)) return T(1), count3(g);
  T(10);
  u8 pitch = table(g, 0xf62b, count >> 1);
  make_noise(g, table(g, 0xffea, count >> 1), pitch);
}
static void flame_goes_on(GAME) {
  T(17);
  u8 volume = table(g, 0xffc9, R(NOISE_SFX_COUNTER) >> 1);
  if (!volume) LEAVE();
  make_noise(g, volume, 0x0f);
}
static void run_noise(GAME) {
  T(5);
  u8 sound = Z(NOISE_SOUND);
  if (UNLIKELY(sound)) {
    T(10);
    Z(NOISE_PLAYING) = sound;
    if (sound & N_BRICK) {
      T(7);
      R(NOISE_SFX_COUNTER) = 0x20;
      return brick_goes_on(g);
    }
    T(7);
    if (sound & N_FLAME) {
      T(7);
      R(NOISE_SFX_COUNTER) = 0x40;
      return flame_goes_on(g);
    }
  } else {
    T(1);
  }
  T(5);
  sound = Z(NOISE_PLAYING);
  if (LIKELY(!sound)) return T(7);
  T(4);
  if (sound & N_BRICK) return T(1), brick_goes_on(g);
  T(4);
  if (sound & N_FLAME) return T(1), flame_goes_on(g);
  T(6);
}

/* ---- music ---- */

/* How long a note is; "at" is where the table says so. */
static u8 note_length(GAME, u8 data, u8 *at) {
  T(23);
  int sum = (data & 7) + Z(NOTE_LENGTH_BASE);
  *at = (u8)(sum + R(NOTE_LENGTH_OFFSET) + (sum >> 8));
  return table(g, 0xff66, *at);
}
/* The same for data that has the length around the note. */
static u8 split_length(GAME, u8 data, u8 *at) {
  T(12);
  return note_length(g, (data & 1) << 2 | data >> 6, at);
}
static u8 envelope_start(GAME) {
  T(8);
  u8 start;
  if (UNLIKELY(R(EVENT_MUSIC_PLAYING) & E_CASTLE_DONE)) {
    T(5);
    start = 4;
  } else {
    T(8);
    if (Z(AREA_MUSIC_PLAYING) & 0x7d) start = 8, T(5);
    else start = 0x28, T(3);
  }
  T(10);
  return start;
}
static u8 envelope(GAME, u8 step) {
  T(8);
  if (UNLIKELY(R(EVENT_MUSIC_PLAYING) & E_CASTLE_DONE)) return T(10), table(g, 0xff96, step);
  T(8);
  if (Z(AREA_MUSIC_PLAYING) & 0x7d) return T(10), table(g, 0xff9a, step);
  T(11);
  return table(g, 0xffa2, step);
}
static u8 music_data(GAME, u8 where) { return load(g, MUSIC_DATA, Z(where)++); }

static void play_drums(GAME) {
  T(7);
  if (!(Z(AREA_MUSIC_PLAYING) & 0xf3)) return T(7);
  T(8);
  if (--R(NOISE_COUNTER)) return T(7);
  u8 data;
  for (int tries = 0;; tries++) {
    if (UNLIKELY(tries > 0x100)) return LEAVE();
    T(17);
    data = load(g, MUSIC_DATA, R(MUSIC_NOISE_AT)++);
    if (data) {
      T(1);
      break;
    }
    T(10);
    R(MUSIC_NOISE_AT) = R(MUSIC_NOISE_START);
    if (!R(MUSIC_NOISE_START)) break;
    T(1);
  }
  T(16);
  u8 length, at;
  CALL(0xf88a, length = split_length(g, data, &at));
  R(NOISE_COUNTER) = length;
  u8 beat = data & 0x3e, volume = 0x1c, pitch = 3, last = 0x18;
  bool silent = !beat;
  if (UNLIKELY(silent)) {
    T(1);
  } else {
    T(4);
    if (beat == 0x30) {
      T(10);
      last = 0x58;
    } else {
      T(4);
      if (beat == 0x20) {
        T(10);
        pitch = 0x0c;
      } else {
        T(4);
        silent = !(beat & 0x10);
        if (silent) T(1);
        else T(9);
      }
    }
  }
  if (silent) volume = 0x10, pitch = data, last = at, T(2);
  T(18);
  apu(g, NOISE, volume);
  apu(g, NOISE + 2, pitch);
  apu(g, NOISE + 3, last);
}
static void play_bass(GAME) {
  T(11);
  if (--R(TRIANGLE_COUNTER)) return T(1), play_drums(g);
  T(15);
  u8 data = music_data(g, MUSIC_TRIANGLE_AT), control = 0;
  if (UNLIKELY(!data)) {
    T(1);
  } else {
    T(2);
    if (data & 0x80) {
      T(31);
      u8 length, at;
      CALL(0xf82b, length = note_length(g, data, &at));
      R(TRIANGLE_LENGTH) = length;
      apu(g, TRIANGLE, 0x1f);
      data = music_data(g, MUSIC_TRIANGLE_AT);
      if (UNLIKELY(!data)) T(1);
    } else {
      T(1);
    }
  }
  if (LIKELY(data)) {
    T(22);
    CALL(0xf83e, set_note3(g, data));
    u8 length = R(TRIANGLE_LENGTH);
    R(TRIANGLE_COUNTER) = length;
    if (R(EVENT_MUSIC_PLAYING) & 0x6e) {
      T(1);
    } else {
      T(7);
      if (!(Z(AREA_MUSIC_PLAYING) & 0x0a)) return T(1), play_drums(g);
    }
    T(6);
    if (length >= 0x12) {
      T(3);
      control = 0xff;
    } else {
      T(8);
      if (R(EVENT_MUSIC_PLAYING) & E_CASTLE_DONE) control = 0x0f, T(5);
      else control = 0x1f, T(6);
    }
  }
  T(4);
  apu(g, TRIANGLE, control);
  play_drums(g);
}
static void play_melody1(GAME) {
  T(5);
  if (!Z(MUSIC_SQUARE1_AT)) return T(2), play_bass(g);
  T(8);
  if (--R(SQUARE1_COUNTER)) {
    T(1);
  } else {
    u8 data;
    for (int tries = 0;; tries++) {
      if (UNLIKELY(tries > 0x100)) return LEAVE();
      T(15);
      data = music_data(g, MUSIC_SQUARE1_AT);
      if (LIKELY(data)) break;
      T(19);
      apu(g, SQUARE1, 0x83);
      apu(g, SQUARE1 + 1, 0x94);
      R(ALT_CONTROL) = 0x94;
    }
    T(16);
    u8 length, at;
    CALL(0xf7dc, length = split_length(g, data, &at));
    R(SQUARE1_COUNTER) = length;
    if (Z(SQUARE1_PLAYING)) return T(2), play_bass(g);
    T(12);
    u8 start = 0, volume = 0, sweep = data & 0x3e;
    bool sounds;
    CALL(0xf7e9, sounds = set_note1(g, data & 0x3e));
    if (sounds) {
      T(6);
      CALL(0xf7ee, start = envelope_start(g));
      volume = 0x82, sweep = 0x7f;
    } else {
      T(1);
    }
    T(10);
    R(SQUARE1_ENVELOPE) = start;
    CALL(0xf7f4, set_square1(g, volume, sweep));
  }
  T(5);
  if (Z(SQUARE1_PLAYING)) return T(2), play_bass(g);
  T(8);
  if (UNLIKELY(R(EVENT_MUSIC_PLAYING) & 0x91)) {
    T(1);
  } else {
    T(6);
    u8 step = R(SQUARE1_ENVELOPE), volume;
    if (step) R(SQUARE1_ENVELOPE)--, T(6);
    else T(1);
    T(10);
    CALL(0xf80a, volume = envelope(g, step));
    apu(g, SQUARE1, volume);
  }
  T(6);
  u8 sweep = R(ALT_CONTROL);
  if (UNLIKELY(sweep)) T(1);
  else sweep = 0x7f, T(2);
  T(4);
  apu(g, SQUARE1 + 1, sweep);
  play_bass(g);
}
static void play_music(GAME);
static void start_piece(GAME, u8 header) {
  T(92);
  u8 at = table(g, 0xf90c, header);
  Z(NOTE_LENGTH_BASE) = table(g, 0xf90d, at);
  Z(MUSIC_DATA) = table(g, 0xf90e, at);
  Z(MUSIC_DATA + 1) = table(g, 0xf90f, at);
  Z(MUSIC_TRIANGLE_AT) = table(g, 0xf910, at);
  Z(MUSIC_SQUARE1_AT) = table(g, 0xf911, at);
  R(MUSIC_NOISE_AT) = table(g, 0xf912, at);
  R(MUSIC_NOISE_START) = R(MUSIC_NOISE_AT);
  R(SQUARE2_COUNTER) = 1;
  R(SQUARE1_COUNTER) = 1;
  R(TRIANGLE_COUNTER) = 1;
  R(NOISE_COUNTER) = 1;
  Z(MUSIC_SQUARE2_AT) = 0;
  R(ALT_CONTROL) = 0;
  apu(g, CHANNELS, 0x0b);
  apu(g, CHANNELS, 0x0f);
  play_music(g);
}
static void start_nth_piece(GAME, u8 bits, u8 header) {
  if (!bits) return LEAVE();
  for (;; bits >>= 1) {
    T(6);
    header++;
    if (bits & 1) break;
    T(1);
  }
  start_piece(g, header);
}
static void start_event_music(GAME, u8 music) {
  T(8);
  R(EVENT_MUSIC_PLAYING) = music;
  if (music == E_DEATH) {
    T(12);
    CALL(0xf6ab, stop1(g));
    CALL(0xf6ae, stop2(g));
  } else {
    T(1);
  }
  T(20);
  R(AREA_MUSIC_AFTER) = Z(AREA_MUSIC_PLAYING);
  R(NOTE_LENGTH_OFFSET) = 0;
  Z(AREA_MUSIC_PLAYING) = 0;
  if (music == E_HURRY) R(NOTE_LENGTH_OFFSET) = 8, T(9);
  else T(1);
  start_nth_piece(g, music, 0);
}
static void repeat_area_music(GAME, u8 music) {
  for (;;) {
    T(13);
    R(EVENT_MUSIC_PLAYING) = 0;
    Z(AREA_MUSIC_PLAYING) = music;
    if (music != M_GROUND) {
      T(6);
      Z(MUSIC_SQUARE2_AT) = 8;
      return start_nth_piece(g, music, 8);
    }
    T(14); /* it has many parts */
    if (++R(GROUND_MUSIC_AT) != 0x32) return T(1), start_piece(g, R(GROUND_MUSIC_AT));
    T(9);
    R(GROUND_MUSIC_AT) = 0x11;
  }
}
static void start_area_music(GAME, u8 music) {
  T(4);
  if (music == M_UNDERGROUND) {
    T(6);
    CALL(0xf6cc, stop1(g));
  } else {
    T(1);
  }
  T(6);
  R(GROUND_MUSIC_AT) = 0x10;
  repeat_area_music(g, music);
}
static void end_piece(GAME) {
  T(8);
  u8 music = R(EVENT_MUSIC_PLAYING);
  if (music == E_HURRY) {
    T(6);
    music = R(AREA_MUSIC_AFTER);
    if (music) return T(4), repeat_area_music(g, music);
  } else {
    T(1);
  }
  T(4);
  if (music & E_VICTORY) return T(4), start_event_music(g, E_VICTORY);
  T(7);
  music = Z(AREA_MUSIC_PLAYING) & 0x5f;
  if (music) return T(4), repeat_area_music(g, music);
  T(29);
  Z(AREA_MUSIC_PLAYING) = 0;
  R(EVENT_MUSIC_PLAYING) = 0;
  apu(g, TRIANGLE, 0);
  apu(g, SQUARE1, 0x90);
  apu(g, SQUARE2, 0x90);
}
static void play_music(GAME) {
  T(8);
  if (--R(SQUARE2_COUNTER)) {
    T(1);
  } else {
    T(15);
    u8 data = music_data(g, MUSIC_SQUARE2_AT);
    if (!data) return T(1), end_piece(g);
    T(2);
    if (data & 0x80) {
      T(26);
      u8 length, at;
      CALL(0xf77a, length = note_length(g, data, &at));
      R(SQUARE2_LENGTH) = length;
      data = music_data(g, MUSIC_SQUARE2_AT);
    } else {
      T(1);
    }
    T(5);
    if (Z(SQUARE2_PLAYING)) {
      T(1);
    } else {
      T(8);
      u8 start = 0, volume = 4, sweep = data;
      bool sounds;
      CALL(0xf78a, sounds = set_note2(g, data));
      if (sounds) {
        T(6);
        CALL(0xf78f, start = envelope_start(g));
        volume = 0x82, sweep = 0x7f;
      } else {
        T(1);
      }
      T(10);
      R(SQUARE2_ENVELOPE) = start;
      CALL(0xf795, set_square2(g, volume, sweep));
    }
    T(8);
    R(SQUARE2_COUNTER) = R(SQUARE2_LENGTH);
  }
  T(5);
  if (Z(SQUARE2_PLAYING)) {
    T(1);
  } else {
    T(8);
    if (UNLIKELY(R(EVENT_MUSIC_PLAYING) & 0x91)) {
      T(1);
    } else {
      T(6);
      u8 step = R(SQUARE2_ENVELOPE), volume;
      if (step) R(SQUARE2_ENVELOPE)--, T(6);
      else T(1);
      T(16);
      CALL(0xf7b1, volume = envelope(g, step));
      apu(g, SQUARE2, volume);
      apu(g, SQUARE2 + 1, 0x7f);
    }
  }
  play_melody1(g);
}
static void run_music(GAME) {
  T(5);
  if (Z(EVENT_MUSIC)) return T(1), start_event_music(g, Z(EVENT_MUSIC));
  T(5);
  if (Z(AREA_MUSIC)) return T(1), start_area_music(g, Z(AREA_MUSIC));
  T(9);
  if (!(R(EVENT_MUSIC_PLAYING) | Z(AREA_MUSIC_PLAYING))) return T(6);
  T(4);
  play_music(g);
}

/* ---- all of it ---- */

/* The sound of pausing; everything else waits. */
static void run_pause(GAME) {
  T(6);
  u8 note = 0;
  if (!R(PAUSE_PLAYING)) {
    T(5);
    u8 sound = Z(PAUSE_SOUND);
    if (!sound) return T(2);
    T(35);
    R(PAUSE_PLAYING) = sound;
    R(PAUSE_MODE) = sound;
    Z(SQUARE1_PLAYING) = 0;
    Z(SQUARE2_PLAYING) = 0;
    Z(NOISE_PLAYING) = 0;
    apu(g, CHANNELS, 0);
    apu(g, CHANNELS, 0x0f);
    R(SQUARE1_SFX_COUNTER) = 0x2a;
    note = 0x44;
  } else {
    T(10);
    u8 count = R(SQUARE1_SFX_COUNTER);
    if (count == 0x24) {
      T(1);
      note = 0x64;
    } else {
      T(4);
      if (count == 0x1e) {
        T(1);
        note = 0x44;
      } else {
        T(4);
        if (count == 0x18) note = 0x64;
        else T(1);
      }
    }
  }
  if (note) {
    if (note == 0x44) T(5);
    else T(2);
    T(10);
    CALL(0xf32b, play1(g, note, 0x84, 0x7f));
  }
  T(8);
  if (--R(SQUARE1_SFX_COUNTER)) return T(1);
  T(14);
  apu(g, CHANNELS, 0);
  if (R(PAUSE_PLAYING) == 2) R(PAUSE_MODE) = 0, T(6);
  else T(1);
  T(9);
  R(PAUSE_PLAYING) = 0;
}
static void play_sound(GAME) {
  T(6);
  if (!R(MODE)) {
    T(10);
    apu(g, CHANNELS, 0);
    return;
  }
  T(19);
  sound_restart(w, w->cycles - 38, 0xff); /* 6 have passed since, and 32 are the caller's for later */
  apu(g, CHANNELS, 0x0f);
  bool pause = R(PAUSE_MODE);
  if (UNLIKELY(pause)) {
    T(1);
  } else {
    T(7);
    pause = Z(PAUSE_SOUND) == 1;
    if (LIKELY(!pause)) T(2);
  }
  if (UNLIKELY(pause)) {
    run_pause(g);
  } else {
    T(32);
    CALL(0xf34b, run_square1(g));
    CALL(0xf34e, run_square2(g));
    CALL(0xf351, run_noise(g));
    CALL(0xf354, run_music(g));
    Z(AREA_MUSIC) = 0;
    Z(EVENT_MUSIC) = 0;
  }
  T(25);
  Z(SQUARE1_SOUND) = 0;
  Z(SQUARE2_SOUND) = 0;
  Z(NOISE_SOUND) = 0;
  Z(PAUSE_SOUND) = 0;
  u8 wave = R(DAC_COUNTER);
  bool rises = Z(AREA_MUSIC_PLAYING) & 3;
  if (rises) {
    T(10);
    R(DAC_COUNTER)++;
    rises = wave < 0x30;
    if (UNLIKELY(rises)) T(1);
  } else {
    T(1);
  }
  if (LIKELY(!rises)) {
    T(4);
    if (wave) R(DAC_COUNTER)--, T(6);
    else T(1);
  }
  T(10);
  apu(g, DAC, wave);
}
