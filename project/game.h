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
#define FADE_FRAMES       (TIMER_FREQ_HZ / 2)

#define SPAWN_INTERVAL_EASY   120u
#define SPAWN_INTERVAL_MEDIUM  75u
#define SPAWN_INTERVAL_HARD    45u

#define BASE_SCORE_HIT   100u
#define CURSOR_RADIUS     10

#define MATCH_COLOR_COUNT  4
#define MATCH_CHANGE_EVERY 3
#define MATCH_COL_0  0xFF4444u
#define MATCH_COL_1  0x00CCFFu
#define MATCH_COL_2  0x00FF88u
#define MATCH_COL_3  0xFFD700u

static inline uint32_t match_color_for(uint8_t idx) {
    static const uint32_t tbl[MATCH_COLOR_COUNT] = {
        MATCH_COL_0, MATCH_COL_1, MATCH_COL_2, MATCH_COL_3
    };
    return tbl[idx % MATCH_COLOR_COUNT];
}

typedef enum { GS_MENU = 0, GS_DIFF_SELECT, GS_PLAYING, GS_PAUSED, GS_GAME_OVER, GS_QUIT } game_state_t;
typedef enum { DIFF_EASY = 0, DIFF_MEDIUM = 1, DIFF_HARD = 2 } difficulty_t;
typedef enum { MODE_NORMAL = 0, MODE_MOVING = 1, MODE_MATCHING = 2 } game_mode_t;
#define DIFF_COUNT       3
#define GAME_MODE_COUNT  3

typedef struct {
    bool     active;
    uint16_t x, y;
    uint16_t size;
    uint32_t lifetime;
    uint32_t max_life;
    uint32_t fade;
    int8_t   vx;
    uint8_t  color_idx;
} target_t;

typedef struct {
    game_state_t state;
    game_mode_t  mode;
    difficulty_t difficulty;
    int16_t  cursor_x, cursor_y;
    uint32_t score, hits, misses, streak, frame;
    uint32_t time_left, spawn_timer, spawn_interval;
    target_t targets[MAX_TARGETS];
    int      menu_sel;
    int      diff_sel;
    uint8_t  rtc_h, rtc_m, rtc_s;
    uint32_t rng;
    uint32_t high_score[GAME_MODE_COUNT][DIFF_COUNT];
    bool     new_high_score;
    int      pause_sel;
    uint8_t  match_color_idx;
    uint32_t match_hits;
} game_ctx_t;

void game_init(game_ctx_t *ctx);
bool game_update(game_ctx_t *ctx, int16_t dx, int16_t dy, bool click);
void game_render(const game_ctx_t *ctx);
void game_handle_key(game_ctx_t *ctx, uint8_t sc);
void game_notify_rtc(game_ctx_t *ctx);
