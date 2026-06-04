#include <lcom/lcf.h>
#include <stdint.h>
#include "render_xpm.h"
#include "game.h"
#include "video.h"

void draw_xpm(xpm_map_t xpm, int16_t x, int16_t y) {
    static const void *cached_xpm = NULL;
    static xpm_image_t img;
    static uint32_t *pixels = NULL;

    if (cached_xpm != (const void *)xpm) {
        uint8_t *data = xpm_load(xpm, XPM_8_8_8_8, &img);
        if (data == NULL) return;
        pixels = (uint32_t *)data;
        cached_xpm = (const void *)xpm;
    }

    int16_t start_x = x;
    int16_t start_y = y;
    int16_t end_x = start_x + img.width;
    int16_t end_y = start_y + img.height;

    if (end_x <= 0 || end_y <= 0 || start_x >= SCREEN_W || start_y >= SCREEN_H)
        return;

    int16_t rx0 = (start_x < 0) ? -start_x : 0;
    int16_t ry0 = (start_y < 0) ? -start_y : 0;

    for (int16_t ry = ry0; ry < img.height && start_y + ry < SCREEN_H; ry++) {
        for (int16_t rx = rx0; rx < img.width && start_x + rx < SCREEN_W; rx++) {
            uint32_t cor = pixels[ry * img.width + rx];
            screen_draw_pixel((uint16_t)(start_x + rx), (uint16_t)(start_y + ry), cor);
        }
    }
}

