#include "code.h"
void draw_fireball_explosion(G *g, u8 x) { original(g, 0xed09, 0, x, 0); }
void draw_fireball(G *g, u8 x) { original(g, 0xecde, 0, x, 0); }
void draw_bubble(G *g, u8 x) { original(g, 0xede1, 0, x, 0); }
void draw_flag(G *g, u8 x) { original(g, 0xe54b, 0, x, 0); }
void draw_enemy(G *g, u8 x) { original(g, 0xe87d, 0, x, 0); }
void draw_vine(G *g, u8 y) { original(g, 0xe435, 0, 0, y); }
void draw_hammer(G *g, u8 x) { original(g, 0xe4dc, 0, x, 0); }
void draw_coin(G *g, u8 x) { original(g, 0xe686, 0, x, 0); }
void draw_power_up(G *g) { original(g, 0xe6d2, 0, 0, 0); }
void draw_block(G *g, u8 x) { original(g, 0xebd1, 0, x, 0); }
void draw_chunks(G *g, u8 x) { original(g, 0xec53, 0, x, 0); }
void draw_intro_player(G *g) { original(g, 0xefa4, 0, 0, 0); }
void draw_player(G *g) { original(g, 0xeee9, 0, 0, 0); }
void draw_firebar(G *g, u8 y) { original(g, 0xeced, 0, 0, y); }
void draw_explosion(G *g, u8 a, u8 y) { original(g, 0xed17, a, 0, y); }
void draw_large_platform(G *g, u8 x) { original(g, 0xe5c8, 0, x, 0); }
void draw_small_platform(G *g, u8 x) { original(g, 0xed66, 0, x, 0); }
