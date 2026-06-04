#include <lcom/lcf.h>
#include "game.h"
#include "video.h"
#include "render_cursor.h"
#include "render_target.h"
#include "render_hud.h"
#include "render_menu.h"
#include "render_xpm.h"
#include "render_gameover.h"
#include "render_pause.h"
#include "images/game_background.xpm"

static void render_playing(const game_ctx_t *ctx) {
    bool     matching  = (ctx->mode == MODE_MATCHING);
    uint32_t cur_color = matching ? match_color_for(ctx->match_color_idx) : COLOR_CROSSHAIR;
   draw_xpm((xpm_map_t)f6434a0f5bca4b11d42b1b94a01f530c6oCqCJGJkWcksSJg, 0, 0);
   draw_hud(ctx);
    for (int i = 0; i < MAX_TARGETS; i++)
        if (ctx->targets[i].active) draw_target(&ctx->targets[i], matching);
    draw_cursor(ctx->cursor_x, ctx->cursor_y, cur_color);
}

void game_render(const game_ctx_t *ctx) {
    switch (ctx->state) {
        case GS_MENU:        render_menu(ctx);        break;
        case GS_DIFF_SELECT: render_diff_select(ctx); break;
        case GS_PLAYING:     render_playing(ctx);     break;
        case GS_PAUSED:      render_playing(ctx);
                             render_pause(ctx);       break;
        case GS_GAME_OVER:   render_game_over(ctx);   break;
        case GS_QUIT:                                 break;
    }
    vg_swap_buffers();
}
