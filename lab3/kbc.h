#ifndef _KBC_H_
#define _KBC_H_

#include <lcom/lcf.h>
#include <stdint.h>
#include <stdbool.h>

#define KBC_IRQ          1
#define KBC_OUT_BUF      0x60
#define KBC_IN_BUF       0x60
#define KBC_STATUS_REG   0x64
#define KBC_CMD_REG      0x64
#define KBC_OBF          BIT(0)   /* Output Buffer Full */
#define KBC_IBF          BIT(1)   /* Input Buffer Full  */
#define KBC_AUX_DATA     BIT(5)   /* AUX (mouse) data   */
#define KBC_TIMEOUT_ERR  BIT(6)
#define KBC_PARITY_ERR   BIT(7)
#define KBC_READ_CMD     0x20
#define KBC_WRITE_CMD    0x60
#define KBC_INT_KBD      BIT(0)
#define ESC_BREAKCODE    0x81
#define TWO_BYTE_PREFIX  0xE0
#define DELAY_US         20000
#define MAX_RETRIES      10

int     kbc_subscribe_int(uint8_t *bit_no);
int     kbc_unsubscribe_int(void);
void    (kbc_ih)(void);
uint8_t kbc_get_scancode_byte(void);
bool    kbc_get_ih_error(void);
int     kbc_read_cmd_byte(uint8_t *cmd_byte);
int     kbc_write_cmd_byte(uint8_t cmd_byte);
int     kbc_enable_int(void);

#endif 

