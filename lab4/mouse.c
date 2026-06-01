#include <lcom/lcf.h>
#include <stdint.h>
#include "mouse.h"


int mouse_hook_id = MOUSE_IRQ; 
uint8_t mouse_byte;           


int (mouse_subscribe_int)(uint8_t *bit_no) {
    if (bit_no == NULL) return 1;
    
    if (sys_irqsetpolicy(MOUSE_IRQ, IRQ_REENABLE | IRQ_EXCLUSIVE, &mouse_hook_id) != 0)
        return 1;
    *bit_no = (uint8_t)mouse_hook_id; /* capture AFTER syscall */
    return 0;
}

int (mouse_unsubscribe_int)() {
    if (sys_irqrmpolicy(&mouse_hook_id) != 0) {
        return 1;
    }
    return 0;
}

void (mouse_ih)() {
    uint8_t status;

    
    if (util_sys_inb(KBC_STATUS_REG, &status) != 0) return;

    if ((status & BIT(0)) && (status & BIT(5))) {
        
        if ((status & (BIT(7) | BIT(6))) == 0) { 
            
            util_sys_inb(KBC_OUT_BUF, &mouse_byte);
        }
    }
}

int (mouse_write_cmd)(uint8_t cmd) {
    uint8_t status, ack_byte;
    int retries = 5; 

    while (retries > 0) {
        
        bool can_write = false;
        for (int i = 0; i < 5; i++) {
            if (util_sys_inb(KBC_STATUS_REG, &status) == 0 && (status & BIT(1)) == 0) { 
                sys_outb(KBC_CMD_REG, KBC_WRITE_TO_MOUSE); 
                can_write = true;
                break;
            }
            tickdelay(micros_to_ticks(20000));
        }
        if (!can_write) return 1;

        can_write = false;
        for (int i = 0; i < 5; i++) {
            if (util_sys_inb(KBC_STATUS_REG, &status) == 0 && (status & BIT(1)) == 0) {
                sys_outb(KBC_IN_BUF, cmd); 
                can_write = true;
                break;
            }
            tickdelay(micros_to_ticks(20000));
        }
        if (!can_write) return 1;

        bool can_read = false;
        for (int i = 0; i < 5; i++) {
            if (util_sys_inb(KBC_STATUS_REG, &status) == 0 && (status & BIT(0)) != 0) { 
                util_sys_inb(KBC_OUT_BUF, &ack_byte); 
                can_read = true;
                break;
            }
            tickdelay(micros_to_ticks(20000));
        }
        if (!can_read) return 1;

        if (ack_byte == MOUSE_ACK) {         
            return 0; 
        } 
        else if (ack_byte == MOUSE_NACK) {  
            retries--;
        } 
        else if (ack_byte == MOUSE_ERR) {     
            return 1;
        }
    }
    
    return 1; 
}

/* ---- Packet parsing ---- */

static uint8_t pkt_buf[3];
static int     pkt_idx = 0;

uint8_t (mouse_get_last_byte)(void) {
    return mouse_byte;
}

bool (mouse_process_byte)(uint8_t byte, mouse_packet_t *pkt) {
    /* First byte must have bit 3 set */
    if (pkt_idx == 0 && !(byte & BIT(3))) return false;

    pkt_buf[pkt_idx++] = byte;
    if (pkt_idx < 3) return false;

    pkt_idx = 0;
    if (!pkt) return true;

    pkt->lb         = (pkt_buf[0] & BIT(0)) != 0;
    pkt->rb         = (pkt_buf[0] & BIT(1)) != 0;
    pkt->mb         = (pkt_buf[0] & BIT(2)) != 0;
    pkt->overflow_x = (pkt_buf[0] & BIT(6)) != 0;
    pkt->overflow_y = (pkt_buf[0] & BIT(7)) != 0;

    pkt->delta_x = (int16_t)pkt_buf[1];
    if (pkt_buf[0] & BIT(4)) pkt->delta_x |= (int16_t)0xFF00;

    pkt->delta_y = (int16_t)pkt_buf[2];
    if (pkt_buf[0] & BIT(5)) pkt->delta_y |= (int16_t)0xFF00;

    return true;
}
