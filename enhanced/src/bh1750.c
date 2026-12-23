#include "config.h"
#include "timer.h"
#include "i2c.h"
#include "bh1750.h"

#define BH1750_POWER_ON         0x01U
#define BH1750_RESET            0x07U
#define BH1750_CONT_H_RES      0x10U

static uint8_t bh1750_command(uint8_t command)
{
    i2c_select(I2C_BUS_BH1750);
    i2c_start();
    if (i2c_write_byte(BH1750_ADDR)) {
        i2c_stop();
        return 0;
    }
    if (i2c_write_byte(command)) {
        i2c_stop();
        return 0;
    }
    i2c_stop();
    return 1;
}

/* Leaves the sensor in continuous high-resolution mode and waits for the
 * first conversion (max. 180 ms).  Requires Timer 0 interrupts to be running. */
uint8_t bh1750_init(void)
{
    if (!bh1750_command(BH1750_POWER_ON)) {
        return 0;
    }
    timer_delay_ms(10);
    if (!bh1750_command(BH1750_RESET)) {
        return 0;
    }
    timer_delay_ms(10);
    if (!bh1750_command(BH1750_CONT_H_RES)) {
        return 0;
    }
    timer_delay_ms(180);
    return 1;
}

/* raw / 1.2, calculated without 32-bit arithmetic: (raw/6)*5 + (raw%6)*5/6. */
uint8_t bh1750_read(uint16_t *lux)
{
    uint8_t msb;
    uint8_t lsb;
    uint16_t raw;
    uint16_t whole;
    uint16_t rest;

    i2c_select(I2C_BUS_BH1750);
    i2c_start();
    if (i2c_write_byte(BH1750_ADDR)) {
        i2c_stop();
        return 0;
    }
    i2c_start();                         /* repeated START */
    if (i2c_write_byte((uint8_t)(BH1750_ADDR | 0x01U))) {
        i2c_stop();
        return 0;
    }
    msb = i2c_read_byte(1);
    lsb = i2c_read_byte(0);
    i2c_stop();

    raw = (uint16_t)(((uint16_t)msb << 8) | lsb);
    whole = raw / 6U;
    rest = raw % 6U;
    *lux = (uint16_t)(whole * 5U + (rest * 5U) / 6U);
    return 1;
}
