#ifndef CONTROL_H
#define CONTROL_H

#include "config.h"
#include "ds3231.h"

extern uint16_t g_light_lux;
extern uint8_t g_light_valid;
extern uint8_t g_light_dark;
extern uint8_t g_rtc_ok;
extern rtc_time_t g_now;
extern uint8_t g_schedule_on;
extern uint8_t g_lamp_on;
extern uint8_t g_off_ticks;

void control_on_light_sample(uint8_t ok, uint16_t lux);
void control_refresh_schedule(void);
void control_step_100ms(void);

#endif
