#include "config.h"
#include "ds3231.h"
#include "settings.h"
#include "sound.h"
#include "lamp.h"
#include "control.h"

uint16_t g_light_lux = 0;
uint8_t g_light_valid = 0;
uint8_t g_light_dark = 0;
uint8_t g_rtc_ok = 0;
rtc_time_t g_now;
uint8_t g_schedule_on = 1;
uint8_t g_lamp_on = 0;
uint8_t g_off_ticks = 0;

static uint8_t light_state_known = 0;
static uint16_t light_filter = 0;

#if !IGNORE_SCHEDULE_WINDOW
static uint8_t schedule_window_active(const rtc_time_t *t, const settings_t *s)
{
    uint16_t now_min;
    uint16_t start_min;
    uint16_t stop_min;

    now_min = (uint16_t)((uint16_t)t->hour * 60U + t->min);
    start_min = (uint16_t)((uint16_t)s->on_hour * 60U + s->on_min);
    stop_min = (uint16_t)((uint16_t)s->off_hour * 60U + s->off_min);

    if (start_min == stop_min) {
        return 1;                         /* same time = unrestricted (24 h) */
    }
    if (start_min < stop_min) {
        return (now_min >= start_min && now_min < stop_min) ? 1U : 0U;
    }
    return (now_min >= start_min || now_min < stop_min) ? 1U : 0U; /* crosses midnight */
}
#endif

/* Apply a BH1750 result.  ok=0 means the sensor has failed; the lamp is then
 * kept off by control_step_100ms() instead of treating the fault as darkness. */
void control_on_light_sample(uint8_t ok, uint16_t lux)
{
    uint16_t threshold;
    uint16_t release_level;

    if (!ok) {
        g_light_valid = 0;
        g_light_dark = 0;
        light_state_known = 0;
        light_filter = 0;
        return;
    }

    /* 1/4-step exponential filter: smooth sensor noise/flicker without
     * needing a sample array.  The first valid sample is used directly. */
    if (!light_state_known) {
        light_filter = lux;
    } else if (lux > light_filter) {
        light_filter = (uint16_t)(light_filter +
            ((uint16_t)(lux - light_filter) >> 2));
    } else if (lux < light_filter) {
        light_filter = (uint16_t)(light_filter -
            ((uint16_t)(light_filter - lux) >> 2));
    }

    g_light_lux = light_filter;
    g_light_valid = 1;
    threshold = g_settings.threshold;
    release_level = (uint16_t)(threshold + LIGHT_HYSTERESIS_LUX);

    if (!light_state_known) {
        g_light_dark = (light_filter < threshold) ? 1U : 0U;
        light_state_known = 1;
    } else if (light_filter < threshold) {
        g_light_dark = 1;
    } else if (light_filter >= release_level) {
        g_light_dark = 0;
    }
}

/* With a healthy RTC the scheduled window enables sound control.  If the RTC
 * is missing, fall back to unrestricted sound/light control and flag RTC:ERR. */
void control_refresh_schedule(void)
{
#if IGNORE_SCHEDULE_WINDOW
    g_schedule_on = 1;                   /* demo build: ignore ON/OFF window */
#else
    if (!g_rtc_ok) {
        g_schedule_on = 1;
        return;
    }
    g_schedule_on = schedule_window_active(&g_now, &g_settings);
#endif

    /* Night auto-dimming is independent of the window gate.  DS3231 must be
     * valid; without a clock the lamp stays at full brightness. */
    if (g_rtc_ok &&
        (g_now.hour >= NIGHT_START_HOUR || g_now.hour < NIGHT_END_HOUR)) {
        lamp_set_duty(LAMP_DUTY_NIGHT);
    } else {
        lamp_set_duty(LAMP_DUTY_DAY);
    }
}

/* Run every 100 ms.  Lamp = schedule enabled AND dark AND effective sound.
 * OFF_DELAY_TICKS is 30 here, so the hold time is 30 x 100 ms = 3 s. */
void control_step_100ms(void)
{
    if (!g_light_valid || !g_schedule_on || !g_light_dark) {
        if (g_lamp_on) {
            lamp_off();
            g_lamp_on = 0;
        }
        g_off_ticks = 0;
        return;
    }

    if (sound_present) {
        if (!g_lamp_on) {
            lamp_on();
            g_lamp_on = 1;
        }
        g_off_ticks = OFF_DELAY_TICKS;    /* sound present or re-triggered: reload */
    } else if (g_lamp_on) {
        if (g_off_ticks > 1U) {
            g_off_ticks--;
        } else {
            g_off_ticks = 0;
            g_lamp_on = 0;
            lamp_off();
        }
    }
}
