#include <lcom/lcf.h>
#include <stdint.h>
#include <stdbool.h>
#include "game_target.h"

uint32_t rng_next(game_ctx_t *ctx) {
    ctx->rng = ctx->rng * 1664525u + 1013904223u;
    return ctx->rng;
}

uint32_t rng_range(game_ctx_t *ctx, uint32_t lo, uint32_t hi) {
    if (hi <= lo) return lo;
    return lo + rng_next(ctx) % (hi - lo + 1u);
}

uint32_t spawn_interval_for(difficulty_t d) {
    switch (d) {
        case DIFF_EASY:   return SPAWN_INTERVAL_EASY;
        case DIFF_MEDIUM: return SPAWN_INTERVAL_MEDIUM;
        case DIFF_HARD:   return SPAWN_INTERVAL_HARD;
        default:          return SPAWN_INTERVAL_MEDIUM;
    }
}

void targets_clear(game_ctx_t *ctx) {
    for (int i = 0; i < MAX_TARGETS; i++)
        ctx->targets[i].active = false;
}

void target_spawn(game_ctx_t *ctx) {
    int slot = -1;
    for (int i = 0; i < MAX_TARGETS; i++)
        if (!ctx->targets[i].active) { slot = i; break; }
    if (slot < 0) return;

    uint16_t size = (uint16_t)rng_range(ctx, TARGET_MIN_SIZE, TARGET_MAX_SIZE);
    uint16_t x    = (uint16_t)rng_range(ctx, 0, (uint32_t)(SCREEN_W - size - 1));
    uint16_t y    = (uint16_t)rng_range(ctx, PLAY_Y, (uint32_t)(SCREEN_H - size - 1));

    ctx->targets[slot].active    = true;
    ctx->targets[slot].x         = x;
    ctx->targets[slot].y         = y;
    ctx->targets[slot].size      = size;
    ctx->targets[slot].lifetime  = TARGET_LIFETIME;
    ctx->targets[slot].max_life  = TARGET_LIFETIME;
    ctx->targets[slot].fade      = 0;
    uint8_t cidx = (uint8_t)(rng_next(ctx) % MATCH_COLOR_COUNT);
    if (ctx->mode == MODE_MATCHING) {
        uint8_t counts[MATCH_COLOR_COUNT] = {0, 0, 0, 0};
        for (int i = 0; i < MAX_TARGETS; i++)
            if (ctx->targets[i].active)
                counts[ctx->targets[i].color_idx]++;
        if (counts[cidx] >= 3) {
            uint8_t avail[MATCH_COLOR_COUNT]; int nav = 0;
            for (int c = 0; c < MATCH_COLOR_COUNT; c++)
                if (counts[c] < 3) avail[nav++] = (uint8_t)c;
            if (nav > 0) cidx = avail[rng_next(ctx) % (uint32_t)nav];
        }

        ctx->match_hits++;
        if (ctx->match_hits >= MATCH_CHANGE_EVERY) {
            ctx->match_hits = 0;
            ctx->match_color_idx = (uint8_t)((ctx->match_color_idx + 1) % MATCH_COLOR_COUNT);
        }
    }
    ctx->targets[slot].color_idx = cidx;

    if (ctx->mode == MODE_MOVING) {
        int8_t speed = (int8_t)(1 + rng_next(ctx) % 3);
        ctx->targets[slot].vx = (rng_next(ctx) & 1) ? speed : (int8_t)(-speed);
    } else {
        ctx->targets[slot].vx = 0;
    }
}

bool target_hit(const target_t *t, int16_t cx, int16_t cy) {
    return cx >= (int16_t)t->x && cx < (int16_t)(t->x + t->size) &&
           cy >= (int16_t)t->y && cy < (int16_t)(t->y + t->size);
}
