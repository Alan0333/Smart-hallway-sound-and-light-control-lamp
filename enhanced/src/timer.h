#ifndef TIMER_H
#define TIMER_H

#include "config.h"

extern volatile uint8_t flag_1ms;
extern volatile uint8_t flag_100ms;
extern volatile uint8_t flag_200ms;
extern volatile uint8_t flag_1000ms;

void timer0_init(void);
void timer_delay_ms(uint16_t ms);

#endif
