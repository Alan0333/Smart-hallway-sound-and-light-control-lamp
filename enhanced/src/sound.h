#ifndef SOUND_H
#define SOUND_H

#include "config.h"

extern volatile uint8_t sound_present;

void sound_init(void);
void sound_tick_1ms(void);
uint8_t sound_get_level(void);
uint8_t sound_get_raw(void);
uint8_t sound_get_active_level(void);
uint8_t sound_get_threshold(void);
void sound_set_active_level(uint8_t level);

#endif
