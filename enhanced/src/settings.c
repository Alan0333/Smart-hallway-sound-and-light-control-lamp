#include "config.h"
#include "ds3231.h"
#include "settings.h"

#define RTC_RAM_MAGIC0                  0U
#define RTC_RAM_MAGIC1                  1U
#define RTC_RAM_THR_H                   2U
#define RTC_RAM_THR_L                   3U
#define RTC_RAM_ON_H                    4U
#define RTC_RAM_ON_M                    5U
#define RTC_RAM_OFF_H                   6U
#define RTC_RAM_OFF_M                   7U
#define RTC_RAM_CHECK                   8U

settings_t g_settings;

static void settings_defaults(void)
{
    g_settings.threshold = LIGHT_DEFAULT_THRESHOLD;
    g_settings.on_hour = DEFAULT_ON_HOUR;
    g_settings.on_min = DEFAULT_ON_MIN;
    g_settings.off_hour = DEFAULT_OFF_HOUR;
    g_settings.off_min = DEFAULT_OFF_MIN;
}

void settings_load(void)
{
    uint8_t m0;
    uint8_t m1;
    uint8_t th_hi;
    uint8_t th_lo;
    uint8_t on_h;
    uint8_t on_m;
    uint8_t off_h;
    uint8_t off_m;
    uint8_t check;
    uint16_t threshold;

    m0 = ds3231_sram_read(RTC_RAM_MAGIC0);
    m1 = ds3231_sram_read(RTC_RAM_MAGIC1);
    th_hi = ds3231_sram_read(RTC_RAM_THR_H);
    th_lo = ds3231_sram_read(RTC_RAM_THR_L);
    on_h = ds3231_sram_read(RTC_RAM_ON_H);
    on_m = ds3231_sram_read(RTC_RAM_ON_M);
    off_h = ds3231_sram_read(RTC_RAM_OFF_H);
    off_m = ds3231_sram_read(RTC_RAM_OFF_M);
    check = ds3231_sram_read(RTC_RAM_CHECK);

    threshold = (uint16_t)(((uint16_t)th_hi << 8) | th_lo);
    if (m0 == 0xA5U && m1 == 0x5AU &&
        check == (uint8_t)(th_hi ^ th_lo ^ on_h ^ on_m ^ off_h ^ off_m) &&
        threshold >= LIGHT_THRESHOLD_MIN && threshold <= LIGHT_THRESHOLD_MAX &&
        on_h < 24U && on_m < 60U && off_h < 24U && off_m < 60U) {
        g_settings.threshold = threshold;
        g_settings.on_hour = on_h;
        g_settings.on_min = on_m;
        g_settings.off_hour = off_h;
        g_settings.off_min = off_m;
        return;
    }

    settings_defaults();
    settings_save();
}

void settings_save(void)
{
    uint8_t th_hi;
    uint8_t th_lo;
    uint8_t check;

    th_hi = (uint8_t)(g_settings.threshold >> 8);
    th_lo = (uint8_t)(g_settings.threshold & 0xFFU);
    check = (uint8_t)(th_hi ^ th_lo ^ g_settings.on_hour ^ g_settings.on_min ^
                      g_settings.off_hour ^ g_settings.off_min);

    ds3231_sram_write(RTC_RAM_MAGIC0, 0xA5U);
    ds3231_sram_write(RTC_RAM_MAGIC1, 0x5AU);
    ds3231_sram_write(RTC_RAM_THR_H, th_hi);
    ds3231_sram_write(RTC_RAM_THR_L, th_lo);
    ds3231_sram_write(RTC_RAM_ON_H, g_settings.on_hour);
    ds3231_sram_write(RTC_RAM_ON_M, g_settings.on_min);
    ds3231_sram_write(RTC_RAM_OFF_H, g_settings.off_hour);
    ds3231_sram_write(RTC_RAM_OFF_M, g_settings.off_min);
    ds3231_sram_write(RTC_RAM_CHECK, check);
}
