#include "config.h"
#include "ds3231.h"
#include "settings.h"
#include "sound.h"
#include "oled.h"
#include "control.h"
#include "ui.h"

static char xdata line_cache[8][17];
static uint8_t cache_valid = 0;

void ui_init(void)
{
    cache_valid = 0;
}

void ui_invalidate(void)
{
    cache_valid = 0;
}

static void line_clear(char *line)
{
    uint8_t i;
    for (i = 0; i < 16U; i++) {
        line[i] = ' ';
    }
    line[16] = 0;
}

static void put_text(char *line, uint8_t pos, const char *text)
{
    while (*text != 0 && pos < 16U) {
        line[pos++] = *text++;
    }
}

static void put_u2(char *line, uint8_t pos, uint8_t value)
{
    line[pos] = (char)('0' + (value / 10U));
    line[pos + 1U] = (char)('0' + (value % 10U));
}

static void put_u3(char *line, uint8_t pos, uint16_t value)
{
    line[pos] = (char)('0' + (value / 100U));
    value %= 100U;
    line[pos + 1U] = (char)('0' + (value / 10U));
    line[pos + 2U] = (char)('0' + (value % 10U));
}

static void put_u4(char *line, uint8_t pos, uint16_t value)
{
    line[pos] = (char)('0' + (value / 1000U));
    value %= 1000U;
    line[pos + 1U] = (char)('0' + (value / 100U));
    value %= 100U;
    line[pos + 2U] = (char)('0' + (value / 10U));
    line[pos + 3U] = (char)('0' + (value % 10U));
}

#if !IGNORE_SCHEDULE_WINDOW
static void put_hhmm(char *line, uint8_t pos, uint8_t hour, uint8_t min)
{
    put_u2(line, pos, hour);
    line[pos + 2U] = ':';
    put_u2(line, pos + 3U, min);
}
#endif

static void ui_set_line(uint8_t page, const char *text)
{
    uint8_t i;
    uint8_t changed = 0;

    if (!g_oled_ok) {
        cache_valid = 0;
        return;
    }
    if (!cache_valid) {
        changed = 1;
    } else {
        for (i = 0; i < 17U; i++) {
            if (line_cache[page][i] != text[i]) {
                changed = 1;
                break;
            }
        }
    }
    if (!changed) {
        return;
    }
    for (i = 0; i < 17U; i++) {
        line_cache[page][i] = text[i];
    }
    if (!oled_draw_line(page, text, 0)) {
        g_oled_ok = 0;
        cache_valid = 0;
    }
}

void ui_draw(void)
{
    char line[17];
    uint8_t countdown;

    if (!g_oled_ok) {
        cache_valid = 0;
        return;
    }

    /* Row 0: light level and dark/day decision. */
    line_clear(line);
    if (!g_light_valid) {
        put_text(line, 0, "LUX:----  ERROR");
    } else {
        put_text(line, 0, "LUX:");
        put_u4(line, 4, (g_light_lux > 9999U) ? 9999U : g_light_lux);
        put_text(line, 8, "lx");
        if (g_light_dark) {
            put_text(line, 12, "DARK");
        } else {
            put_text(line, 13, "DAY");
        }
    }
    ui_set_line(0, line);

    /* Row 1: lamp (three on-board LEDs) and countdown. */
    line_clear(line);
    put_text(line, 0, "LAMP:");
    if (g_lamp_on) {
        put_text(line, 5, "ON OFF:");
        countdown = (uint8_t)((g_off_ticks + 9U) / 10U);
        put_u2(line, 12, countdown);
        line[14] = 's';
    } else {
        put_text(line, 5, "OFF OFF:--");
    }
    ui_set_line(1, line);

    /* Screen row 8 (controller page 7): real-time clock at the bottom. */
    line_clear(line);
    put_text(line, 0, "TIME:");
    if (g_rtc_ok) {
        put_u2(line, 5, g_now.hour);
        line[7] = ':';
        put_u2(line, 8, g_now.min);
        line[10] = ':';
        put_u2(line, 11, g_now.sec);
    } else {
        put_text(line, 5, "--:--:--");
    }
    ui_set_line(7, line);

    /* Screen row 3 (controller page 2): schedule window. */
    line_clear(line);
#if IGNORE_SCHEDULE_WINDOW
    put_text(line, 0, "SCH:IGNORED");
#else
    put_text(line, 0, "SCH:");
    put_hhmm(line, 4, g_settings.on_hour, g_settings.on_min);
    line[9] = '-';
    put_hhmm(line, 10, g_settings.off_hour, g_settings.off_min);
#endif
    ui_set_line(2, line);

    /* Screen row 4 (controller page 3): live sound activity score (0..80). */
    line_clear(line);
    put_text(line, 0, "SND:");
    put_u3(line, 4, (uint16_t)sound_get_level());
    put_text(line, 7, "/080 T");
    put_u2(line, 13, sound_get_threshold());
    ui_set_line(3, line);

    if (g_oled_ok) {
        cache_valid = 1;
    }
}
