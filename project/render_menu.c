#include <lcom/lcf.h>
#include "render_menu.h"
#include "render_cursor.h"
#include "video.h"
#include "font.h"
#include "images/background.xpm"

void draw_menu_background() {
    static uint32_t *cores_carregadas = NULL;
    static xpm_image_t img;
    static bool imagem_carregada = false;

    if (!imagem_carregada) {
        uint8_t *mapa_pixeis = xpm_load((xpm_map_t)_d25919e4acf40adbb18337ca7fd3277QoDygFNo8uE4TI0P, XPM_8_8_8_8, &img);
        if (mapa_pixeis != NULL) {
            cores_carregadas = (uint32_t *)mapa_pixeis;
            imagem_carregada = true;
        } else {
            return; 
        }
    }

    for (uint16_t y = 0; y < img.height; y++) {
        for (uint16_t x = 0; x < img.width; x++) {
            uint32_t cor_atual = cores_carregadas[y * img.width + x];
            screen_draw_pixel(x, y, cor_atual);
        }
    }
}

static void draw_uint32(uint32_t v, uint16_t x, uint16_t y, uint32_t col, uint8_t sc) {
    char buf[12]; int len = 0;
    if (v == 0) { buf[len++] = '0'; }
    else { uint32_t t = v; while (t) { buf[len++] = (char)('0' + t % 10); t /= 10; } }
    for (int a = 0, b = len - 1; a < b; a++, b--) { char t = buf[a]; buf[a] = buf[b]; buf[b] = t; }
    buf[len] = '\0';
    font_draw_string(buf, x, y, col, sc);
}

#define BTN_H       48u
#define BTN_W      300u
#define BTN_TEXT_OFF 13u

static void draw_button(const char *label, uint16_t btn_top, uint32_t col, bool selected) {
    uint16_t bx = (uint16_t)((SCREEN_W - BTN_W) / 2);
    if (selected) {
        screen_draw_rect(bx, btn_top, BTN_W, BTN_H, COLOR_UI_BG);
        screen_draw_rect_outline(bx, btn_top, BTN_W, BTN_H, col);
    }
    font_draw_string_centred(label, (uint16_t)(btn_top + BTN_TEXT_OFF),
                             selected ? col : COLOR_DARK_GRAY, 3);
}

void render_menu(const game_ctx_t *ctx) {
    draw_menu_background();
    font_draw_string_centred("AIMLABS", 90, COLOR_NEON_PINK, 5);

    const char *mode_names[3] = {"NORMAL", "MOVING", "MATCHING"};
    uint32_t    mode_cols[3]  = {COLOR_CYAN, COLOR_YELLOW, COLOR_GREEN};

    uint16_t btn_step = (uint16_t)(BTN_H + 22u);
    uint16_t btn_top0 = 200;
    for (int i = 0; i < GAME_MODE_COUNT; i++) {
        uint16_t bt = (uint16_t)(btn_top0 + i * btn_step);
        draw_button(mode_names[i], bt, mode_cols[i], ctx->menu_sel == i);
    }

    font_draw_string_centred("UP / DOWN  SELECT", 450, COLOR_GRAY, 1);
    font_draw_string_centred("ENTER OR CLICK  CONFIRM", 466, COLOR_GRAY, 1);
    font_draw_string_centred("ESC  QUIT", 482, COLOR_GRAY, 1);
    draw_cursor(ctx->cursor_x, ctx->cursor_y, COLOR_CROSSHAIR);
}

void render_diff_select(const game_ctx_t *ctx) {
    screen_fill(COLOR_BG);
    font_draw_string_centred("AIMLABS", 62, COLOR_WHITE, 5);

    const char *mode_names[3]  = {"NORMAL", "MOVING", "MATCHING"};
    uint32_t    mode_cols[3]   = {COLOR_CYAN, COLOR_YELLOW, COLOR_GREEN};
    font_draw_string_centred(mode_names[ctx->mode], 112, mode_cols[ctx->mode], 2);

    const char *diff_names[3] = {"EASY", "MED", "HARD"};
    uint32_t    diff_cols[3]  = {COLOR_GREEN, COLOR_YELLOW, COLOR_RED};
    uint16_t panel_w = 480, panel_x = (uint16_t)((SCREEN_W - panel_w) / 2);
    uint16_t panel_y = 138;
    screen_draw_rect(panel_x, panel_y, panel_w, 52, COLOR_UI_BG);
    screen_draw_rect_outline(panel_x, panel_y, panel_w, 52, COLOR_UI_BORDER);
    font_draw_string_centred("BEST SCORES", (uint16_t)(panel_y + 6), COLOR_GRAY, 1);
    for (int d = 0; d < DIFF_COUNT; d++) {
        uint16_t col_cx  = (uint16_t)(panel_x + 80 + d * 160);
        uint16_t label_x = (uint16_t)(col_cx - font_string_width(diff_names[d], 1) / 2);
        font_draw_string(diff_names[d], label_x, (uint16_t)(panel_y + 20), diff_cols[d], 1);
        uint32_t sv = ctx->high_score[ctx->mode][d];
        uint16_t sw = font_string_width(sv == 0 ? "0" : "00000", 2);
        draw_uint32(sv, (uint16_t)(col_cx - sw / 2), (uint16_t)(panel_y + 32), COLOR_WHITE, 2);
    }

    const char *diff_labels[3] = {"EASY", "MEDIUM", "HARD"};
    uint16_t btn_step = (uint16_t)(BTN_H + 20u);
    uint16_t btn_top0 = 208;
    for (int i = 0; i < DIFF_COUNT; i++) {
        uint16_t bt = (uint16_t)(btn_top0 + i * btn_step);
        draw_button(diff_labels[i], bt, diff_cols[i], ctx->diff_sel == i);
    }

    font_draw_string_centred("UP / DOWN  SELECT", 440, COLOR_GRAY, 1);
    font_draw_string_centred("ENTER OR CLICK  START", 456, COLOR_GRAY, 1);
    font_draw_string_centred("ESC  BACK", 472, COLOR_GRAY, 1);
    draw_cursor(ctx->cursor_x, ctx->cursor_y, COLOR_CROSSHAIR);
}


