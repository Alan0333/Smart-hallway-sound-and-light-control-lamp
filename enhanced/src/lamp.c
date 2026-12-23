#include <reg52.h>
#include "config.h"
#include "lamp.h"

/* STC12/STC89 V1.0 board LEDs: D1=P3.5, D2=P3.6, D3=P3.7, active low. */
sbit LED_D1 = P3 ^ 5;
sbit LED_D2 = P3 ^ 6;
sbit LED_D3 = P3 ^ 7;

/* lamp_on/lamp_off only request the state; the Timer0 ISR produces the PWM
 * waveform on every 1 ms tick.  10 ticks = 100 Hz, duty 0..10. */
static volatile uint8_t lamp_request = 0;
static volatile uint8_t lamp_duty = LAMP_DUTY_DAY;
static volatile uint8_t lamp_step = 0;

static void lamp_pins(uint8_t on)
{
#if LED_ON_LEVEL
    LED_D1 = on;
    LED_D2 = on;
    LED_D3 = on;
#else
    LED_D1 = (on != 0U) ? 0 : 1;
    LED_D2 = (on != 0U) ? 0 : 1;
    LED_D3 = (on != 0U) ? 0 : 1;
#endif
}

void lamp_init(void)
{
    lamp_request = 0;
    lamp_duty = LAMP_DUTY_DAY;
    lamp_step = 0;
    lamp_pins(0);
}

void lamp_on(void)
{
    lamp_step = 0;
    lamp_request = 1;
}

void lamp_off(void)
{
    lamp_request = 0;
    lamp_step = 0;
    lamp_pins(0);
}

void lamp_set_duty(uint8_t duty)
{
    if (duty > LAMP_PWM_STEPS) {
        duty = LAMP_PWM_STEPS;
    }
    lamp_duty = duty;
}

uint8_t lamp_get_duty(void)
{
    return lamp_duty;
}

/* Called from Timer0 ISR.  At 100 % duty the pins stay active continuously;
 * at 30 % they are active for 3 of every 10 one-millisecond periods. */
void lamp_tick_1ms(void)
{
    if (!lamp_request) {
        return;
    }
    lamp_pins((lamp_step < lamp_duty) ? 1U : 0U);
    lamp_step++;
    if (lamp_step >= LAMP_PWM_STEPS) {
        lamp_step = 0;
    }
}
