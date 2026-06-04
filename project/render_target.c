#include <lcom/lcf.h>
#include "render_target.h"
#include "video.h"

uint32_t blend_color(uint32_t c1, uint32_t c2, uint32_t alpha) {
    uint32_t inv = 255u - alpha;
    uint8_t r = (uint8_t)(((c1>>16&0xFF)*inv + (c2>>16&0xFF)*alpha) / 255u);
    uint8_t g = (uint8_t)(((c1>> 8&0xFF)*inv + (c2>> 8&0xFF)*alpha) / 255u);
    uint8_t b = (uint8_t)(((c1    &0xFF)*inv + (c2    &0xFF)*alpha) / 255u);
    return ((uint32_t)r<<16)|((uint32_t)g<<8)|b;
}

void draw_target(const target_t *t, bool matching_mode) {
    bool     fading   = (t->fade < FADE_FRAMES);
    uint32_t alpha    = fading ? (t->fade * 255u / FADE_FRAMES) : 255u;
    uint32_t pct      = fading ? 100u : t->lifetime * 100u / t->max_life;
    uint32_t full_col;
    if (matching_mode) {
        full_col = match_color_for(t->color_idx);
    } else {
        full_col = pct > 60 ? COLOR_GREEN : pct > 30 ? COLOR_YELLOW : COLOR_RED;
    }
    uint32_t col    = blend_color(COLOR_BG, full_col, alpha);
    uint32_t border = blend_color(COLOR_BG, COLOR_BLACK, alpha);

    screen_draw_rect(t->x, t->y, t->size, t->size, col);
    screen_draw_rect_outline(t->x, t->y, t->size, t->size, border);

    if (alpha > 128) {
        uint16_t mx = (uint16_t)(t->x + t->size/2);
        uint16_t my = (uint16_t)(t->y + t->size/2);
        uint32_t cross = blend_color(COLOR_BG, COLOR_BLACK, alpha);
        screen_draw_hline((uint16_t)(mx-4), my, 9, cross);
        screen_draw_vline(mx, (uint16_t)(my-4), 9, cross);
    }

    uint16_t by = (uint16_t)(t->y + t->size + 3);
    if (by + 4 < SCREEN_H) {
        screen_draw_rect(t->x, by, t->size, 4, COLOR_DARK_GRAY);
        uint16_t fill;
        uint32_t bar_col;
        if (fading) {
            fill    = (uint16_t)(t->size * t->fade / FADE_FRAMES);
            bar_col = blend_color(COLOR_BG, COLOR_GREEN, alpha);
        } else {
            fill    = (uint16_t)(t->size * pct / 100u);
            bar_col = full_col;
        }
        if (fill > 0) screen_draw_rect(t->x, by, fill, 4, bar_col);
    }
}
