#include <lcom/lcf.h>
#include <lcom/timer.h>

#include <stdint.h>

#include "i8254.h"

static uint32_t timer_counter = 0;

int (timer_set_frequency)(uint8_t timer, uint32_t freq) {
  /* To be implemented by the students */
  printf("%s is not yet implemented!\n", __func__);

  return 1;
}

int (timer_subscribe_int)(uint8_t *bit_no) {
  
  static int hook_id = 0; 
  
  if (sys_irqsetpolicy(TIMER0_IRQ, IRQ_REENABLE, &hook_id) != 0) {
    return 1;
  }
  
  if (sys_irqenable(&hook_id) != 0) {
    return 1;
  }
  
  *bit_no = hook_id;
  return 0;
}

int (timer_unsubscribe_int)() {
  static int hook_id = 0;

  if (sys_irqdisable(&hook_id) != 0) {
    return 1;
  }

  if (sys_irqrmpolicy(&hook_id) != 0) {
    return 1;
  }

  return 0;
}

void (timer_int_handler)() {
  timer_counter++;
}

int (timer_get_conf)(uint8_t timer, uint8_t *st) {
  /* To be implemented by the students */
  printf("%s is not yet implemented!\n", __func__);

  return 1;
}

int (timer_display_conf)(uint8_t timer, uint8_t st,
                        enum timer_status_field field) {
  /* To be implemented by the students */
  printf("%s is not yet implemented!\n", __func__);

  return 1;
}

uint32_t (timer_print_elapsed_time)() {
  return timer_counter;
}
