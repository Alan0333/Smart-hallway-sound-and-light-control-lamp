#include <reg52.h>
#include <intrins.h>
#include "config.h"
#include "i2c.h"

/* OLED bus: P1.0/P1.1; BH1750 bus: P1.3/P1.4; DS3231 bus: P2.1/P2.0.
 * The on-board LEDs D1/D2/D3 use P3.5/P3.6/P3.7, so they do not conflict. */
sbit OLED_SCL = P1 ^ 0;
sbit OLED_SDA = P1 ^ 1;
sbit BH_SCL = P1 ^ 3;
sbit BH_SDA = P1 ^ 4;
sbit RTC_SCL = P2 ^ 1;
sbit RTC_SDA = P2 ^ 0;

static uint8_t i2c_bus = I2C_BUS_OLED;

static void i2c_delay(void)
{
    _nop_();
    _nop_();
    _nop_();
    _nop_();
    _nop_();
}

void i2c_select(uint8_t bus)
{
    i2c_bus = bus;
}

static void scl_write(uint8_t value)
{
    if (i2c_bus == I2C_BUS_OLED) {
        OLED_SCL = value ? 1 : 0;
    } else if (i2c_bus == I2C_BUS_BH1750) {
        BH_SCL = value ? 1 : 0;
    } else {
        RTC_SCL = value ? 1 : 0;
    }
}

static void sda_write(uint8_t value)
{
    if (i2c_bus == I2C_BUS_OLED) {
        OLED_SDA = value ? 1 : 0;
    } else if (i2c_bus == I2C_BUS_BH1750) {
        BH_SDA = value ? 1 : 0;
    } else {
        RTC_SDA = value ? 1 : 0;
    }
}

static uint8_t sda_read(void)
{
    if (i2c_bus == I2C_BUS_OLED) {
        return OLED_SDA ? 1U : 0U;
    }
    if (i2c_bus == I2C_BUS_BH1750) {
        return BH_SDA ? 1U : 0U;
    }
    return RTC_SDA ? 1U : 0U;
}

/* Release the currently selected bus in case a slave was interrupted mid-byte. */
void i2c_recover(void)
{
    uint8_t i;

    sda_write(1);
    scl_write(1);
    i2c_delay();
    for (i = 0; i < 9U; i++) {
        scl_write(0);
        i2c_delay();
        scl_write(1);
        i2c_delay();
    }
    sda_write(0);
    i2c_delay();
    scl_write(1);
    i2c_delay();
    sda_write(1);
    i2c_delay();
}

void i2c_start(void)
{
    sda_write(1);
    scl_write(1);
    i2c_delay();
    sda_write(0);
    i2c_delay();
    scl_write(0);
    i2c_delay();
}

void i2c_stop(void)
{
    sda_write(0);
    i2c_delay();
    scl_write(1);
    i2c_delay();
    sda_write(1);
    i2c_delay();
}

/* Returns 0 when the slave acknowledged, 1 on NACK. */
uint8_t i2c_write_byte(uint8_t value)
{
    uint8_t i;
    uint8_t nack;

    for (i = 0; i < 8U; i++) {
        sda_write((value & 0x80U) ? 1U : 0U);
        value <<= 1;
        i2c_delay();
        scl_write(1);
        i2c_delay();
        scl_write(0);
        i2c_delay();
    }

    sda_write(1);
    i2c_delay();
    scl_write(1);
    i2c_delay();
    nack = sda_read();
    i2c_delay();
    scl_write(0);
    i2c_delay();
    return nack;
}

/* send_ack != 0 sends ACK after the byte; 0 sends NACK (last byte). */
uint8_t i2c_read_byte(uint8_t send_ack)
{
    uint8_t i;
    uint8_t value = 0;

    sda_write(1);
    for (i = 0; i < 8U; i++) {
        value <<= 1;
        scl_write(1);
        i2c_delay();
        if (sda_read()) {
            value |= 0x01U;
        }
        scl_write(0);
        i2c_delay();
    }

    if (send_ack) {
        sda_write(0);
    } else {
        sda_write(1);
    }
    i2c_delay();
    scl_write(1);
    i2c_delay();
    scl_write(0);
    i2c_delay();
    sda_write(1);
    i2c_delay();
    return value;
}
