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
void load_area(G *g);
void choose_music(G *g);
void lose_life(G *g);
void run_mode(G *g);

/* screens.c */
void next_mode_task(G *g);
void upload_player_colors(G *g);
void write_text(G *g, u8 text);
void draw_mushroom(G *g);
void run_screen(G *g);
void upload_column(G *g);
void upload_attributes(G *g);
void rotate_colors(G *g);
void upload_tiles(G *g, u8 tiles, u8 at);
void upload_block(G *g, u8 kind, u8 x, u8 at);
void write_block(G *g, u8 block, u8 x);
void break_block(G *g, u8 x);
void replace_block(G *g, u8 block, u8 x);
void remove_block(G *g);

/* level.c */
void remove_enemies(G *g, u8 kind);
void find_column(G *g, u8 column);
void build_level(G *g);

/* move.c */
u8 move_x(G *g, u8 object);
u8 move_player_x(G *g);
u8 move_enemy_x(G *g, u8 x);
void apply_gravity(G *g, u8 up, u8 object);
void move_player_y(G *g);
void move_block_y(G *g, u8 object);
void enemy_falls(G *g, u8 x, u8 gravity, u8 max_speed);
void enemy_falls_defeated(G *g, u8 x);
void falling_platform_moves(G *g, u8 x);
void enemy_jumps(G *g, u8 x);
void drop_platform_moves(G *g, u8 x);
void enemy_sinks(G *g, u8 x);
void paratroopa_moves(G *g, u8 x, bool up);
void platform_moves(G *g, u8 x, bool up);
void locate_player(G *g);
void locate_bubble(G *g, u8 x);
void locate_fireball(G *g, u8 x);
void locate_misc(G *g, u8 x);
void locate_enemy(G *g, u8 x);
void locate_blocks(G *g, u8 x);
u8 outside_x(G *g, u8 object);
void player_outside(G *g);
void fireball_outside(G *g, u8 x);
void bubble_outside(G *g, u8 x);
void misc_outside(G *g, u8 x);
void enemy_outside(G *g, u8 x);
void block_outside(G *g, u8 x);

/* control.c */
void find_right_edge(G *g);
void update_columns(G *g);
void scroll_screen(G *g, u8 by);
void control_player(G *g, u8 buttons);
void next_area(G *g);
void run_game(G *g);

/* objects.c */
void update_number(G *g, u8 which);
void update_status(G *g);
void add_points(G *g);
void add_coin(G *g);
void run_score(G *g, u8 x);
void run_clock(G *g);
void start_bubble(G *g, u8 x);
void run_fireballs(G *g);
void run_whirlpools(G *g);
void run_flagpole(G *g);
void run_spring(G *g, u8 x);
void grow_vine(G *g, u8 x, u8 block);
void run_vine(G *g, u8 x);
void run_bullet(G *g, u8 x);
void run_cannons(G *g);
bool take_hammer(G *g);
void run_misc(G *g);
void start_power_up(G *g);
void run_power_up(G *g);
void place_block(G *g, u8 x);
void hit_block(G *g, u8 block);
void run_block(G *g, u8 x);
void replace_bumped(G *g);

/* enemies.c */
void erase_enemy(G *g, u8 x);
void erase_enemies(G *g);
void stop_enemy_y(G *g, u8 x);
int distance_from_player(G *g, u8 x);
u8 next_flame_time(G *g);
void init_piranha(G *g, u8 x);
void enemy_walks(G *g, u8 x);
void enemy_hops(G *g, u8 x);
void hammer_bro_jumps(G *g, u8 x, u8 speed);
void swing_x(G *g, u8 x, u8 most);
void move_swinging(G *g, u8 x);
void drop_if_outside(G *g, u8 x);
void show_enemy(G *g, u8 x);
void run_enemy(G *g, u8 x);

/* bowser.c */
void collapse_bridge(G *g);
void run_bowser(G *g, u8 x);
void flame_moves(G *g, u8 x);
void run_firework(G *g, u8 x);
void run_star_flag(G *g, u8 x);

/* platforms.c */
void run_large_platform(G *g, u8 x);
void run_small_platform(G *g, u8 x);

/* contact.c */
u8 find_box(G *g, u8 object, u8 kind);
void find_fireball_box(G *g, u8 x);
void find_misc_box(G *g, u8 x);
void find_enemy_box(G *g, u8 x);
void find_small_box(G *g, u8 x);
void find_large_box(G *g, u8 x);
bool meets_player(G *g, u8 box);
bool player_away(G *g);
u8 enemy_box(G *g, u8 x);
void force_injury(G *g, u8 a);
void injure_player(G *g);
void show_score(G *g, u8 x, u8 which);
void reverse_enemy(G *g, u8 x);
void defeat_enemy(G *g, u8 x);
void fireball_meets_enemies(G *g, u8 x);
void player_meets_hammer(G *g, u8 x);
void player_meets_enemy(G *g, u8 x);
void enemies_meet(G *g, u8 x);

/* ground.c */
u8 block_at(G *g, u8 across, u8 object, u8 point);
void stop_player(G *g);
void player_meets_level(G *g);
void stun_enemy(G *g, u8 x);
void demote_enemy(G *g, u8 x, u8 kind);
void enemy_bounces(G *g, u8 x);
void enemy_meets_level(G *g, u8 x);
void fireball_meets_level(G *g, u8 x);

/* draw.c */
void fill2(G *g, u8 at, u8 value);
void draw_vine(G *g, u8 which);
void draw_hammer(G *g, u8 x);
void draw_flag(G *g, u8 x);
void draw_coin(G *g, u8 x);
void draw_power_up(G *g);
void draw_large_platform(G *g, u8 x);
void draw_small_platform(G *g, u8 x);
void draw_block(G *g, u8 x);
void draw_chunks(G *g, u8 x);
void draw_firebar(G *g, u8 at);
void draw_fireball(G *g, u8 x);
void draw_explosion(G *g, u8 step, u8 at);
void draw_fireball_explosion(G *g, u8 x);
void draw_bubble(G *g, u8 x);
void draw_enemy(G *g, u8 x);
void draw_intro_player(G *g);
void draw_player(G *g);

#endif
