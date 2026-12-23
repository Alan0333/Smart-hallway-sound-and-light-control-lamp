#ifndef OLED_H
#define OLED_H

#include "config.h"

extern uint8_t g_oled_ok;

uint8_t oled_init(void);
uint8_t oled_draw_line(uint8_t page, const char *text, uint8_t inverse);

#endif
