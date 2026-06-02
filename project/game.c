#include <lcom/lcf.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "game.h"
#include "video.h"
#include "font.h"
#include "rtc.h"

static uint32_t rng_next(game_ctx_t *ctx) {
    ctx->rng = ctx->rng * 1664525u + 1013904223u;
    return ctx->rng;
}
static uint32_t rng_range(game_ctx_t *ctx, uint32_t lo, uint32_t hi) {
    if (hi <= lo) return lo;
    return lo + rng_next(ctx) % (hi - lo + 1u);
}

static uint32_t spawn_interval_for(difficulty_t d) {
    switch (d) {
        case DIFF_EASY:   return SPAWN_INTERVAL_EASY;
        case DIFF_MEDIUM: return SPAWN_INTERVAL_MEDIUM;
        case DIFF_HARD:   return SPAWN_INTERVAL_HARD;
        default:          return SPAWN_INTERVAL_MEDIUM;
    }
}

static void targets_clear(game_ctx_t *ctx) {
    for (int i = 0; i < MAX_TARGETS; i++) ctx->targets[i].active = false;
}

static void target_spawn(game_ctx_t *ctx) {
    int slot = -1;
    for (int i = 0; i < MAX_TARGETS; i++)
        if (!ctx->targets[i].active) { slot = i; break; }
    if (slot < 0) return;
    uint16_t size = (uint16_t)rng_range(ctx, TARGET_MIN_SIZE, TARGET_MAX_SIZE);
    uint16_t x = (uint16_t)rng_range(ctx, 0, (uint32_t)(SCREEN_W - size - 1));
    uint16_t y = (uint16_t)rng_range(ctx, PLAY_Y, (uint32_t)(SCREEN_H - size - 1));
    ctx->targets[slot].active   = true;
    ctx->targets[slot].x        = x;
    ctx->targets[slot].y        = y;
    ctx->targets[slot].size     = size;
    ctx->targets[slot].lifetime = TARGET_LIFETIME;
    ctx->targets[slot].max_life = TARGET_LIFETIME;
    ctx->targets[slot].fade     = 0; /* starts invisible, fades in */
}

static bool target_hit(const target_t *t, int16_t cx, int16_t cy) {
    return cx >= (int16_t)t->x && cx < (int16_t)(t->x + t->size) &&
           cy >= (int16_t)t->y && cy < (int16_t)(t->y + t->size);
}

void game_init(game_ctx_t *ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->state    = GS_MENU;
    ctx->cursor_x = SCREEN_W / 2;
    ctx->cursor_y = SCREEN_H / 2;
    ctx->menu_sel = 1;
    ctx->rng      = rtc_get_seed();
    rtc_get_time(&ctx->rtc_h, &ctx->rtc_m, &ctx->rtc_s);
}

static void game_start(game_ctx_t *ctx) {
    ctx->state          = GS_PLAYING;
    ctx->score          = 0;
    ctx->hits           = 0;
    ctx->misses         = 0;
    ctx->streak         = 0;
    ctx->frame          = 0;
    ctx->time_left      = GAME_DURATION;
    ctx->spawn_timer    = 0;
    ctx->spawn_interval = spawn_interval_for(ctx->difficulty);
    targets_clear(ctx);
    target_spawn(ctx);
}

bool game_update(game_ctx_t *ctx, int16_t dx, int16_t dy, bool click) {
    int32_t nx = (int32_t)ctx->cursor_x + dx;
    int32_t ny = (int32_t)ctx->cursor_y - dy;
    if (nx < 0) nx = 0; if (ny < 0) ny = 0;
    if (nx >= SCREEN_W) nx = SCREEN_W - 1;
    if (ny >= SCREEN_H) ny = SCREEN_H - 1;
    ctx->cursor_x = (int16_t)nx;
    ctx->cursor_y = (int16_t)ny;

    switch (ctx->state) {
    case GS_MENU:
        if (click) { ctx->difficulty = (difficulty_t)ctx->menu_sel; game_start(ctx); }
        break;
    case GS_PLAYING:
        ctx->frame++;
        if (ctx->time_left > 0) ctx->time_left--;
        else { ctx->state = GS_GAME_OVER; break; }

        ctx->spawn_timer++;
        if (ctx->spawn_timer >= ctx->spawn_interval) {
            ctx->spawn_timer = 0; target_spawn(ctx);
        }
        for (int i = 0; i < MAX_TARGETS; i++) {
            if (!ctx->targets[i].active) continue;
            /* Advance fade-in */
            if (ctx->targets[i].fade < FADE_FRAMES)
                ctx->targets[i].fade++;
            /* Countdown only after fully visible */
            if (ctx->targets[i].fade >= FADE_FRAMES) {
                if (ctx->targets[i].lifetime > 0) ctx->targets[i].lifetime--;
                if (ctx->targets[i].lifetime == 0) {
                    ctx->targets[i].active = false;
                    ctx->misses++; ctx->streak = 0;
                }
            }
        }
        if (click) {
            int best = -1; uint16_t best_sz = 0xFFFF;
            for (int i = 0; i < MAX_TARGETS; i++) {
                if (!ctx->targets[i].active) continue;
                if (target_hit(&ctx->targets[i], ctx->cursor_x, ctx->cursor_y))
                    if (ctx->targets[i].size < best_sz) { best_sz = ctx->targets[i].size; best = i; }
            }
            if (best >= 0) {
                ctx->targets[best].active = false;
                ctx->hits++; ctx->streak++;
                /* Reward clicking early: life_pct high = target is fresh */
                uint32_t life_pct    = ctx->targets[best].lifetime * 100u / ctx->targets[best].max_life;
                uint32_t size_bonus  = (uint32_t)((TARGET_MAX_SIZE - best_sz) * 2u);
                uint32_t early_bonus = life_pct; /* 100 if clicked right away, 0 if last second */
                uint32_t streak_bonus = (ctx->streak >= 3) ? STREAK_BONUS : 0;
                ctx->score += BASE_SCORE_HIT + size_bonus + early_bonus + streak_bonus;
            } else {
                ctx->streak = 0;
            }
        }
        break;
    case GS_GAME_OVER:
        if (click) ctx->state = GS_MENU;
        break;
    }
    return true;
}

void game_handle_key(game_ctx_t *ctx, uint8_t sc) {
    switch (ctx->state) {
    case GS_MENU:

        if ((sc == 0x48 || sc == 0x11) && ctx->menu_sel > 0) ctx->menu_sel--;

        else if ((sc == 0x50 || sc == 0x1F) && ctx->menu_sel < 2) ctx->menu_sel++;

        else if (sc == 0x1C) { ctx->difficulty = (difficulty_t)ctx->menu_sel; game_start(ctx); }
        break;
    case GS_PLAYING:
        if (sc == 0x01) ctx->state = GS_GAME_OVER;
        break;
    case GS_GAME_OVER:
        if (sc == 0x1C || sc == 0x01) ctx->state = GS_MENU;
        break;
    }
}

void game_notify_rtc(game_ctx_t *ctx) {
    rtc_get_time(&ctx->rtc_h, &ctx->rtc_m, &ctx->rtc_s);
}

static void draw_cursor(int16_t cx, int16_t cy) {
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

/* Linearly interpolate two 0xRRGGBB colours. alpha=0→c1, alpha=255→c2 */
static uint32_t blend_color(uint32_t c1, uint32_t c2, uint32_t alpha) {
    uint32_t inv = 255u - alpha;
    uint8_t r = (uint8_t)(((c1>>16&0xFF)*inv + (c2>>16&0xFF)*alpha) / 255u);
    uint8_t g = (uint8_t)(((c1>> 8&0xFF)*inv + (c2>> 8&0xFF)*alpha) / 255u);
    uint8_t b = (uint8_t)(((c1    &0xFF)*inv + (c2    &0xFF)*alpha) / 255u);
    return ((uint32_t)r<<16)|((uint32_t)g<<8)|b;
}

static void draw_target(const target_t *t) {
    bool fading = (t->fade < FADE_FRAMES);

    /* Alpha: 0 = invisible (start of fade), 255 = fully visible */
    uint32_t alpha = fading ? (t->fade * 255u / FADE_FRAMES) : 255u;

    /* Target colour (green while fresh, stays green during fade-in) */
    uint32_t pct = fading ? 100u : t->lifetime * 100u / t->max_life;
    uint32_t full_col = pct > 60 ? COLOR_GREEN : pct > 30 ? COLOR_YELLOW : COLOR_RED;

    /* Blend target colour with background for fade-in */
    uint32_t col = blend_color(COLOR_BG, full_col, alpha);
    uint32_t border = blend_color(COLOR_BG, COLOR_BLACK, alpha);

    screen_draw_rect(t->x, t->y, t->size, t->size, col);
    screen_draw_rect_outline(t->x, t->y, t->size, t->size, border);

    /* Centre crosshair (only draw when mostly visible) */
    if (alpha > 128) {
        uint16_t mx = (uint16_t)(t->x + t->size/2);
        uint16_t my = (uint16_t)(t->y + t->size/2);
        uint32_t cross = blend_color(COLOR_BG, COLOR_BLACK, alpha);
        screen_draw_hline((uint16_t)(mx-4), my, 9, cross);
        screen_draw_vline(mx, (uint16_t)(my-4), 9, cross);
    }

    /* Bar below target:
       - During fade-in : fills left→right (shows target appearing)
       - After fade-in  : drains right→left (counts down lifetime) */
    uint16_t by = (uint16_t)(t->y + t->size + 3);
    if (by + 4 < SCREEN_H) {
        screen_draw_rect(t->x, by, t->size, 4, COLOR_DARK_GRAY);
        uint16_t fill;
        uint32_t bar_col;
        if (fading) {
            /* Fill proportional to fade progress */
            fill    = (uint16_t)(t->size * t->fade / FADE_FRAMES);
            bar_col = blend_color(COLOR_BG, COLOR_GREEN, alpha);
        } else {
            fill    = (uint16_t)(t->size * pct / 100u);
            bar_col = full_col;
        }
        if (fill > 0) screen_draw_rect(t->x, by, fill, 4, bar_col);
    }
}

static void draw_hud(const game_ctx_t *ctx) {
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

    uint32_t secs = ctx->time_left / TIMER_FREQ_HZ;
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

static void render_menu(const game_ctx_t *ctx) {
    screen_fill(COLOR_BG);
    font_draw_string_centred("AIMLABS", 80, COLOR_WHITE, 5);
    font_draw_string_centred("LCOM 2026", 135, COLOR_GRAY, 2);

    const char *labels[3] = {"EASY","MEDIUM","HARD"};
    uint32_t    cols[3]   = {COLOR_GREEN, COLOR_YELLOW, COLOR_RED};
    for (int i = 0; i < 3; i++) {
        bool sel = (ctx->menu_sel == i);
        uint16_t y = (uint16_t)(230 + i*70);
        if (sel) {
            uint16_t bw=280, bh=50, bx=(uint16_t)((SCREEN_W-bw)/2);
            screen_draw_rect(bx,(uint16_t)(y-8),bw,bh,COLOR_UI_BG);
            screen_draw_rect_outline(bx,(uint16_t)(y-8),bw,bh,cols[i]);
        }
        font_draw_string_centred(labels[i], y, sel ? cols[i] : COLOR_DARK_GRAY, 3);
    }
    font_draw_string_centred("UP / DOWN  SELECT", 460, COLOR_GRAY, 1);
    font_draw_string_centred("ENTER OR CLICK  START", 476, COLOR_GRAY, 1);
    font_draw_string_centred("ESC  QUIT", 492, COLOR_GRAY, 1);
    draw_cursor(ctx->cursor_x, ctx->cursor_y);
}

static void render_playing(const game_ctx_t *ctx) {
    screen_fill(COLOR_BG);
    draw_hud(ctx);
    for (int i = 0; i < MAX_TARGETS; i++)
        if (ctx->targets[i].active) draw_target(&ctx->targets[i]);
    draw_cursor(ctx->cursor_x, ctx->cursor_y);
}

static void render_game_over(const game_ctx_t *ctx) {
    screen_fill(COLOR_BG);
    font_draw_string_centred("GAME OVER", 110, COLOR_RED, 4);
    uint16_t px=260, py=210;
    screen_draw_rect(px, py, 280, 170, COLOR_UI_BG);
    screen_draw_rect_outline(px, py, 280, 170, COLOR_UI_BORDER);
    font_draw_string("SCORE",(uint16_t)(px+16),(uint16_t)(py+16),COLOR_GRAY,1);
    font_draw_uint(ctx->score,(uint16_t)(px+16),(uint16_t)(py+28),COLOR_WHITE,3);
    font_draw_string("HITS",(uint16_t)(px+16),(uint16_t)(py+80),COLOR_GRAY,1);
    font_draw_uint(ctx->hits,(uint16_t)(px+70),(uint16_t)(py+80),COLOR_GREEN,2);
    font_draw_string("MISS",(uint16_t)(px+150),(uint16_t)(py+80),COLOR_GRAY,1);
    font_draw_uint(ctx->misses,(uint16_t)(px+204),(uint16_t)(py+80),COLOR_RED,2);
    uint32_t acc=(ctx->hits+ctx->misses>0)?ctx->hits*100u/(ctx->hits+ctx->misses):0;
    font_draw_string("ACC",(uint16_t)(px+16),(uint16_t)(py+110),COLOR_GRAY,1);
    font_draw_uint(acc,(uint16_t)(px+16),(uint16_t)(py+122),COLOR_CYAN,2);
    font_draw_string("%",(uint16_t)(px+16+font_string_width("100",2)),(uint16_t)(py+122),COLOR_CYAN,2);
    font_draw_string_centred("CLICK OR ENTER - PLAY AGAIN", 420, COLOR_GRAY, 1);
}

void game_render(const game_ctx_t *ctx) {
    switch (ctx->state) {
        case GS_MENU:      render_menu(ctx);      break;
        case GS_PLAYING:   render_playing(ctx);   break;
        case GS_GAME_OVER: render_game_over(ctx); break;
    }
    vg_swap_buffers();
}
