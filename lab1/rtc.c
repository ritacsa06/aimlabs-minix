<<<<<<< HEAD
#include <lcom/lcf.h> 
#include <minix/syslib.h>
#include <stdint.h>
#include "rtc.h"
=======
#include "rtc.h"
#include <lcom/lcf.h>
#include <stddef.h>
#define TODO return -1
>>>>>>> 14fcac5ec07e017acb3860b3a9a6ecd65102bd5e

#define RTC_ADDR_REG 0x70
#define RTC_DATA_REG 0x71
#define RTC_REG_A 0x0A
#define RTC_REG_B 0x0B
#define RTC_REG_DAY 0x07
#define RTC_REG_MONTH 0x08
#define RTC_REG_YEAR 0x09
#define RTC_UIP_MSK (1 << 7)
#define RTC_DM_MSK (1 << 2)

<<<<<<< HEAD

#define RTC_DELAY_MICROS 250

static int bcd_to_bin(uint8_t bcd) {
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

int rtc_read_date(rtc_date *date) {
    uint32_t reg_a, reg_b, day, month, year;


    while (true) {
        if (sys_outb(RTC_ADDR_REG, RTC_REG_A) != 0) return 1;
        if (sys_inb(RTC_DATA_REG, &reg_a) != 0) return 1;
        
        if (!(reg_a & RTC_UIP_MSK)) break;


        tickdelay(micros_to_ticks(RTC_DELAY_MICROS));
    }

  
    sys_outb(RTC_ADDR_REG, RTC_REG_DAY);
    sys_inb(RTC_DATA_REG, &day);
    
    sys_outb(RTC_ADDR_REG, RTC_REG_MONTH);
    sys_inb(RTC_DATA_REG, &month);
    
    sys_outb(RTC_ADDR_REG, RTC_REG_YEAR);
    sys_inb(RTC_DATA_REG, &year);

   
    sys_outb(RTC_ADDR_REG, RTC_REG_B);
    sys_inb(RTC_DATA_REG, &reg_b);

    if (!(reg_b & RTC_DM_MSK)) {
        date->day = (uint8_t) bcd_to_bin(day);
        date->month = (uint8_t) bcd_to_bin(month);
        date->year = (uint8_t) bcd_to_bin(year);
    } else {
        date->day = (uint8_t) day;
        date->month = (uint8_t) month;
        date->year = (uint8_t) year;
    }

    return 0;
}
=======
static int bcd_to_bin(uint8_t bcd) { return (bcd & 0xF) + ((bcd >> 4) * 10); }

static uint8_t rtc_read_reg(uint8_t reg) {
    sys_outb(RTC_ADDR_REG, reg);
    uint32_t value;
    sys_inb(RTC_DATA_REG, &value);
    uint8_t value2 = (uint8_t) value;
    return value2;
}

int rtc_read_date(rtc_date *date) {
    if (date == NULL) {
        return -1;
    }
    
    // Read register B to check if BCD mode
    uint8_t reg_b = rtc_read_reg(RTC_REG_B);
    int is_bcd = !(reg_b & RTC_DM_MSK);
    
    // Wait for UIP (Update In Progress) flag to be 0
    uint8_t reg_a;
    do {
        reg_a = rtc_read_reg(RTC_REG_A);
    } while (reg_a & RTC_UIP_MSK);
    
    // Read date values
    date->day = rtc_read_reg(RTC_REG_DAY);
    date->month = rtc_read_reg(RTC_REG_MONTH);
    date->year = rtc_read_reg(RTC_REG_YEAR);
    
    // Convert from BCD to binary if necessary
    if (is_bcd) {
        date->day = bcd_to_bin(date->day);
        date->month = bcd_to_bin(date->month);
        date->year = bcd_to_bin(date->year);
    }
    
    return 0;
}

>>>>>>> 14fcac5ec07e017acb3860b3a9a6ecd65102bd5e
