#include <reg52.h>
#include "config.h"
#include "lamp.h"

/* STC12/STC89 V1.0 board LEDs: D1=P3.5, D2=P3.6, D3=P3.7, active low. */
sbit LED_D1 = P3 ^ 5;
sbit LED_D2 = P3 ^ 6;
sbit LED_D3 = P3 ^ 7;

void lamp_init(void)
{
    lamp_off();
}

void lamp_on(void)
{
#if LED_ON_LEVEL
    LED_D1 = 1;
    LED_D2 = 1;
    LED_D3 = 1;
#else
    LED_D1 = 0;
    LED_D2 = 0;
    LED_D3 = 0;
#endif
}

void lamp_off(void)
{
#if LED_ON_LEVEL
    LED_D1 = 0;
    LED_D2 = 0;
    LED_D3 = 0;
#else
    LED_D1 = 1;
    LED_D2 = 1;
    LED_D3 = 1;
#endif
}
