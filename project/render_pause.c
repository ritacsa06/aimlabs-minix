#include <lcom/lcf.h>
#include "render_pause.h"
#include "video.h"
#include "font.h"

void render_pause(const game_ctx_t *ctx) {
    uint16_t pw = 320, ph = 220;
    uint16_t px = (uint16_t)((SCREEN_W - pw) / 2);
    uint16_t py = (uint16_t)((SCREEN_H - ph) / 2);

    screen_draw_rect(px, py, pw, ph, COLOR_UI_BG);
    screen_draw_rect_outline(px, py, pw, ph, COLOR_UI_BORDER);

    font_draw_string_centred("PAUSED", (uint16_t)(py + 20), COLOR_WHITE, 3);

    const char *options[2] = {"RESUME", "EXIT TO MENU"};
    uint32_t    ocols[2]   = {COLOR_GREEN, COLOR_RED};
    for (int i = 0; i < 2; i++) {
        bool sel = (ctx->pause_sel == i);
        uint16_t oy = (uint16_t)(py + 70 + i * 52);
        if (sel) {
            uint16_t bw = 220, bh = 36;
            uint16_t bx = (uint16_t)((SCREEN_W - bw) / 2);
            screen_draw_rect(bx, (uint16_t)(oy - 4), bw, bh, COLOR_BG);
            screen_draw_rect_outline(bx, (uint16_t)(oy - 4), bw, bh, ocols[i]);
        }
        font_draw_string_centred(options[i], (uint16_t)(oy + 8), sel ? ocols[i] : COLOR_GRAY, 2);
    }

    font_draw_string_centred("UP / DOWN  SELECT", (uint16_t)(py + ph - 20), COLOR_DARK_GRAY, 1);
}
