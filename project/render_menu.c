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

void render_menu(const game_ctx_t *ctx) {
    draw_menu_background();
    font_draw_string_centred("AIMLABS", 90, COLOR_NEON_PINK, 5);

    /* Best scores panel */
    const char *diff_names[4] = {"EASY","MED","HARD","MOV"};
    uint32_t    diff_cols[4]  = {COLOR_GREEN, COLOR_YELLOW, COLOR_RED, COLOR_CYAN};
    uint16_t panel_w = 480, panel_x = (uint16_t)((SCREEN_W - panel_w) / 2);
    uint16_t panel_y = 158;
    screen_draw_rect(panel_x, panel_y, panel_w, 52, COLOR_UI_BG);
    screen_draw_rect_outline(panel_x, panel_y, panel_w, 52, COLOR_UI_BORDER);
    font_draw_string_centred("BEST SCORES", (uint16_t)(panel_y + 6), COLOR_GRAY, 1);
    for (int i = 0; i < 4; i++) {
        uint16_t col_cx  = (uint16_t)(panel_x + 60 + i * 120);
        uint16_t label_x = (uint16_t)(col_cx - font_string_width(diff_names[i], 1) / 2);
        font_draw_string(diff_names[i], label_x, (uint16_t)(panel_y + 20), diff_cols[i], 1);
        char sbuf[12]; int slen = 0;
        uint32_t sv = ctx->high_score[i];
        if (sv == 0) { sbuf[slen++] = '0'; }
        else { uint32_t t=sv; while(t){sbuf[slen++]=(char)('0'+t%10);t/=10;} }
        for (int a=0,b=slen-1;a<b;a++,b--){char t=sbuf[a];sbuf[a]=sbuf[b];sbuf[b]=t;}
        sbuf[slen]='\0';
        uint16_t sw = font_string_width(sbuf, 2);
        font_draw_string(sbuf, (uint16_t)(col_cx - sw/2), (uint16_t)(panel_y + 32), COLOR_WHITE, 2);
    }

    /* Difficulty selector */
    const char *labels[4] = {"EASY","MEDIUM","HARD","MOVING"};
    uint32_t    cols[4]   = {COLOR_GREEN, COLOR_YELLOW, COLOR_RED, COLOR_CYAN};
    for (int i = 0; i < 4; i++) {
        bool sel = (ctx->menu_sel == i);
        uint16_t y = (uint16_t)(240 + i*58);
        if (sel) {
            uint16_t bw=280, bh=44, bx=(uint16_t)((SCREEN_W-bw)/2);
            screen_draw_rect(bx,(uint16_t)(y-6),bw,bh,COLOR_UI_BG);
            screen_draw_rect_outline(bx,(uint16_t)(y-6),bw,bh,cols[i]);
        }
        font_draw_string_centred(labels[i], y, sel ? cols[i] : COLOR_DARK_GRAY, 3);
    }
    font_draw_string_centred("UP / DOWN  SELECT", 482, COLOR_GRAY, 1);
    font_draw_string_centred("ENTER OR CLICK  START", 498, COLOR_GRAY, 1);
    font_draw_string_centred("ESC  QUIT", 514, COLOR_GRAY, 1);
    draw_cursor(ctx->cursor_x, ctx->cursor_y);
}


