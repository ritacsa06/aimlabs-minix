#pragma once
#include "game.h"
void render_menu(const game_ctx_t *ctx);
void render_diff_select(const game_ctx_t *ctx);
void draw_xpm(xpm_map_t xpm, int16_t x, int16_t y);
void draw_xpm_centered(xpm_map_t xpm);
