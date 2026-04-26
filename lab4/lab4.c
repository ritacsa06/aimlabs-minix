// IMPORTANT: you must include the following line in all your C files
#include <lcom/lcf.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "mouse.h"

extern int (timer_subscribe_int)(uint8_t *bit_no);
extern int (timer_unsubscribe_int)();
extern void (timer_int_handler)();

extern uint8_t mouse_byte;
extern uint32_t timer_counter;
int proj_main_loop(int argc, char *argv[]) {
    
    // TESTE 1: Testa 10 pacotes de movimentos do rato
    //return mouse_test_packet(10);

    // TESTE 2: Testa a inatividade de 5 segundos
     return mouse_test_async(5);

    // =================================================================
}

int main(int argc, char *argv[]) {
  
  lcf_set_language("EN-US");


  lcf_trace_calls("/home/lcom/labs/lab4/trace.txt");

  
  lcf_log_output("/home/lcom/labs/lab4/output.txt");

  
  if (lcf_start(argc, argv))
    return 1;

  
  lcf_cleanup();

  return 0;
}


void parse_mouse_packet(struct packet *pp, uint8_t bytes[3]) {
    
    pp->bytes[0] = bytes[0];
    pp->bytes[1] = bytes[1];
    pp->bytes[2] = bytes[2];

    
    pp->lb = bytes[0] & BIT(0);
    pp->rb = bytes[0] & BIT(1);
    pp->mb = bytes[0] & BIT(2);

    
    pp->x_ov = bytes[0] & BIT(6);
    pp->y_ov = bytes[0] & BIT(7);

    
    if (bytes[0] & BIT(4)) {
        pp->delta_x = bytes[1] | 0xFF00; 
    } else {
        pp->delta_x = bytes[1];          
    }

    
    if (bytes[0] & BIT(5)) {
        pp->delta_y = bytes[2] | 0xFF00; 
    } else {
        pp->delta_y = bytes[2];          
    }
}


int (mouse_test_packet)(uint32_t cnt) {
    uint8_t bit_no;
    uint32_t irq_set_mouse;
    int ipc_status;
    message msg;

    uint8_t packet_bytes[3];
    int byte_index = 0;
    struct packet pp;

    
    if (mouse_write_cmd(0xF4) != 0) return 1;
    if (mouse_subscribe_int(&bit_no) != 0) return 1;
    irq_set_mouse = BIT(bit_no);

   
    while (cnt > 0) {
        if (driver_receive(ANY, &msg, &ipc_status) != 0) continue;

        if (is_ipc_notify(ipc_status)) {
            switch (_ENDPOINT_P(msg.m_source)) {
                case HARDWARE:
                    if (msg.m_notify.interrupts & irq_set_mouse) {
                        mouse_ih(); 

                        
                        if (byte_index == 0 && !(mouse_byte & BIT(3))) {
                            continue; 
                        }

                        packet_bytes[byte_index++] = mouse_byte;

                        
                        if (byte_index == 3) {
                            parse_mouse_packet(&pp, packet_bytes);
                            mouse_print_packet(&pp);
                            
                            byte_index = 0; 
                            cnt--;          
                        }
                    }
                    break;
                default: break;
            }
        }
    }

   
    if (mouse_unsubscribe_int() != 0) return 1;
    if (mouse_write_cmd(0xF5) != 0) return 1; 

    return 0;
}


int (mouse_test_async)(uint8_t idle_time) {
    uint8_t mouse_bit_no, timer_bit_no;
    uint32_t irq_set_mouse, irq_set_timer;
    int ipc_status;
    message msg;

    uint8_t packet_bytes[3];
    int byte_index = 0;
    struct packet pp;
    uint32_t freq = sys_hz(); 

  
    if (mouse_write_cmd(0xF4) != 0) return 1;
    if (mouse_subscribe_int(&mouse_bit_no) != 0) return 1;
    if (timer_subscribe_int(&timer_bit_no) != 0) return 1;

    irq_set_mouse = BIT(mouse_bit_no);
    irq_set_timer = BIT(timer_bit_no);

    timer_counter = 0;

    
    while (timer_counter < idle_time * freq) {
        if (driver_receive(ANY, &msg, &ipc_status) != 0) continue;

        if (is_ipc_notify(ipc_status)) {
            switch (_ENDPOINT_P(msg.m_source)) {
                case HARDWARE:
                    
                    if (msg.m_notify.interrupts & irq_set_timer) {
                        timer_int_handler();
                    }

                    
                    if (msg.m_notify.interrupts & irq_set_mouse) {
                        mouse_ih();

                        if (byte_index == 0 && !(mouse_byte & BIT(3))) continue;

                        packet_bytes[byte_index++] = mouse_byte;

                        if (byte_index == 3) {
                            parse_mouse_packet(&pp, packet_bytes);
                            mouse_print_packet(&pp);
                            
                            byte_index = 0;
                            timer_counter = 0; 
                        }
                    }
                    break;
                default: break;
            }
        }
    }

    
    if (timer_unsubscribe_int() != 0) return 1;
    if (mouse_unsubscribe_int() != 0) return 1;
    if (mouse_write_cmd(0xF5) != 0) return 1;

    return 0;
}
