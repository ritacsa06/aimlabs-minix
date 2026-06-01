#include <lcom/lcf.h>
#include "kbc.h"

static int     hook_id       = 2;
static uint8_t scancode_byte = 0;
static bool    ih_error      = false;

uint8_t kbc_get_scancode_byte(void) { return scancode_byte; }
bool    kbc_get_ih_error(void)      { return ih_error; }

int kbc_subscribe_int(uint8_t *bit_no) {
    if (!bit_no) return 1;
    *bit_no = (uint8_t)hook_id;
    return sys_irqsetpolicy(KBC_IRQ, IRQ_REENABLE | IRQ_EXCLUSIVE, &hook_id) != OK;
}

int kbc_unsubscribe_int(void) {
    return sys_irqrmpolicy(&hook_id);
}

void (kbc_ih)(void) {

    uint32_t tmp = 0;
    ih_error = false;
    if (sys_inb(KBC_STATUS_REG, &tmp) != OK) { ih_error = true; return; }
    uint8_t stat = (uint8_t)(tmp & 0xFF);

    if (!(stat & KBC_OBF)) { ih_error = true; return; }

    tmp = 0;
    if (sys_inb(KBC_OUT_BUF, &tmp) != OK) { ih_error = true; return; }
    scancode_byte = (uint8_t)(tmp & 0xFF);

    if (stat & KBC_AUX_DATA) { ih_error = true; return; }

    if (stat & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)) { ih_error = true; return; }
}

static int kbc_wait_ibf_clear(void) {
    for (int i = 0; i < MAX_RETRIES; i++) {
        uint32_t tmp = 0;
        if (sys_inb(KBC_STATUS_REG, &tmp) != OK) return 1;
        if (!((uint8_t)(tmp & 0xFF) & KBC_IBF)) return 0;
        tickdelay(micros_to_ticks(DELAY_US));
    }
    return 1;
}

static int kbc_issue_command(uint8_t cmd) {
    if (kbc_wait_ibf_clear() != 0) return 1;
    return sys_outb(KBC_CMD_REG, cmd);
}

static int kbc_read_response(uint8_t *data) {
    for (int i = 0; i < MAX_RETRIES; i++) {
        uint32_t tmp = 0;
        if (sys_inb(KBC_STATUS_REG, &tmp) != OK) return 1;
        uint8_t stat = (uint8_t)(tmp & 0xFF);
        if (stat & KBC_OBF) {
            tmp = 0;
            if (sys_inb(KBC_OUT_BUF, &tmp) != OK) return 1;
            *data = (uint8_t)(tmp & 0xFF);
            if (stat & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)) return 1;
            return 0;
        }
        tickdelay(micros_to_ticks(DELAY_US));
    }
    return 1;
}

int kbc_read_cmd_byte(uint8_t *cmd_byte) {
    if (!cmd_byte) return 1;
    if (kbc_issue_command(KBC_READ_CMD) != 0) return 1;
    return kbc_read_response(cmd_byte);
}

int kbc_write_cmd_byte(uint8_t cmd_byte) {
    if (kbc_issue_command(KBC_WRITE_CMD) != 0) return 1;
    if (kbc_wait_ibf_clear() != 0) return 1;
    return sys_outb(KBC_IN_BUF, cmd_byte);
}

int kbc_enable_int(void) {
    uint8_t cmd;
    if (kbc_read_cmd_byte(&cmd) != 0) return 1;
    cmd |= KBC_INT_KBD;
    return kbc_write_cmd_byte(cmd);
}
