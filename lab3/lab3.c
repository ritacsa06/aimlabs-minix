#include <lcom/lcf.h>

#include <lcom/lab3.h>

#include <stdbool.h>
#include <stdint.h>

int main(int argc, char *argv[]) {
  // sets the language of LCF messages (can be either EN-US or PT-PT)
  lcf_set_language("EN-US");

  // enables to log function invocations that are being "wrapped" by LCF
  // [comment this out if you don't want/need it]
  lcf_trace_calls("/home/lcom/labs/lab3/trace.txt");

  // enables to save the output of printf function calls on a file
  // [comment this out if you don't want/need it]
  lcf_log_output("/home/lcom/labs/lab3/output.txt");

  // handles control over to LCF
  // [LCF handles command line arguments and invokes the right function]
  if (lcf_start(argc, argv))
    return 1;

  // LCF clean up tasks
  // [must be the last statement before return]
  lcf_cleanup();

  return 0;
}

int(kbd_test_scan)() {
  uint8_t irq_set;
 
  if (kbc_subscribe_int(&irq_set) != 0)
    return 1;
 
  uint8_t bytes[2];
  uint8_t size = 0;
  bool done = false;
 
  int ipc_status;
  message msg;
  int r;
 
  while (!done) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) {
      printf("driver_receive failed: %d\n", r);
      continue;
    }
 
    if (is_ipc_notify(ipc_status)) {
      switch (_ENDPOINT_P(msg.m_source)) {
        case HARDWARE:
          if (msg.m_notify.interrupts & irq_set) {
            kbc_ih();
 
            if (kbc_get_ih_error())
              break;
 
            uint8_t byte = kbc_get_scancode_byte();
            bytes[size++] = byte;
 
            /* if first byte is 0xE0, wait for the second byte */
            if (size == 1 && byte == TWO_BYTE_PREFIX)
              break;
 
            /* we have a complete scancode */
            bool make = !(bytes[size - 1] & BREAKCODE_MSB);
            kbd_print_scancode(make, size, bytes);
 
            if (size == 1 && byte == ESC_BREAKCODE)
              done = true;
 
            size = 0;
          }
          break;
        default:
          break;
      }
    }
  }
 
  if (kbc_unsubscribe_int() != 0)
    return 1;
 
#ifdef LAB3
  kbd_print_no_sysinb(sys_inb_cnt);
#endif
 
  return 0;
}
 
int(kbd_test_poll)() {
  uint8_t bytes[2];
  uint8_t size = 0;
  bool done = false;
 
  while (!done) {
    uint8_t stat;
 
    if (sys_inb(KBC_STATUS_REG, (uint32_t *) &stat) != OK)
      continue;
 
#ifdef LAB3
    sys_inb_cnt++;
#endif
 
    if (!(stat & KBC_OBF)) {
      tickdelay(micros_to_ticks(DELAY_US));
      continue;
    }
 
    uint8_t byte;
    if (sys_inb(KBC_OUT_BUF, (uint32_t *) &byte) != OK)
      continue;
 
#ifdef LAB3
    sys_inb_cnt++;
#endif
 
    /* discard on error */
    if (stat & (KBC_PARITY_ERR | KBC_TIMEOUT_ERR))
      continue;
 
    bytes[size++] = byte;
 
    /* if first byte is 0xE0, wait for the second byte */
    if (size == 1 && byte == TWO_BYTE_PREFIX)
      continue;
 
    bool make = !(bytes[size - 1] & BREAKCODE_MSB);
    kbd_print_scancode(make, size, bytes);
 
    if (size == 1 && byte == ESC_BREAKCODE)
      done = true;
 
    size = 0;
  }
 
  /* re-enable KBC interrupts so Minix regains keyboard input */
  if (kbc_enable_int() != 0)
    return 1;
 
#ifdef LAB3
  kbd_print_no_sysinb(sys_inb_cnt);
#endif
 
  return 0;
}
 
int(kbd_test_timed_scan)(uint8_t n) {
  uint8_t kbc_irq_set;
  uint8_t timer_irq_set;
 
  if (kbc_subscribe_int(&kbc_irq_set) != 0)
    return 1;
 
  /* subscribe Timer 0 interrupts — uses IRQ 0 */
  int timer_hook = 0;
  if (sys_irqsetpolicy(0, IRQ_REENABLE, &timer_hook) != OK) {
    kbc_unsubscribe_int();
    return 1;
  }
  timer_irq_set = BIT(timer_hook);
 
  uint8_t bytes[2];
  uint8_t size = 0;
  bool done = false;
 
  uint32_t timer_cnt = 0;        /* counts timer interrupts                */
  uint32_t idle_ticks = 0;       /* ticks since last scancode              */
  uint32_t ticks_per_sec = 60;   /* Timer 0 default frequency is 60 Hz    */
 
  int ipc_status;
  message msg;
  int r;
 
  while (!done) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) {
      printf("driver_receive failed: %d\n", r);
      continue;
    }
 
    if (is_ipc_notify(ipc_status)) {
      switch (_ENDPOINT_P(msg.m_source)) {
        case HARDWARE:
          /* Timer interrupt */
          if (msg.m_notify.interrupts & timer_irq_set) {
            timer_cnt++;
            idle_ticks++;
 
            if (idle_ticks >= (uint32_t)(n * ticks_per_sec))
              done = true;
          }
 
          /* KBC interrupt */
          if (msg.m_notify.interrupts & kbc_irq_set) {
            kbc_ih();
 
            if (kbc_get_ih_error())
              break;
 
            idle_ticks = 0;   /* reset idle counter on any scancode */
 
            uint8_t byte = kbc_get_scancode_byte();
            bytes[size++] = byte;
 
            if (size == 1 && byte == TWO_BYTE_PREFIX)
              break;
 
            bool make = !(bytes[size - 1] & BREAKCODE_MSB);
            kbd_print_scancode(make, size, bytes);
 
            if (size == 1 && byte == ESC_BREAKCODE)
              done = true;
 
            size = 0;
          }
          break;
        default:
          break;
      }
    }
  }
 
  sys_irqrmpolicy(&timer_hook);
 
  if (kbc_unsubscribe_int() != 0)
    return 1;
 
#ifdef LAB3
  kbd_print_no_sysinb(sys_inb_cnt);
#endif
 
  return 0;
}