#pragma once
#include <stdint.h>
#include <stdbool.h>

#define SCREEN_W   800
#define SCREEN_H   600
#define HUD_HEIGHT  40
#define PLAY_Y     HUD_HEIGHT

#define TIMER_FREQ_HZ      60u
#define GAME_DURATION_S    60u
#define GAME_DURATION      (GAME_DURATION_S * TIMER_FREQ_HZ)

#define MAX_TARGETS        5
#define TARGET_MIN_SIZE   35
#define TARGET_MAX_SIZE   90
#define TARGET_LIFETIME   (3 * TIMER_FREQ_HZ)
#define FADE_FRAMES       (TIMER_FREQ_HZ / 2)  /* 0.5 s fade-in */

#define SPAWN_INTERVAL_EASY   120u
#define SPAWN_INTERVAL_MEDIUM  75u
#define SPAWN_INTERVAL_HARD    45u
#define SPAWN_INTERVAL_MOVING  60u

#define BASE_SCORE_HIT   100u
/* Streak multiplier: hits × streak (capped at ×10) — no fixed bonus needed */
#define CURSOR_RADIUS     10

typedef enum { GS_MENU = 0, GS_PLAYING, GS_GAME_OVER } game_state_t;
typedef enum { DIFF_EASY = 0, DIFF_MEDIUM = 1, DIFF_HARD = 2, DIFF_MOVING = 3 } difficulty_t;
#define DIFF_COUNT 4

typedef struct {
    bool     active;
    uint16_t x, y;
    uint16_t size;
    uint32_t lifetime;    /* counts DOWN from max_life → 0 */
    uint32_t max_life;
    uint32_t fade;        /* counts UP from 0 → FADE_FRAMES (fully visible) */
    int8_t   vx;          /* horizontal velocity in pixels/frame (Moving mode) */
} target_t;

typedef struct {
    game_state_t state;
    difficulty_t difficulty;
    int16_t  cursor_x, cursor_y;
    uint32_t score, hits, misses, streak, frame;
    uint32_t time_left, spawn_timer, spawn_interval;
    target_t targets[MAX_TARGETS];
    int      menu_sel;
    uint8_t  rtc_h, rtc_m, rtc_s;
    uint32_t rng;
    /* High scores per difficulty, persistent for the session */
    uint32_t high_score[DIFF_COUNT];
    bool     new_high_score;  /* set when current run beats the record */
} game_ctx_t;

void game_init(game_ctx_t *ctx);
bool game_update(game_ctx_t *ctx, int16_t dx, int16_t dy, bool click);
void game_render(const game_ctx_t *ctx);
void game_handle_key(game_ctx_t *ctx, uint8_t sc);
void game_notify_rtc(game_ctx_t *ctx);
