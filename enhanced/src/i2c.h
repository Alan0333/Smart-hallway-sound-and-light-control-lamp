#ifndef I2C_H
#define I2C_H

#include "config.h"

#define I2C_BUS_OLED                    0U
#define I2C_BUS_BH1750                  1U
#define I2C_BUS_DS3231                  2U

void i2c_select(uint8_t bus);
void i2c_recover(void);
void i2c_start(void);
void i2c_stop(void);
uint8_t i2c_write_byte(uint8_t value);
uint8_t i2c_read_byte(uint8_t send_ack);

#endif
