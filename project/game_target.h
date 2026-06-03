#pragma once
#include "game.h"

void targets_clear(game_ctx_t *ctx);
void target_spawn(game_ctx_t *ctx);
bool target_hit(const target_t *t, int16_t cx, int16_t cy);
uint32_t spawn_interval_for(difficulty_t d);

uint32_t rng_next(game_ctx_t *ctx);
uint32_t rng_range(game_ctx_t *ctx, uint32_t lo, uint32_t hi);
