#include <lcom/lcf.h>
#include "kbc.h"

static int hook_id = 13; /* must differ from timer(1), mouse(12), rtc(8) */
static uint8_t scancode_byte;
static bool ih_error = false;

uint8_t kbc_get_scancode_byte(void) {
  return scancode_byte;
}

bool kbc_get_ih_error(void) {
  return ih_error;
}

int kbc_subscribe_int(uint8_t *bit_no) {
  if (bit_no == NULL)
    return 1;

  if (sys_irqsetpolicy(KBC_IRQ, IRQ_REENABLE | IRQ_EXCLUSIVE, &hook_id) != OK)
    return 1;
  *bit_no = (uint8_t)hook_id; /* capture AFTER syscall - kernel may modify hook_id */
  return 0;
}

int kbc_unsubscribe_int(void) {
  return sys_irqrmpolicy(&hook_id);
}

void (kbc_ih)(void) {
  uint8_t stat;

  if (sys_inb(KBC_STATUS_REG, (uint32_t *) &stat) != OK) {
    ih_error = true;
    return;
  }

  if (!(stat & KBC_OBF)) {
    ih_error = true;
    return;
  }

 
  if (sys_inb(KBC_OUT_BUF, (uint32_t *) &scancode_byte) != OK) {
    ih_error = true;
    return;
  }

  if (stat & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR)) {
    ih_error = true;
    return;
  }

  ih_error = false;
}
static int kbc_issue_command(uint8_t cmd) {
  uint8_t stat;

  for (int i = 0; i < MAX_RETRIES; i++) {
    if (sys_inb(KBC_STATUS_REG, (uint32_t *) &stat) != OK)
      return 1;

    if (!(stat & KBC_IBF))
      return sys_outb(KBC_CMD_REG, cmd);

    tickdelay(micros_to_ticks(DELAY_US));
  }

  return 1;
}

static int kbc_read_response(uint8_t *data) {
  uint8_t stat;

  for (int i = 0; i < MAX_RETRIES; i++) {
    if (sys_inb(KBC_STATUS_REG, (uint32_t *) &stat) != OK)
      return 1;

    if (stat & KBC_OBF) {
      if (sys_inb(KBC_OUT_BUF, (uint32_t *) data) != OK)
        return 1;

      if (stat & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR))
        return 1;

      return 0;
    }

    tickdelay(micros_to_ticks(DELAY_US));
  }

  return 1;
}

int kbc_read_cmd_byte(uint8_t *cmd_byte) {
  if (cmd_byte == NULL)
    return 1;

  if (kbc_issue_command(KBC_READ_CMD) != 0)
    return 1;

  return kbc_read_response(cmd_byte);
}

int kbc_write_cmd_byte(uint8_t cmd_byte) {
  uint8_t stat;

  if (kbc_issue_command(KBC_WRITE_CMD) != 0)
    return 1;

  for (int i = 0; i < MAX_RETRIES; i++) {
    if (sys_inb(KBC_STATUS_REG, (uint32_t *) &stat) != OK)
      return 1;

    if (!(stat & KBC_IBF))
      return sys_outb(KBC_IN_BUF, cmd_byte);

    tickdelay(micros_to_ticks(DELAY_US));
  }

  return 1;
}

int kbc_enable_int(void) {
  uint8_t cmd_byte;

  if (kbc_read_cmd_byte(&cmd_byte) != 0)
    return 1;

  cmd_byte |= KBC_INT_KBD;

  return kbc_write_cmd_byte(cmd_byte);
}

