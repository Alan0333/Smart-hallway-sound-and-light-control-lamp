#ifndef SETTINGS_H
#define SETTINGS_H

#include "config.h"

typedef struct {
    uint16_t threshold;
    uint8_t on_hour;
    uint8_t on_min;
    uint8_t off_hour;
    uint8_t off_min;
} settings_t;

extern settings_t g_settings;

void settings_load(void);
void settings_save(void);

#endif
