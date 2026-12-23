#include "code.h"
void init_piranha(G *g, u8 x) { original(g, 0xc787, 0, x, 0); }
void update_status(G *g) { original(g, 0xbc30, 0, 0, 0); }
void update_number(G *g, u8 a) { original(g, 0xbc36, a, 0, 0); }
void draw_intro_player(G *g) { original(g, 0xefa4, 0, 0, 0); }
void collapse_bridge(G *g) { original(g, 0xcfec, 0, 0, 0); }
void run_enemy(G *g, u8 x) { original(g, 0xc047, 0, x, 0); }
void place_player(G *g) { original(g, 0xf12a, 0, 0, 0); }
void draw_player(G *g) { original(g, 0xeee9, 0, 0, 0); }
void run_game(G *g) { original(g, 0xaeea, 0, 0, 0); }
void update_columns(G *g) { original(g, 0xaf6f, 0, 0, 0); }
void scroll_screen(G *g, u8 y) { original(g, 0xafc4, 0, 0, y); }
void find_right_edge(G *g) { original(g, 0xb038, 0, 0, 0); }
void control_player(G *g, u8 a) { original(g, 0xb0e6, a, 0, 0); }
