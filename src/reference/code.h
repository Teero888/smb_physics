#ifndef SMB_REFERENCE_CODE_H
#define SMB_REFERENCE_CODE_H

/* The routines the files share. */
#include "game.h"

/* frame.c */
void set_scroll(G *g, u8 value);
void clear_screens(G *g);
void hide_sprites(G *g);
void draw_numbers(G *g, u8 which);
void add_digits(G *g, u8 y);

/* sound.c */
void play_sound(G *g);

/* modes.c */
void run_mode(G *g);

#endif
