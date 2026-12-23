#include "config.h"
#include "i2c.h"
#include "oled.h"
#include "oled_font.h"

uint8_t g_oled_ok = 0;

static uint8_t oled_command(uint8_t command)
{
    i2c_select(I2C_BUS_OLED);
    i2c_start();
    if (i2c_write_byte(OLED_ADDR)) {
        i2c_stop();
        return 0;
    }
    if (i2c_write_byte(0x00U)) {         /* Co=0, D/C#=0: command stream */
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

static uint8_t oled_set_position(uint8_t page, uint8_t column)
{
    uint8_t col;

    if (page > 7U) {
        return 0;
    }
    i2c_select(I2C_BUS_OLED);
    col = (uint8_t)(column + OLED_COL_OFFSET);
    i2c_start();
    if (i2c_write_byte(OLED_ADDR) ||
        i2c_write_byte(0x00U) ||
        i2c_write_byte((uint8_t)(0xB0U | page)) ||
        i2c_write_byte((uint8_t)(col & 0x0FU)) ||
        i2c_write_byte((uint8_t)(0x10U | ((col >> 4) & 0x0FU)))) {
        i2c_stop();
        return 0;
    }
    i2c_stop();
    return 1;
}

static uint8_t oled_clear(void)
{
    uint8_t page;
    uint8_t i;

    i2c_select(I2C_BUS_OLED);
    for (page = 0; page < 8U; page++) {
        if (!oled_set_position(page, 0)) {
            return 0;
        }
        i2c_start();
        if (i2c_write_byte(OLED_ADDR) || i2c_write_byte(0x40U)) {
            i2c_stop();
            return 0;
        }
        for (i = 0; i < 128U; i++) {
            if (i2c_write_byte(0x00U)) {
                i2c_stop();
                return 0;
            }
        }
        i2c_stop();
    }
    return 1;
}

#define OLED_CMD(x) do { if (!oled_command((x))) { g_oled_ok = 0; return 0; } } while (0)

/* SSD1306 128x64, I2C, page-addressing mode. */
uint8_t oled_init(void)
{
    g_oled_ok = 0;
    OLED_CMD(0xAE);                       /* display off */
    OLED_CMD(0xD5); OLED_CMD(0x80);       /* clock divide */
    OLED_CMD(0xA8); OLED_CMD(0x3F);       /* multiplex 64 */
    OLED_CMD(0xD3); OLED_CMD(0x00);       /* display offset */
    OLED_CMD(0x40);                       /* start line 0 */
    OLED_CMD(0x8D); OLED_CMD(0x14);       /* charge pump on */
    OLED_CMD(0x20); OLED_CMD(0x00);       /* page addressing */
    OLED_CMD(0xA1);                       /* segment remap */
    OLED_CMD(0xC8);                       /* COM scan reversed */
    OLED_CMD(0xDA); OLED_CMD(0x12);       /* COM pins */
    OLED_CMD(0x81); OLED_CMD(0xCF);       /* contrast */
    OLED_CMD(0xD9); OLED_CMD(0xF1);       /* pre-charge */
    OLED_CMD(0xDB); OLED_CMD(0x40);       /* VCOMH */
    OLED_CMD(0xA4);                       /* resume RAM display */
    OLED_CMD(0xA6);                       /* normal (not inverted) */
    OLED_CMD(0x2E);                       /* scrolling off */
    OLED_CMD(0xAF);                       /* display on */

    if (!oled_clear()) {
        return 0;
    }
    g_oled_ok = 1;
    return 1;
}

#undef OLED_CMD

/*
 * Draw exactly 16 characters on one 8-pixel page.  Every one of the 128
 * columns is overwritten, so changing text does not require a clear and does
 * not visibly flicker.  inverse != 0 draws white text on a filled bar.
 */
uint8_t oled_draw_line(uint8_t page, const char *text, uint8_t inverse)
{
    uint8_t i;
    uint8_t j;
    uint8_t ch;
    uint8_t pixel;

    i2c_select(I2C_BUS_OLED);
    if (!oled_set_position(page, 0)) {
        return 0;
    }
    i2c_start();
    if (i2c_write_byte(OLED_ADDR) || i2c_write_byte(0x40U)) {
        i2c_stop();
        return 0;
    }

    for (i = 0; i < 16U; i++) {
        ch = (uint8_t)text[i];
        if (ch == 0U) {
            ch = ' ';
        }
        if (ch >= 'a' && ch <= 'z') {
            ch = (uint8_t)(ch - 32U);
        }
        if (ch < 0x20U || ch > 0x5AU) {
            ch = ' ';
        }
        for (j = 0; j < 8U; j++) {
            pixel = OLED_FONT[ch - 0x20U][j];
            if (inverse) {
                pixel = (uint8_t)~pixel;
            }
            if (i2c_write_byte(pixel)) {
                i2c_stop();
                return 0;
            }
        }
    }
    i2c_stop();
    return 1;
}
