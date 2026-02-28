#include "rtc.h"
#include "bitwise.h"

#include <minix/syslib.h>
#include <stdint.h>

#define RTC_ADDR_REG 0x70
#define RTC_DATA_REG 0x71

#define REG_A 0x0A
#define REG_DAY 0x07
#define REG_MONTH 0x08
#define REG_YEAR 0x09

static int read_rtc_register(uint8_t reg, uint8_t *val) {
    int ret;

    ret = sys_outb(RTC_ADDR_REG, reg);
    if (ret != 0) return ret;

    ret = sys_inb(RTC_DATA_REG, (uint32_t*)val);
    return ret;
}

static int bcd_to_bin(uint8_t bcd) {
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

int rtc_read_date(rtc_date *date) {
    uint8_t regA, day, month, year;
    int ret;

    // Wait until UIP bit is 0
    do {
        ret = read_rtc_register(REG_A, &regA);
        if (ret != 0) return ret;
    } while (is_set(regA, 7)); // UIP is bit 7

    // Read day, month, year
    ret = read_rtc_register(REG_DAY, &day);
    if (ret != 0) return ret;
    ret = read_rtc_register(REG_MONTH, &month);
    if (ret != 0) return ret;
    ret = read_rtc_register(REG_YEAR, &year);
    if (ret != 0) return ret;

    // Convert BCD to binary if necessary
    ret = read_rtc_register(0x0B, &regA); // Register B
    if (ret != 0) return ret;
    if (!is_set(regA, 2)) { // Bit 2 = 0 => BCD mode
        day = bcd_to_bin(day);
        month = bcd_to_bin(month);
        year = bcd_to_bin(year);
    }

    date->day = day;
    date->month = month;
    date->year = year;

    return 0;
}
