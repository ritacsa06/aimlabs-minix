#include <lcom/lcf.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "game.h"
#include "game_target.h"
#include "rtc.h"

void game_init(game_ctx_t *ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->state    = GS_MENU;
    ctx->cursor_x = SCREEN_W / 2;
    ctx->cursor_y = SCREEN_H / 2;
    ctx->menu_sel = 0;
    ctx->diff_sel = 0;
    ctx->rng      = rtc_get_seed();
    rtc_get_time(&ctx->rtc_h, &ctx->rtc_m, &ctx->rtc_s);
}


static void game_start(game_ctx_t *ctx) {
    ctx->state           = GS_PLAYING;
    ctx->score           = 0;
    ctx->hits            = 0;
    ctx->misses          = 0;
    ctx->streak          = 0;
    ctx->frame           = 0;
    ctx->time_left       = GAME_DURATION;
    ctx->spawn_timer     = 0;
    ctx->spawn_interval  = spawn_interval_for(ctx->difficulty);
    ctx->match_color_idx = (uint8_t)(rng_next(ctx) % MATCH_COLOR_COUNT);
    ctx->match_hits      = 0;
    targets_clear(ctx);
    target_spawn(ctx);
}

bool game_update(game_ctx_t *ctx, int16_t dx, int16_t dy, bool click) {
    if (ctx->state == GS_QUIT) return false;

    int32_t nx = (int32_t)ctx->cursor_x + dx;
    int32_t ny = (int32_t)ctx->cursor_y - dy;
    if (nx < 0) nx = 0; if (ny < 0) ny = 0;
    if (nx >= SCREEN_W) nx = SCREEN_W - 1;
    if (ny >= SCREEN_H) ny = SCREEN_H - 1;
    ctx->cursor_x = (int16_t)nx;
    ctx->cursor_y = (int16_t)ny;

    switch (ctx->state) {

    case GS_MENU:
        if (click) {
            ctx->mode  = (game_mode_t)ctx->menu_sel;
            ctx->state = GS_DIFF_SELECT;
        }
        break;

    case GS_DIFF_SELECT:
        if (click) { ctx->difficulty = (difficulty_t)ctx->diff_sel; game_start(ctx); }
        break;

    case GS_PLAYING:
        ctx->frame++;

        if (ctx->time_left > 0) {
            ctx->time_left--;
        } else {
            ctx->state = GS_GAME_OVER;
            ctx->new_high_score = false;
            if (ctx->score > ctx->high_score[ctx->mode][ctx->difficulty]) {
                ctx->high_score[ctx->mode][ctx->difficulty] = ctx->score;
                ctx->new_high_score = true;
            }
            break;
        }

        ctx->spawn_timer++;
        if (ctx->spawn_timer >= ctx->spawn_interval) {
            ctx->spawn_timer = 0;
            target_spawn(ctx);
        }

        for (int i = 0; i < MAX_TARGETS; i++) {
            if (!ctx->targets[i].active) continue;

            if (ctx->targets[i].fade < FADE_FRAMES)
                ctx->targets[i].fade++;

            if (ctx->targets[i].fade >= FADE_FRAMES) {
                if (ctx->targets[i].lifetime > 0) ctx->targets[i].lifetime--;
                if (ctx->targets[i].lifetime == 0) {
                    ctx->targets[i].active = false;
                    if (ctx->mode != MODE_MATCHING ||
                        ctx->targets[i].color_idx == ctx->match_color_idx) {
                        ctx->misses++; ctx->streak = 0;
                    }
                    continue;
                }
            }

            if (ctx->targets[i].vx != 0) {
                int32_t tx = (int32_t)ctx->targets[i].x + ctx->targets[i].vx;
                if (tx < 0) {
                    tx = 0;
                    ctx->targets[i].vx = (int8_t)(-ctx->targets[i].vx);
                } else if (tx + ctx->targets[i].size > SCREEN_W) {
                    tx = (int32_t)(SCREEN_W - ctx->targets[i].size);
                    ctx->targets[i].vx = (int8_t)(-ctx->targets[i].vx);
                }
                ctx->targets[i].x = (uint16_t)tx;
            }
        }

        if (click) {
            int best = -1; uint16_t best_sz = 0xFFFF;
            bool hit_wrong_color = false;
            for (int i = 0; i < MAX_TARGETS; i++) {
                if (!ctx->targets[i].active) continue;
                if (!target_hit(&ctx->targets[i], ctx->cursor_x, ctx->cursor_y)) continue;
                if (ctx->mode == MODE_MATCHING &&
                    ctx->targets[i].color_idx != ctx->match_color_idx) {
                    hit_wrong_color = true;
                    continue;
                }
                if (ctx->targets[i].size < best_sz) { best_sz = ctx->targets[i].size; best = i; }
            }
            if (best >= 0) {
                ctx->targets[best].active = false;
                ctx->hits++; ctx->streak++;
                uint32_t life_pct   = ctx->targets[best].lifetime * 100u / ctx->targets[best].max_life;
                uint32_t size_bonus = (uint32_t)((TARGET_MAX_SIZE - best_sz) * 2u);
                uint32_t base       = BASE_SCORE_HIT + size_bonus + life_pct;
                uint32_t mult       = ctx->streak < 10 ? ctx->streak : 10;
                if (mult < 1) mult = 1;
                ctx->score += base * mult;
            } else if (!hit_wrong_color) {
                ctx->streak = 0;
            }
        }
        break;

    case GS_PAUSED:
        (void)click;
        break;
    case GS_GAME_OVER:
        (void)click;
        break;
    case GS_QUIT:
        break;
    }
    return true;
}

void game_handle_key(game_ctx_t *ctx, uint8_t sc) {
    switch (ctx->state) {
    case GS_MENU:
        if ((sc == 0x48 || sc == 0x11) && ctx->menu_sel > 0)
            ctx->menu_sel--;
        else if ((sc == 0x50 || sc == 0x1F) && ctx->menu_sel < GAME_MODE_COUNT - 1)
            ctx->menu_sel++;
        else if (sc == 0x1C) { ctx->mode = (game_mode_t)ctx->menu_sel; ctx->state = GS_DIFF_SELECT; }
        else if (sc == 0x01) ctx->state = GS_QUIT;
        break;
    case GS_DIFF_SELECT:
        if ((sc == 0x48 || sc == 0x11) && ctx->diff_sel > 0)
            ctx->diff_sel--;
        else if ((sc == 0x50 || sc == 0x1F) && ctx->diff_sel < DIFF_COUNT - 1)
            ctx->diff_sel++;
        else if (sc == 0x1C) { ctx->difficulty = (difficulty_t)ctx->diff_sel; game_start(ctx); }
        else if (sc == 0x01) { ctx->state = GS_MENU; }
        break;
    case GS_PLAYING:
        if (sc == 0x01) {
            ctx->state     = GS_PAUSED;
            ctx->pause_sel = 0;
        } else if (sc == 0x12) { 
            ctx->state = GS_MENU;
        }
        break;
    case GS_PAUSED:
        if (sc == 0x48 || sc == 0x11) ctx->pause_sel = 0;
        else if (sc == 0x50 || sc == 0x1F) ctx->pause_sel = 1;
        else if (sc == 0x1C) {
            if (ctx->pause_sel == 0) ctx->state = GS_PLAYING;
            else                     ctx->state = GS_MENU;
        } else if (sc == 0x01) {
            ctx->state = GS_PLAYING;
        }
        break;
    case GS_GAME_OVER:
        if (sc == 0x1C) ctx->state = GS_MENU;
        break;
    case GS_QUIT:
        break;
    }
}

void game_notify_rtc(game_ctx_t *ctx) {
    rtc_get_time(&ctx->rtc_h, &ctx->rtc_m, &ctx->rtc_s);
}
