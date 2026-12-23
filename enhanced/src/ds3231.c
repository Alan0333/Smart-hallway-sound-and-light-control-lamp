#include "config.h"
#include "i2c.h"
#include "ds3231.h"

#define DS3231_REG_SEC                  0x00U
#define DS3231_REG_MIN                  0x01U
#define DS3231_REG_HOUR                 0x02U
#define DS3231_REG_WEEK                 0x03U
#define DS3231_REG_DATE                 0x04U
#define DS3231_REG_MONTH                0x05U
#define DS3231_REG_YEAR                 0x06U
#define DS3231_REG_CONTROL              0x0EU
#define DS3231_REG_STATUS               0x0FU

static uint8_t bcd_to_bin(uint8_t value)
{
    return (uint8_t)(((value >> 4) * 10U) + (value & 0x0FU));
}

static uint8_t bin_to_bcd(uint8_t value)
{
    return (uint8_t)(((value / 10U) << 4) | (value % 10U));
}

static uint8_t bcd_valid(uint8_t value, uint8_t low, uint8_t high)
{
    uint8_t binary;

    if (((value & 0x0FU) > 9U) || ((value >> 4) > 9U)) {
        return 0;
    }
    binary = bcd_to_bin(value);
    return (binary >= low && binary <= high) ? 1U : 0U;
}

static uint8_t ds3231_read_regs(uint8_t reg, uint8_t *buf, uint8_t len)
{
    uint8_t i;

    i2c_select(I2C_BUS_DS3231);
    i2c_start();
    if (i2c_write_byte(DS3231_ADDR) || i2c_write_byte(reg)) {
        i2c_stop();
        return 0;
    }
    i2c_start();
    if (i2c_write_byte((uint8_t)(DS3231_ADDR | 0x01U))) {
        i2c_stop();
        return 0;
    }
    for (i = 0; i < len; i++) {
        buf[i] = i2c_read_byte((i + 1U < len) ? 1U : 0U);
    }
    i2c_stop();
    return 1;
}

static uint8_t ds3231_write_regs(uint8_t reg, const uint8_t *buf, uint8_t len)
{
    uint8_t i;

    i2c_select(I2C_BUS_DS3231);
    i2c_start();
    if (i2c_write_byte(DS3231_ADDR) || i2c_write_byte(reg)) {
        i2c_stop();
        return 0;
    }
    for (i = 0; i < len; i++) {
        if (i2c_write_byte(buf[i])) {
            i2c_stop();
            return 0;
        }
    }
    i2c_stop();
    return 1;
}

uint8_t ds3231_read_time(rtc_time_t *t)
{
    uint8_t buf[7];
    uint8_t hour_value;
    uint8_t hour12;
    uint8_t sec;
    uint8_t min;
    uint8_t date;
    uint8_t month;
    uint8_t week;
    uint8_t year;

    if (!ds3231_read_regs(DS3231_REG_SEC, buf, 7)) {
        return 0;
    }
    sec = (uint8_t)(buf[0] & 0x7FU);
    min = (uint8_t)(buf[1] & 0x7FU);
    hour_value = buf[2];
    week = (uint8_t)(buf[3] & 0x07U);
    date = (uint8_t)(buf[4] & 0x3FU);
    month = (uint8_t)(buf[5] & 0x1FU);
    year = buf[6];

    if (!bcd_valid(sec, 0, 59) || !bcd_valid(min, 0, 59) ||
        !bcd_valid(date, 1, 31) || !bcd_valid(month, 1, 12) ||
        !bcd_valid(year, 0, 99) || week > 7U) {
        return 0;
    }

    t->sec = bcd_to_bin(sec);
    t->min = bcd_to_bin(min);
    t->date = bcd_to_bin(date);
    t->month = bcd_to_bin(month);
    t->week = week;
    t->year = bcd_to_bin(year);

    if (hour_value & 0x40U) {             /* 12-hour mode, if another program used it */
        hour12 = (uint8_t)((((hour_value >> 4) & 0x01U) * 10U) + (hour_value & 0x0FU));
        if (hour12 < 1U || hour12 > 12U) {
            return 0;
        }
        t->hour = (uint8_t)((hour12 % 12U) + ((hour_value & 0x20U) ? 12U : 0U));
    } else {
        hour_value &= 0x3FU;
        if (!bcd_valid(hour_value, 0, 23)) {
            return 0;
        }
        t->hour = bcd_to_bin(hour_value);
    }
    return 1;
}

uint8_t ds3231_write_time(const rtc_time_t *t)
{
    uint8_t buf[7];

    buf[0] = (uint8_t)(bin_to_bcd(t->sec) & 0x7FU);
    buf[1] = (uint8_t)(bin_to_bcd(t->min) & 0x7FU);
    buf[2] = (uint8_t)(bin_to_bcd(t->hour) & 0x3FU);   /* force 24-hour mode */
    buf[3] = (uint8_t)(t->week & 0x07U);
    buf[4] = (uint8_t)(bin_to_bcd(t->date) & 0x3FU);
    buf[5] = (uint8_t)(bin_to_bcd(t->month) & 0x1FU);
    buf[6] = bin_to_bcd(t->year);
    return ds3231_write_regs(DS3231_REG_SEC, buf, 7);
}

/*
 * Clear EOSC so the 32.768 kHz oscillator runs on battery.  If the oscillator
 * stop flag (OSF) is set or the time registers are invalid, load the default
 * 2026-01-01 12:00:00 and clear OSF.  Valid battery-held time is preserved.
 */
uint8_t ds3231_init(void)
{
    uint8_t ctrl_status[2];
    uint8_t ctrl;
    uint8_t status;
    rtc_time_t t;

    if (!ds3231_read_regs(DS3231_REG_CONTROL, ctrl_status, 2)) {
        return 0;
    }
    ctrl = ctrl_status[0];
    status = ctrl_status[1];
    if (ctrl & 0x80U) {                   /* EOSC set: oscillator stopped on battery */
        ctrl &= 0x7FU;
        if (!ds3231_write_regs(DS3231_REG_CONTROL, &ctrl, 1)) {
            return 0;
        }
    }

    if ((status & 0x80U) || !ds3231_read_time(&t)) {
        t.sec = 0;
        t.min = DEFAULT_RTC_MIN;
        t.hour = DEFAULT_RTC_HOUR;
        t.date = DEFAULT_RTC_DATE;
        t.month = DEFAULT_RTC_MONTH;
        t.week = 5;
        t.year = DEFAULT_RTC_YEAR;
        if (!ds3231_write_time(&t)) {
            return 0;
        }
        status &= 0x7FU;
        if (!ds3231_write_regs(DS3231_REG_STATUS, &status, 1)) {
            return 0;
        }
    }
    return ds3231_read_time(&t);
}

uint8_t ds3231_sram_read(uint8_t addr)
{
    uint8_t value;

    if (addr > 235U) {
        return 0xFFU;
    }
    if (!ds3231_read_regs((uint8_t)(DS3231_SRAM_BASE + addr), &value, 1)) {
        return 0xFFU;
    }
    return value;
}

void ds3231_sram_write(uint8_t addr, uint8_t value)
{
    if (addr > 235U) {
        return;
    }
    (void)ds3231_write_regs((uint8_t)(DS3231_SRAM_BASE + addr), &value, 1);
}
