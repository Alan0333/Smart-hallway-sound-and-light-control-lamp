#include <reg52.h>
#include "config.h"
#include "timer.h"
#include "i2c.h"
#include "bh1750.h"
#include "ds3231.h"
#include "settings.h"
#include "oled.h"
#include "sound.h"
#include "lamp.h"
#include "control.h"
#include "ui.h"
#include "uart.h"

static uint8_t light_fail_count = 0;

static void light_task(void)
{
    uint16_t lux;

    if (bh1750_read(&lux)) {
        light_fail_count = 0;
        control_on_light_sample(1, lux);
    } else {
        if (light_fail_count < 255U) {
            light_fail_count++;
        }
        if (light_fail_count >= 3U) {
            control_on_light_sample(0, 0);
        }
    }
}

static void clock_task(void)
{
    if (g_rtc_ok) {
        if (!ds3231_read_time(&g_now)) {
            g_rtc_ok = 0;
        }
    }
    control_refresh_schedule();
}

void main(void)
{
    uint8_t bus;

    /* STC89C52RC has 256 bytes of internal data RAM.  Keil's AT89C52 default
     * start-up places SP near 0x64; move it above the lower 128-byte direct
     * area so the full upper 128 bytes are available as a safe call stack. */
    SP = 0x7F;

    timer0_init();                       /* 1 ms tick; interrupts live for delay_ms */
    lamp_init();                         /* D1/D2/D3 off */
    sound_init();

    for (bus = 0; bus < 3U; bus++) {
        i2c_select(bus);
        i2c_recover();
    }

    g_rtc_ok = ds3231_init();            /* probe/init DS3231 at 0x68 */
    if (g_rtc_ok) {
        (void)ds3231_read_time(&g_now);
    }
    settings_load();
    control_refresh_schedule();

    (void)oled_init();
    (void)bh1750_init();                 /* blocks ~200 ms: uses Timer0 delay */
    light_task();
    control_step_100ms();
    uart_init();                         /* Timer2 baud gen, 9600 8N1 */
    ui_init();
    ui_draw();

    while (1) {
        uart_poll();

        if (flag_100ms) {
            flag_100ms = 0;
            control_step_100ms();
        }

        if (flag_200ms) {
            flag_200ms = 0;
            light_task();
            clock_task();
            ui_draw();
        }

        if (flag_1000ms) {
            flag_1000ms = 0;

            if (!g_rtc_ok) {              /* hot-plug / late power-up recovery */
                if (ds3231_init()) {
                    g_rtc_ok = 1;
                    if (ds3231_read_time(&g_now)) {
                        settings_load();  /* load saved window/threshold from RTC RAM */
                        control_refresh_schedule();
                    } else {
                        g_rtc_ok = 0;
                    }
                }
            }

            if (!g_light_valid) {         /* fault mode only: 200 ms blocking restart */
                light_fail_count = 0;
                if (bh1750_init()) {
                    light_task();
                }
            }

            if (!g_oled_ok) {             /* display absent at power-up: retry */
                if (oled_init()) {
                    ui_invalidate();
                    ui_draw();
                }
            }
        }
    }
}
