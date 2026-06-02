#include <lcom/lcf.h>
#include <lcom/timer.h>
#include <stdint.h>

/* i8254 constants needed locally */
#ifndef TIMER_FREQ
#define TIMER_FREQ   1193182u
#endif
#ifndef TIMER0_IRQ
#define TIMER0_IRQ   0
#endif
#ifndef TIMER_CTRL
#define TIMER_CTRL   0x43
#endif
#ifndef TIMER_0
#define TIMER_0      0x40
#endif
#ifndef TIMER_LSB_MSB
#define TIMER_LSB_MSB 0x30
#endif
#ifndef TIMER_SEL0
#define TIMER_SEL0   0x00
#endif
#ifndef TIMER_RB_CMD
#define TIMER_RB_CMD 0xC0
#endif
#ifndef TIMER_RB_COUNT_
#define TIMER_RB_COUNT_ 0x20
#endif
#ifndef TIMER_RB_SEL
#define TIMER_RB_SEL(t) (0x02 << (t))
#endif
#ifndef TIMER_BCD
#define TIMER_BCD    0x01
#endif

uint32_t timer_counter = 0;
static int hook_id = 1;

int (timer_set_frequency)(uint8_t timer, uint32_t freq) {
    if (timer > 2 || freq < 19 || freq > TIMER_FREQ) return 1;

    uint8_t st;
    if (timer_get_conf(timer, &st) != 0) return 1;

    uint8_t ctrl = (uint8_t)((st & 0x0F) | TIMER_LSB_MSB);
    if      (timer == 0) ctrl |= TIMER_SEL0;
    else if (timer == 1) ctrl |= (uint8_t)(1 << 6);
    else                 ctrl |= (uint8_t)(2 << 6);

    if (sys_outb(TIMER_CTRL, ctrl) != 0) return 1;

    uint16_t div = (uint16_t)(TIMER_FREQ / freq);
    uint8_t lsb, msb;
    util_get_LSB(div, &lsb);
    util_get_MSB(div, &msb);
    if (sys_outb(TIMER_0 + timer, lsb) != 0) return 1;
    if (sys_outb(TIMER_0 + timer, msb) != 0) return 1;
    return 0;
}

int (timer_subscribe_int)(uint8_t *bit_no) {
    if (!bit_no) return 1;
    *bit_no = (uint8_t)hook_id;
    return sys_irqsetpolicy(TIMER0_IRQ, IRQ_REENABLE, &hook_id) != OK;
}

int (timer_unsubscribe_int)(void) {
    return sys_irqrmpolicy(&hook_id);
}

void (timer_int_handler)(void) {
    timer_counter++;
}

int (timer_get_conf)(uint8_t timer, uint8_t *st) {
    if (timer > 2 || !st) return 1;
    uint8_t rb = (uint8_t)(TIMER_RB_CMD | TIMER_RB_COUNT_ | TIMER_RB_SEL(timer));
    if (sys_outb(TIMER_CTRL, rb) != 0) return 1;
    return util_sys_inb(TIMER_0 + timer, st);
}
