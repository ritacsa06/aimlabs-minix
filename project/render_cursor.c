#include <lcom/lcf.h>
#include "render_cursor.h"
#include "video.h"
#include "game.h"

void draw_cursor(int16_t cx, int16_t cy) {
    int arm = CURSOR_RADIUS + 5;
    uint16_t x = (uint16_t)cx, y = (uint16_t)cy;
    if (cx - arm >= 0)
        screen_draw_hline((uint16_t)(cx-arm), y, (uint16_t)(arm-CURSOR_RADIUS-1), COLOR_CROSSHAIR);
    if (cx + CURSOR_RADIUS + 1 < SCREEN_W)
        screen_draw_hline((uint16_t)(cx+CURSOR_RADIUS+1), y, (uint16_t)(arm-CURSOR_RADIUS-1), COLOR_CROSSHAIR);
    if (cy - arm >= 0)
        screen_draw_vline(x, (uint16_t)(cy-arm), (uint16_t)(arm-CURSOR_RADIUS-1), COLOR_CROSSHAIR);
    if (cy + CURSOR_RADIUS + 1 < SCREEN_H)
        screen_draw_vline(x, (uint16_t)(cy+CURSOR_RADIUS+1), (uint16_t)(arm-CURSOR_RADIUS-1), COLOR_CROSSHAIR);
    screen_draw_rect_outline((uint16_t)(cx-CURSOR_RADIUS),(uint16_t)(cy-CURSOR_RADIUS),
                              (uint16_t)(CURSOR_RADIUS*2),(uint16_t)(CURSOR_RADIUS*2), COLOR_CROSSHAIR);
    screen_draw_rect((uint16_t)(x-1),(uint16_t)(y-1), 3, 3, COLOR_RED);
}
