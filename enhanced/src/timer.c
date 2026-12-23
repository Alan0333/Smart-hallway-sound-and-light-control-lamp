#include <reg52.h>
#include "config.h"
#include "timer.h"
#include "sound.h"
#include "lamp.h"

volatile uint8_t flag_1ms = 0;
volatile uint8_t flag_100ms = 0;
volatile uint8_t flag_200ms = 0;
volatile uint8_t flag_1000ms = 0;

static uint8_t count_100ms = 0;
static uint8_t count_200ms = 0;
static uint16_t count_1000ms = 0;

void timer0_init(void)
{
    TMOD = (uint8_t)((TMOD & 0xF0U) | 0x01U);   /* Timer 0, mode 1, 16-bit */
    TH0 = (uint8_t)(T0_RELOAD >> 8);
    TL0 = (uint8_t)T0_RELOAD;
    TF0 = 0;
    ET0 = 1;
    TR0 = 1;
    EA = 1;
}

/* 1 ms system tick: sound acquisition and all main-loop time bases. */
void timer0_isr(void) interrupt 1
{
    TH0 = (uint8_t)(T0_RELOAD >> 8);
    TL0 = (uint8_t)T0_RELOAD;

    sound_tick_1ms();
    lamp_tick_1ms();
    flag_1ms = 1;

    if (++count_100ms >= 100U) {
        count_100ms = 0;
        flag_100ms = 1;
    }
    if (++count_200ms >= 200U) {
        count_200ms = 0;
        flag_200ms = 1;
    }
    if (++count_1000ms >= 1000U) {
        count_1000ms = 0;
        flag_1000ms = 1;
    }
}

/* Used only during start-up / sensor re-initialisation, never in the main loop. */
void timer_delay_ms(uint16_t ms)
{
    while (ms != 0U) {
        while (!flag_1ms) {
            ;
        }
        flag_1ms = 0;
        ms--;
    }
}
