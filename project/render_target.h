#pragma once
#include <stdint.h>
#include "game.h"

uint32_t blend_color(uint32_t c1, uint32_t c2, uint32_t alpha);
void     draw_target(const target_t *t, bool matching_mode);
