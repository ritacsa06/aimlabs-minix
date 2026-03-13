#include <lcom/lcf.h> 
#include <minix/syslib.h>
#include <minix/type.h>
#include "rtc.h"

#define RTC_ADDR_REG 0x70
#define RTC_DATA_REG 0x71
#define RTC_REG_A 0x0A
#define RTC_REG_B 0x0B
#define RTC_REG_DAY 0x07
#define RTC_REG_MONTH 0x08
#define RTC_REG_YEAR 0x09
#define RTC_UIP_MSK (1 << 7)
#define RTC_DM_MSK (1 << 2)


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