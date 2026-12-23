#ifndef SMB_REFERENCE_CODE_H
#define SMB_REFERENCE_CODE_H

/* The routines the files share. */
#include "game.h"

enum { BITS = 0xc68a }; /* a table of 0x80, 0x40 ... 1 */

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
void load_area(G *g);
void choose_music(G *g);
void lose_life(G *g);

/* screens.c */
void next_mode_task(G *g);
void upload_player_colors(G *g);
void write_text(G *g, u8 text);
void draw_mushroom(G *g);
void run_screen(G *g);
void upload_column(G *g);
void upload_attributes(G *g);
void rotate_colors(G *g);
void upload_block(G *g, u8 kind, u8 x, u8 at);
void write_block(G *g, u8 block, u8 x);
void break_block(G *g, u8 x);
void replace_block(G *g, u8 block, u8 x);
void remove_block(G *g);

/* level.c */
void build_level(G *g);
void find_column(G *g, u8 column);
void remove_enemies(G *g, u8 kind);

/* control.c */
void run_game(G *g);
void update_columns(G *g);
void scroll_screen(G *g, u8 by);
void find_right_edge(G *g);
void control_player(G *g, u8 buttons);

/* not here yet */
void init_piranha(G *g, u8 x);
void update_status(G *g);
void update_number(G *g, u8 which);
void draw_intro_player(G *g);
void collapse_bridge(G *g);
void run_enemy(G *g, u8 x);
void place_player(G *g);
void draw_player(G *g);

#endif
