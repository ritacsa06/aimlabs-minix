#ifndef _LCOM_MOUSE_H_
#define _LCOM_MOUSE_H_

#include <lcom/lcf.h>
#include <stdint.h>


#define MOUSE_IRQ           12    

// Portas de I/O do i8042
#define KBC_CMD_REG         0x64  
#define KBC_STATUS_REG      0x64  
#define KBC_OUT_BUF         0x60  
#define KBC_IN_BUF          0x60  


#define KBC_WRITE_TO_MOUSE  0xD4  


#define MOUSE_ENABLE_DATA   0xF4  
#define MOUSE_DISABLE_DATA  0xF5  


#define MOUSE_ACK           0xFA  
#define MOUSE_NACK          0xFE 
#define MOUSE_ERR           0xFC 

int (mouse_subscribe_int)(uint8_t *bit_no);


int (mouse_unsubscribe_int)();


void (mouse_ih)();


int (mouse_write_cmd)(uint8_t cmd);

#endif 
