#include <lcom/lcf.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include "video.h"
#include "kbc.h"
#include "mouse.h"
#include "rtc.h"
#include "game.h"

int main(int argc, char *argv[]) {
    lcf_set_language("EN-US");
    /* Do NOT enable trace_calls or log_output in a game — they write to disk
       on every syscall at 60 Hz and cause severe blocking / input freeze. */
    if (lcf_start(argc, argv)) return 1;
    lcf_cleanup();
    return 0;
}

int (proj_main_loop)(int argc, char *argv[]) {
    (void)argc; (void)argv;

    if (vg_set_mode(GAME_VBE_MODE) != 0) { printf("vg_set_mode failed\n"); return 1; }
    if (vg_init_double_buffer() != 0) { printf("vg_init_double_buffer failed\n"); vg_exit(); return 1; }

    uint8_t timer_bit;
    if (timer_subscribe_int(&timer_bit) != 0) {
        vg_free_buffers(); vg_exit(); return 1;
    }
    timer_set_frequency(0, TIMER_FREQ_HZ);

    uint8_t kbc_bit;
    if (kbc_subscribe_int(&kbc_bit) != 0) {
        timer_unsubscribe_int(); vg_free_buffers(); vg_exit(); return 1;
    }

    uint8_t mouse_bit;
    if (mouse_subscribe_int(&mouse_bit) != 0) {
        kbc_unsubscribe_int(); timer_unsubscribe_int(); vg_free_buffers(); vg_exit(); return 1;
    }
    mouse_write_cmd(MOUSE_ENABLE_DATA);

    uint8_t rtc_bit;
    if (rtc_subscribe_int(&rtc_bit) != 0) {
        mouse_unsubscribe_int(); kbc_unsubscribe_int();
        timer_unsubscribe_int(); vg_free_buffers(); vg_exit(); return 1;
    }

    game_ctx_t ctx;
    game_init(&ctx);

    bool    running     = true;
    int     ipc_stat;
    message msg;
    mouse_packet_t mpkt;
    int16_t frame_dx    = 0, frame_dy = 0;
    bool    frame_click = false, lb_prev = false, two_byte = false;

    /* Render initial frame so screen isn't black while waiting for first timer tick */
    game_render(&ctx);

    while (running) {
        if (driver_receive(ANY, &msg, &ipc_stat) != 0) continue;
        if (!is_ipc_notify(ipc_stat)) continue;

        if (_ENDPOINT_P(msg.m_source) == HARDWARE) {
            uint32_t notif = (uint32_t)msg.m_notify.interrupts;

            if (notif & BIT(timer_bit)) {
                timer_int_handler();
                if (!game_update(&ctx, frame_dx, frame_dy, frame_click)) running = false;
                game_render(&ctx);
                frame_dx = 0; frame_dy = 0; frame_click = false;
            }

            if (notif & BIT(kbc_bit)) {
                (kbc_ih)();
                if (!kbc_get_ih_error()) {
                    uint8_t sc = kbc_get_scancode_byte();
                    if (sc == TWO_BYTE_PREFIX) {
                        two_byte = true;
                    } else {
                        /* Pass every non-prefix byte (including 2nd byte of
                           two-byte sequences like arrow keys 0xE0 0x48/0x50) */
                        game_handle_key(&ctx, sc);
                        two_byte = false;
                    }
                    if (sc == ESC_BREAKCODE) running = false;
                }
            }

            if (notif & BIT(mouse_bit)) {
                (mouse_ih)();
                uint8_t raw = mouse_get_last_byte();
                if (mouse_process_byte(raw, &mpkt)) {
                    if (!mpkt.overflow_x) frame_dx = (int16_t)(frame_dx + mpkt.delta_x / 2);
                    if (!mpkt.overflow_y) frame_dy = (int16_t)(frame_dy + mpkt.delta_y / 2);
                    if (mpkt.lb && !lb_prev) frame_click = true;
                    lb_prev = mpkt.lb;
                }
            }

            if (notif & BIT(rtc_bit)) {
                rtc_ih_handler();
                game_notify_rtc(&ctx);
            }
        }
    }

    mouse_write_cmd(MOUSE_DISABLE_DATA);
    rtc_unsubscribe_int();
    mouse_unsubscribe_int();
    kbc_unsubscribe_int();
    timer_unsubscribe_int();
    vg_free_buffers();
    vg_exit();
    return 0;
}
