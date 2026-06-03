#include <lcom/lcf.h>
#include "rtc.h"

#define RTC_ADDR_REG  0x70
#define RTC_DATA_REG  0x71
#define RTC_IRQ       8
#define RTC_REG_A     0x0A
#define RTC_REG_B     0x0B
#define RTC_REG_C     0x0C
#define RTC_REG_SEC   0x00
#define RTC_REG_MIN   0x02
#define RTC_REG_HOUR  0x04
#define RTC_REG_DAY   0x07
#define RTC_REG_MONTH 0x08
#define RTC_REG_YEAR  0x09
#define RTC_UIP_MSK   BIT(7)
#define RTC_DM_MSK    BIT(2)
#define RTC_UIE_MSK   BIT(4)

static int rtc_hook_id = RTC_IRQ;

static void rtc_write_reg(uint8_t reg, uint8_t val) {
    sys_outb(RTC_ADDR_REG, reg);
    sys_outb(RTC_DATA_REG, val);
}

static uint8_t rtc_read_reg(uint8_t reg) {
    sys_outb(RTC_ADDR_REG, reg);
    uint32_t val = 0;
    sys_inb(RTC_DATA_REG, &val);
    return (uint8_t)val;
}

static uint8_t bcd_to_bin(uint8_t bcd) {
    return (uint8_t)((bcd >> 4) * 10 + (bcd & 0x0F));
}

/* ---- Original lab1 function ---- */
int rtc_read_date(rtc_date *date) {
    if (!date) return -1;
    uint8_t reg_b = rtc_read_reg(RTC_REG_B);
    int is_bcd = !(reg_b & RTC_DM_MSK);
    uint8_t reg_a;
    do { reg_a = rtc_read_reg(RTC_REG_A); } while (reg_a & RTC_UIP_MSK);
    date->day   = rtc_read_reg(RTC_REG_DAY);
    date->month = rtc_read_reg(RTC_REG_MONTH);
    date->year  = rtc_read_reg(RTC_REG_YEAR);
    if (is_bcd) {
        date->day   = bcd_to_bin(date->day);
        date->month = bcd_to_bin(date->month);
        date->year  = bcd_to_bin(date->year);
    }
    return 0;
}

/* ---- Project extensions ---- */

int rtc_subscribe_int(uint8_t *bit_no) {
    if (!bit_no) return 1;
    *bit_no = (uint8_t)rtc_hook_id;
    uint8_t reg_b = rtc_read_reg(RTC_REG_B);
    rtc_write_reg(RTC_REG_B, (uint8_t)(reg_b | RTC_UIE_MSK));
    return sys_irqsetpolicy(RTC_IRQ, IRQ_REENABLE, &rtc_hook_id) != OK;
}

int rtc_unsubscribe_int(void) {
    uint8_t reg_b = rtc_read_reg(RTC_REG_B);
    rtc_write_reg(RTC_REG_B, (uint8_t)(reg_b & ~RTC_UIE_MSK));
    return sys_irqrmpolicy(&rtc_hook_id);
}

void rtc_ih_handler(void) {
    rtc_read_reg(RTC_REG_C); /* acknowledge interrupt */
}

void rtc_get_time(uint8_t *h, uint8_t *m, uint8_t *s) {
    uint8_t reg_b = rtc_read_reg(RTC_REG_B);
    int is_bcd = !(reg_b & RTC_DM_MSK);
    uint8_t reg_a;
    do { reg_a = rtc_read_reg(RTC_REG_A); } while (reg_a & RTC_UIP_MSK);
    uint8_t hour = rtc_read_reg(RTC_REG_HOUR);
    uint8_t min  = rtc_read_reg(RTC_REG_MIN);
    uint8_t sec  = rtc_read_reg(RTC_REG_SEC);
    if (is_bcd) { hour = bcd_to_bin(hour); min = bcd_to_bin(min); sec = bcd_to_bin(sec); }
    if (h) *h = hour;
    if (m) *m = min;
    if (s) *s = sec;
}

uint32_t rtc_get_seed(void) {
    uint8_t h = 0, m = 0, s = 0;
    rtc_get_time(&h, &m, &s);
    uint32_t seed = (uint32_t)(h * 3600u + m * 60u + s);
    return seed ? seed : 0xDEADBEEFu;
}
