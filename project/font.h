#pragma once
#include <stdint.h>

void     font_draw_char(char c, uint16_t x, uint16_t y, uint32_t color, uint8_t scale);
void     font_draw_string(const char *s, uint16_t x, uint16_t y, uint32_t color, uint8_t scale);
void     font_draw_string_centred(const char *s, uint16_t y, uint32_t color, uint8_t scale);
void     font_draw_uint(uint32_t n, uint16_t x, uint16_t y, uint32_t color, uint8_t scale);
uint16_t font_string_width(const char *s, uint8_t scale);
