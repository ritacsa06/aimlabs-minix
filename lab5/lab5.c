// IMPORTANT: you must include the following line in all your C files
#include <lcom/lcf.h>

#include <lcom/lab5.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "video.h"
#include "kbc.h"

int main(int argc, char *argv[]) {

    lcf_set_language("EN-US");

    
    lcf_trace_calls("/home/lcom/labs/lab5/trace.txt");

    
    lcf_log_output("/home/lcom/labs/lab5/output.txt");

   
    if (lcf_start(argc, argv))
        return 1;


    lcf_cleanup();

    return 0;
}

int (video_test_init)(uint16_t mode, uint8_t delay) {

    if (vg_set_mode(mode) != 0) {
        printf("video_test_init: vg_set_mode(0x%03X) failed\n", mode);
        return 1;
    }

    tickdelay(micros_to_ticks(delay * 1000000UL));

    if (vg_exit() != 0) {
        printf("video_test_init: vg_exit() failed\n");
        return 1;
    }

    return 0;
}

int (video_test_rectangle)(uint16_t mode, uint16_t x, uint16_t y,
                           uint16_t width, uint16_t height, uint32_t color) {
    uint8_t kbc_bit_no;
    uint32_t irq_set_kbc;
    int ipc_status;
    message msg;


    if (vg_set_mode(mode) != 0) {
        printf("video_test_rectangle: vg_set_mode(0x%03X) failed\n", mode);
        return 1;
    }

    if (vg_draw_rectangle(x, y, width, height, color) != 0) {
        printf("video_test_rectangle: vg_draw_rectangle() failed\n");
        vg_exit();
        return 1;
    }

    if (kbc_subscribe_int(&kbc_bit_no) != 0) {
        printf("video_test_rectangle: kbc_subscribe_int() failed\n");
        vg_exit();
        return 1;
    }
    irq_set_kbc = BIT(kbc_bit_no);

    int done = 0;
    while (!done) {
        if (driver_receive(ANY, &msg, &ipc_status) != 0)
            continue;

        if (is_ipc_notify(ipc_status)) {
            switch (_ENDPOINT_P(msg.m_source)) {
                case HARDWARE:
                    if (msg.m_notify.interrupts & irq_set_kbc) {
                        kbc_ih();

                        if (kbc_get_ih_error())
                            break;

                        
                        if (kbc_get_scancode_byte() == ESC_BREAKCODE)
                            done = 1;
                    }
                    break;
                default:
                    break;
            }
        }
    }

    if (kbc_unsubscribe_int() != 0)
        return 1;

    if (vg_exit() != 0) {
        printf("video_test_rectangle: vg_exit() failed\n");
        return 1;
    }

    return 0;
}

int (video_test_xpm)(xpm_map_t xpm, uint16_t x, uint16_t y) {
    uint8_t kbc_bit_no;
    uint32_t irq_set_kbc;
    int ipc_status;
    message msg;

    if (vg_set_mode(VBE_MODE_0x105) != 0) {
        printf("video_test_xpm: vg_set_mode(0x105) failed\n");
        return 1;
    }

    xpm_image_t img;
    uint8_t *pixmap = xpm_load(xpm, XPM_INDEXED, &img);
    if (pixmap == NULL) {
        printf("video_test_xpm: xpm_load() failed\n");
        vg_exit();
        return 1;
    }

    if (vg_draw_pixmap(pixmap, img, x, y) != 0) {
        printf("video_test_xpm: vg_draw_pixmap() failed\n");
        vg_exit();
        return 1;
    }

    if (kbc_subscribe_int(&kbc_bit_no) != 0) {
        printf("video_test_xpm: kbc_subscribe_int() failed\n");
        vg_exit();
        return 1;
    }
    irq_set_kbc = BIT(kbc_bit_no);

    int done = 0;
    while (!done) {
        if (driver_receive(ANY, &msg, &ipc_status) != 0)
            continue;

        if (is_ipc_notify(ipc_status)) {
            switch (_ENDPOINT_P(msg.m_source)) {
                case HARDWARE:
                    if (msg.m_notify.interrupts & irq_set_kbc) {
                        kbc_ih();

                        if (kbc_get_ih_error())
                            break;

                        if (kbc_get_scancode_byte() == ESC_BREAKCODE)
                            done = 1;
                    }
                    break;
                default:
                    break;
            }
        }
    }

    if (kbc_unsubscribe_int() != 0)
        return 1;

    if (vg_exit() != 0) {
        printf("video_test_xpm: vg_exit() failed\n");
        return 1;
    }

    return 0;
}
