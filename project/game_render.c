#include <lcom/lcf.h>
#include "game.h"
#include "video.h"
#include "render_cursor.h"
#include "render_target.h"
#include "render_hud.h"
#include "render_menu.h"
#include "render_gameover.h"
#include "render_pause.h"

static void render_playing(const game_ctx_t *ctx) {
    screen_fill(COLOR_BG);
    draw_hud(ctx);
    for (int i = 0; i < MAX_TARGETS; i++)
        if (ctx->targets[i].active) draw_target(&ctx->targets[i]);
    draw_cursor(ctx->cursor_x, ctx->cursor_y);
}

void game_render(const game_ctx_t *ctx) {
    switch (ctx->state) {
        case GS_MENU:      render_menu(ctx);      break;
        case GS_PLAYING:   render_playing(ctx);   break;
        case GS_PAUSED:    render_playing(ctx);
                           render_pause(ctx);     break;
        case GS_GAME_OVER: render_game_over(ctx); break;
    }
    vg_swap_buffers();
}
