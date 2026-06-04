#include <lcom/lcf.h>
#include "render_gameover.h"
#include "video.h"
#include "font.h"

void render_game_over(const game_ctx_t *ctx) {
    screen_fill(COLOR_BG);

    if (ctx->new_high_score)
        font_draw_string_centred("NEW HIGH SCORE!", 70, COLOR_YELLOW, 3);

    font_draw_string_centred("GAME OVER",
        (uint16_t)(ctx->new_high_score ? 110 : 90), COLOR_RED, 4);

    uint16_t px=260, py=210;
    screen_draw_rect(px, py, 280, 170, COLOR_UI_BG);
    screen_draw_rect_outline(px, py, 280, 170, COLOR_UI_BORDER);

    font_draw_string("SCORE",(uint16_t)(px+16),(uint16_t)(py+16),COLOR_GRAY,1);
    font_draw_uint(ctx->score,(uint16_t)(px+16),(uint16_t)(py+28),COLOR_WHITE,3);

    font_draw_string("BEST",(uint16_t)(px+160),(uint16_t)(py+16),COLOR_GRAY,1);
    font_draw_uint(ctx->high_score[ctx->mode][ctx->difficulty],
                   (uint16_t)(px+160),(uint16_t)(py+28),COLOR_YELLOW,2);

    font_draw_string("HITS",(uint16_t)(px+16),(uint16_t)(py+80),COLOR_GRAY,1);
    font_draw_uint(ctx->hits,(uint16_t)(px+70),(uint16_t)(py+80),COLOR_GREEN,2);
    font_draw_string("MISS",(uint16_t)(px+150),(uint16_t)(py+80),COLOR_GRAY,1);
    font_draw_uint(ctx->misses,(uint16_t)(px+204),(uint16_t)(py+80),COLOR_RED,2);

    uint32_t acc=(ctx->hits+ctx->misses>0)?ctx->hits*100u/(ctx->hits+ctx->misses):0;
    font_draw_string("ACC",(uint16_t)(px+16),(uint16_t)(py+110),COLOR_GRAY,1);
    font_draw_uint(acc,(uint16_t)(px+16),(uint16_t)(py+122),COLOR_CYAN,2);
    font_draw_string("%",(uint16_t)(px+16+font_string_width("100",2)),(uint16_t)(py+122),COLOR_CYAN,2);

    font_draw_string_centred("ENTER - PLAY AGAIN", 420, COLOR_GRAY, 1);
}
