#pragma once
#include <stdint.h>

int      rtc_subscribe_int(uint8_t *bit_no);
int      rtc_unsubscribe_int(void);
void     rtc_ih_handler(void);
void     rtc_get_time(uint8_t *h, uint8_t *m, uint8_t *s);
uint32_t rtc_get_seed(void);
