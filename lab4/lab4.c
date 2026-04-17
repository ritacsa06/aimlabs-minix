// IMPORTANT: you must include the following line in all your C files
#include <lcom/lcf.h>

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

// Any header files included below this line should have been created by you

// Include protocol definitions and modules
#include "mouse.h"
#include "kbc.h"
#include "timer.h"

// External variables from mouse.c
extern uint8_t mouse_byte;

int main(int argc, char *argv[]) {
  // sets the language of LCF messages (can be either EN-US or PT-PT)
  lcf_set_language("EN-US");

  // enables to log function invocations that are being "wrapped" by LCF
  // [comment this out if you don't want/need/ it]
  lcf_trace_calls("/home/lcom/labs/lab4/trace.txt");

  // enables to save the output of printf function calls on a file
  // [comment this out if you don't want/need it]
  lcf_log_output("/home/lcom/labs/lab4/output.txt");

  // handles control over to LCF
  // [LCF handles command line arguments and invokes the right function]
  if (lcf_start(argc, argv))
    return 1;

  // LCF clean up tasks
  // [must be the last statement before return]
  lcf_cleanup();

  return 0;
}


int (mouse_test_packet)(uint32_t cnt) {
    uint8_t bit_no;
    int ipc_status;
    message msg;
    uint8_t packet[3];
    int byte_count = 0;

    // Subscribe to mouse interrupts
    if (mouse_subscribe_int(&bit_no) != 0) {
        printf("%s: Failed to subscribe to mouse interrupts\n", __func__);
        return 1;
    }

    // Enable mouse data reporting (command 0xF4)
    if (mouse_write_cmd(0xF4) != 0) {
        printf("%s: Failed to enable mouse data reporting\n", __func__);
        mouse_unsubscribe_int();
        return 1;
    }

    // Read cnt packets (each packet is 3 bytes)
    uint32_t packets_read = 0;
    while (packets_read < cnt) {
        // Wait for interrupt message
        if (driver_receive(ANY, &msg, &ipc_status) != 0) {
            printf("%s: driver_receive error\n", __func__);
            break;
        }

        if (is_ipc_notify(ipc_status)) {
            if (_ENDPOINT_P(msg.m_source) == HARDWARE) {
                if (msg.m_notify.interrupts & (1 << bit_no)) {
                    // Mouse data received
                    packet[byte_count] = mouse_byte;
                    byte_count++;

                    if (byte_count == 3) {
                        // Complete packet received
                        printf("Packet %u: 0x%02X 0x%02X 0x%02X\n", packets_read + 1,
                               packet[0], packet[1], packet[2]);
                        packets_read++;
                        byte_count = 0;
                    }
                }
            }
        }
    }

    // Disable mouse data reporting (command 0xF5)
    mouse_write_cmd(0xF5);

    // Unsubscribe from mouse interrupts
    if (mouse_unsubscribe_int() != 0) {
        printf("%s: Failed to unsubscribe from mouse interrupts\n", __func__);
        return 1;
    }

    return 0;
}

int (mouse_test_async)(uint8_t idle_time) {
    uint8_t mouse_bit_no, timer_bit_no;
    int ipc_status;
    message msg;
    uint8_t packet[3];
    int byte_count = 0;
    uint32_t idle_counter = 0;
    uint32_t idle_limit = idle_time;  // in seconds

    extern uint32_t timer_counter;

    // Subscribe to mouse and timer interrupts
    if (mouse_subscribe_int(&mouse_bit_no) != 0) {
        printf("%s: Failed to subscribe to mouse interrupts\n", __func__);
        return 1;
    }

    if (timer_subscribe_int(&timer_bit_no) != 0) {
        printf("%s: Failed to subscribe to timer interrupts\n", __func__);
        mouse_unsubscribe_int();
        return 1;
    }

    // Set timer frequency to 1 Hz for second-accurate timing
    if (timer_set_frequency(0, 60) != 0) {
        printf("%s: Failed to set timer frequency\n", __func__);
        mouse_unsubscribe_int();
        timer_unsubscribe_int();
        return 1;
    }

    // Enable mouse data reporting (command 0xF4)
    if (mouse_write_cmd(0xF4) != 0) {
        printf("%s: Failed to enable mouse data reporting\n", __func__);
        mouse_unsubscribe_int();
        timer_unsubscribe_int();
        return 1;
    }

    // Wait for idle_time seconds without mouse activity
    uint32_t last_timer_counter = timer_counter;
    bool timeout = false;

    while (!timeout) {
        // Wait for interrupt message
        if (driver_receive(ANY, &msg, &ipc_status) != 0) {
            printf("%s: driver_receive error\n", __func__);
            break;
        }

        if (is_ipc_notify(ipc_status)) {
            if (_ENDPOINT_P(msg.m_source) == HARDWARE) {
                // Check for mouse interrupt
                if (msg.m_notify.interrupts & (1 << mouse_bit_no)) {
                    packet[byte_count] = mouse_byte;
                    byte_count++;

                    if (byte_count == 3) {
                        // Complete packet received
                        printf("Packet: 0x%02X 0x%02X 0x%02X\n",
                               packet[0], packet[1], packet[2]);
                        byte_count = 0;
                        idle_counter = 0;  // Reset idle counter on mouse activity
                        last_timer_counter = timer_counter;
                    }
                }

                // Check for timer interrupt
                if (msg.m_notify.interrupts & (1 << timer_bit_no)) {
                    // Count elapsed time (approximately 1 second per TIMER_FREQ ticks)
                    uint32_t elapsed = timer_counter - last_timer_counter;
                    if (elapsed >= 60) {  // Approximately 1 second
                        idle_counter++;
                        last_timer_counter = timer_counter;

                        if (idle_counter >= idle_limit) {
                            printf("Idle timeout reached (%u seconds)\n", idle_time);
                            timeout = true;
                        }
                    }
                }
            }
        }
    }

    // Disable mouse data reporting (command 0xF5)
    mouse_write_cmd(0xF5);

    // Unsubscribe from interrupts
    if (mouse_unsubscribe_int() != 0) {
        printf("%s: Failed to unsubscribe from mouse interrupts\n", __func__);
        return 1;
    }

    if (timer_unsubscribe_int() != 0) {
        printf("%s: Failed to unsubscribe from timer interrupts\n", __func__);
        return 1;
    }

    return 0;
}
