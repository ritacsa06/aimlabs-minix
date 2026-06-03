#include <lcom/lcf.h>
#include "render_hud.h"
#include "video.h"
#include "font.h"

void draw_hud(const game_ctx_t *ctx) {
    screen_draw_rect(0, 0, SCREEN_W, HUD_HEIGHT, COLOR_UI_BG);
    screen_draw_hline(0, HUD_HEIGHT-1, SCREEN_W, COLOR_UI_BORDER);
    uint8_t sc = 2;
    uint16_t yt = (uint16_t)((HUD_HEIGHT - 7*sc) / 2);

    font_draw_string("SCORE", 10, yt, COLOR_GRAY, 1);
    font_draw_uint(ctx->score, 10, (uint16_t)(yt+9), COLOR_WHITE, sc);

    font_draw_string("HITS", 150, yt, COLOR_GRAY, 1);
    font_draw_uint(ctx->hits, 150, (uint16_t)(yt+9), COLOR_GREEN, sc);

    font_draw_string("MISS", 230, yt, COLOR_GRAY, 1);
    font_draw_uint(ctx->misses, 230, (uint16_t)(yt+9), COLOR_RED, sc);

    uint32_t acc = (ctx->hits+ctx->misses > 0) ? ctx->hits*100u/(ctx->hits+ctx->misses) : 0;
    font_draw_string("ACC", 320, yt, COLOR_GRAY, 1);
    font_draw_uint(acc, 320, (uint16_t)(yt+9), COLOR_CYAN, sc);
    font_draw_string("%", (uint16_t)(320+font_string_width("100",sc)), (uint16_t)(yt+9), COLOR_CYAN, sc);

    uint32_t secs  = ctx->time_left / TIMER_FREQ_HZ;
    uint32_t bar_w = 160u, fill = bar_w * secs / GAME_DURATION_S;
    uint16_t bx = 410, bby = (uint16_t)(HUD_HEIGHT/2-6);
    screen_draw_rect(bx, bby, (uint16_t)bar_w, 12, COLOR_DARK_GRAY);
    uint32_t tc = secs>15 ? COLOR_GREEN : secs>5 ? COLOR_YELLOW : COLOR_RED;
    if (fill > 0) screen_draw_rect(bx, bby, (uint16_t)fill, 12, tc);
    font_draw_uint(secs, (uint16_t)(bx+bar_w+5), (uint16_t)(bby+2), COLOR_WHITE, 1);

    if (ctx->streak >= 3) {
        font_draw_string("STREAK", 600, yt, COLOR_ORANGE, 1);
        font_draw_uint(ctx->streak, 600, (uint16_t)(yt+9), COLOR_YELLOW, sc);
    }

    char tbuf[9];
    tbuf[0]=(char)('0'+ctx->rtc_h/10); tbuf[1]=(char)('0'+ctx->rtc_h%10);
    tbuf[2]=':';
    tbuf[3]=(char)('0'+ctx->rtc_m/10); tbuf[4]=(char)('0'+ctx->rtc_m%10);
    tbuf[5]=':';
    tbuf[6]=(char)('0'+ctx->rtc_s/10); tbuf[7]=(char)('0'+ctx->rtc_s%10);
    tbuf[8]='\0';
    font_draw_string(tbuf, (uint16_t)(SCREEN_W - font_string_width(tbuf,1) - 6), yt, COLOR_GRAY, 1);
}
