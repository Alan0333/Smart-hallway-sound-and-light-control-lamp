#ifndef DS3231_H
#define DS3231_H

#include "config.h"

typedef struct {
    uint8_t sec;
    uint8_t min;
    uint8_t hour;
    uint8_t date;
    uint8_t month;
    uint8_t week;
    uint8_t year;
} rtc_time_t;

uint8_t ds3231_init(void);
uint8_t ds3231_read_time(rtc_time_t *t);
uint8_t ds3231_write_time(const rtc_time_t *t);
uint8_t ds3231_sram_read(uint8_t addr);
void ds3231_sram_write(uint8_t addr, uint8_t value);

#endif
