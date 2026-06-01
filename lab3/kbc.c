#include <lcom/lcf.h>
#include "kbc.h"

static int     hook_id       = KBC_IRQ;
static uint8_t scancode_byte = 0;
static bool    ih_error      = false;

uint8_t kbc_get_scancode_byte(void) { return scancode_byte; }
bool    kbc_get_ih_error(void)      { return ih_error; }

int kbc_subscribe_int(uint8_t *bit_no) {
    if (!bit_no) return 1;
    if (sys_irqsetpolicy(KBC_IRQ, IRQ_REENABLE | IRQ_EXCLUSIVE, &hook_id) != OK)
        return 1;
    *bit_no = (uint8_t)hook_id; /* capture AFTER syscall */
    return 0;
}

int kbc_unsubscribe_int(void) {
    return sys_irqrmpolicy(&hook_id);
}

void (kbc_ih)(void) {
    uint8_t stat = 0;
    ih_error = false;

    /* Read status register safely */
    if (util_sys_inb(KBC_STATUS_REG, &stat) != 0) {
        ih_error = true;
        return;
    }

    if (!(stat & KBC_OBF)) {
        /* Output buffer empty — spurious interrupt.
           Do NOT return without reading: just mark error so caller skips. */
        ih_error = true;
        return;
    }

    /* Always drain the output buffer to de-assert the IRQ line */
    if (util_sys_inb(KBC_OUT_BUF, &scancode_byte) != 0) {
        ih_error = true;
        return;
    }

    /* If this is AUX (mouse) data it arrived on IRQ 1 by mistake — ignore */
    if (stat & KBC_AUX_DATA) {
        ih_error = true;
        return;
    }

    if (stat & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)) {
        ih_error = true;
        return;
    }
}

/* ---- Internal helpers ---- */

static int kbc_wait_ibf_clear(void) {
    uint8_t stat;
    for (int i = 0; i < MAX_RETRIES; i++) {
        if (util_sys_inb(KBC_STATUS_REG, &stat) != 0) return 1;
        if (!(stat & KBC_IBF)) return 0;
        tickdelay(micros_to_ticks(DELAY_US));
    }
    return 1;
}

static int kbc_issue_command(uint8_t cmd) {
    if (kbc_wait_ibf_clear() != 0) return 1;
    return sys_outb(KBC_CMD_REG, cmd);
}

static int kbc_read_response(uint8_t *data) {
    uint8_t stat;
    for (int i = 0; i < MAX_RETRIES; i++) {
        if (util_sys_inb(KBC_STATUS_REG, &stat) != 0) return 1;
        if (stat & KBC_OBF) {
            if (util_sys_inb(KBC_OUT_BUF, data) != 0) return 1;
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
