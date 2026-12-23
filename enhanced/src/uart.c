#include <reg52.h>
#include "config.h"
#include "ds3231.h"
#include "settings.h"
#include "control.h"
#include "sound.h"
#include "lamp.h"
#include "uart.h"

#define RX_BUF_SIZE                     32U
#define CMD_BUF_SIZE                    18U

static uint8_t xdata rx_buf[RX_BUF_SIZE];
static volatile uint8_t rx_head = 0;
static volatile uint8_t rx_tail = 0;
static char xdata cmd_buf[CMD_BUF_SIZE];
static uint8_t cmd_len = 0;

void uart_init(void)
{
    SCON = 0x50;                         /* UART mode 1, 8-N-1, REN=1 */
    T2CON = 0x34;                        /* RCLK=TCLK=1, TR2=1: Timer2 baud generator */
    RCAP2H = 0xFF;                       /* 65536-36 = 65500 = 0xFFDC */
    RCAP2L = 0xDC;                       /* 11.0592 MHz / (32*36) = 9600 baud, exact */
    TH2 = 0xFF;
    TL2 = 0xDC;
    RI = 0;
    TI = 0;
    ES = 1;
}

static void uart_putc(uint8_t value)
{
    ES = 0;
    SBUF = value;
    while (!TI) {
        ;
    }
    TI = 0;
    ES = 1;
}

static void uart_puts(const char *s)
{
    while (*s != 0) {
        uart_putc((uint8_t)*s++);
    }
}

static void uart_put_u2(uint8_t value)
{
    uart_putc((uint8_t)('0' + value / 10U));
    uart_putc((uint8_t)('0' + value % 10U));
}

static void uart_put_u3(uint8_t value)
{
    uart_putc((uint8_t)('0' + (value / 100U)));
    uart_putc((uint8_t)('0' + ((value / 10U) % 10U)));
    uart_putc((uint8_t)('0' + (value % 10U)));
}

static uint8_t digit_value(char ch)
{
    if (ch >= '0' && ch <= '9') {
        return (uint8_t)(ch - '0');
    }
    return 0xFFU;
}

static uint8_t parse2(const char *p, uint8_t *value)
{
    uint8_t d0;
    uint8_t d1;

    d0 = digit_value(p[0]);
    d1 = digit_value(p[1]);
    if (d0 > 9U || d1 > 9U) {
        return 0;
    }
    *value = (uint8_t)(d0 * 10U + d1);
    return 1;
}

static void print_status(void)
{
    uart_puts("TIME=");
    if (g_rtc_ok) {
        uart_put_u2(g_now.hour);
        uart_putc(':');
        uart_put_u2(g_now.min);
        uart_putc(':');
        uart_put_u2(g_now.sec);
    } else {
        uart_puts("--:--:--");
    }
    uart_puts(" ON=");
    uart_put_u2(g_settings.on_hour);
    uart_put_u2(g_settings.on_min);
    uart_puts(" OFF=");
    uart_put_u2(g_settings.off_hour);
    uart_put_u2(g_settings.off_min);
    uart_puts(" TH=");
    uart_put_u2((uint8_t)(g_settings.threshold / 10U));
    uart_putc((uint8_t)('0' + g_settings.threshold % 10U));
    uart_puts(" RTC=");
    uart_puts(g_rtc_ok ? "DS3231" : "NONE");
    uart_puts(" SND=");
    uart_put_u3(sound_get_level());
    uart_puts(" RAW=");
    uart_putc(sound_get_raw() ? '1' : '0');
    uart_puts(" ACT=");
    uart_putc(sound_get_active_level() ? '1' : '0');
    uart_puts(" ETH=");
    uart_put_u2(sound_get_threshold());
    uart_puts(" PWM=");
    uart_put_u2(lamp_get_duty());
    uart_puts("\r\n");
}

/*
 * Text commands (9600 8N1, one line each, CR or LF terminated):
 *   T180527   set RTC time 18:05:27
 *   N1800     set ON time 18:00
 *   F0600     set OFF time 06:00
 *   L100      set light threshold 100 lx (10..500)
 *   S         print status
 *   A0 / A1   test sound active-low / active-high polarity (not saved)
 *   H or ?    print command summary
 */
static void process_line(void)
{
    uint8_t h;
    uint8_t m;
    uint8_t s;
    uint8_t i;
    uint8_t d;
    uint8_t valid;
    uint16_t threshold;
    rtc_time_t t;

    cmd_buf[cmd_len] = 0;

    switch (cmd_buf[0]) {
    case 'T':
        if (cmd_len == 7U && g_rtc_ok &&
            parse2(&cmd_buf[1], &h) && parse2(&cmd_buf[3], &m) && parse2(&cmd_buf[5], &s) &&
            h < 24U && m < 60U && s < 60U && ds3231_read_time(&t)) {
            t.hour = h;
            t.min = m;
            t.sec = s;
            (void)ds3231_write_time(&t);
            if (ds3231_read_time(&g_now)) {
                g_rtc_ok = 1;
                control_refresh_schedule();
                uart_puts("OK\r\n");
                return;
            }
            g_rtc_ok = 0;
        }
        break;

    case 'N':
    case 'F':
        if (cmd_len == 5U && parse2(&cmd_buf[1], &h) && parse2(&cmd_buf[3], &m) &&
            h < 24U && m < 60U) {
            if (cmd_buf[0] == 'N') {
                g_settings.on_hour = h;
                g_settings.on_min = m;
            } else {
                g_settings.off_hour = h;
                g_settings.off_min = m;
            }
            settings_save();
            control_refresh_schedule();
            uart_puts("OK\r\n");
            return;
        }
        break;

    case 'L':
        if (cmd_len >= 3U && cmd_len <= 5U) {
            threshold = 0;
            valid = 1;
            for (i = 1U; i < cmd_len; i++) {
                d = digit_value(cmd_buf[i]);
                if (d > 9U) {
                    valid = 0;
                    break;
                }
                threshold = (uint16_t)(threshold * 10U + d);
            }
            if (valid && threshold >= LIGHT_THRESHOLD_MIN && threshold <= LIGHT_THRESHOLD_MAX) {
                g_settings.threshold = threshold;
                settings_save();
                control_refresh_schedule();
                uart_puts("OK\r\n");
                return;
            }
        }
        break;

    case 'S':
        if (cmd_len == 1U) {
            print_status();
            return;
        }
        break;

    case 'A':
        if (cmd_len == 2U && (cmd_buf[1] == '0' || cmd_buf[1] == '1')) {
            sound_set_active_level((cmd_buf[1] == '1') ? 1U : 0U);
            uart_puts("OK\r\n");
            return;
        }
        break;

    case 'H':
    case '?':
        if (cmd_len == 1U) {
            uart_puts("CMD: T180527 N1800 F0600 L100 S A0/A1\r\n");
            return;
        }
        break;

    default:
        break;
    }
    uart_puts("ERR\r\n");
}

void uart_poll(void)
{
    uint8_t c;

    while (rx_tail != rx_head) {
        c = rx_buf[rx_tail];
        rx_tail = (uint8_t)((rx_tail + 1U) & (RX_BUF_SIZE - 1U));

        if (c == '\r' || c == '\n') {
            if (cmd_len > 0U) {
                process_line();
                cmd_len = 0;
            }
        } else if (cmd_len < (CMD_BUF_SIZE - 1U)) {
            cmd_buf[cmd_len++] = (char)c;
        } else {
            cmd_len = 0;                 /* overly long line: discard until newline */
        }
    }
}

/* Serial receive ISR: buffering here keeps bytes safe during OLED/I2C writes. */
void uart_isr(void) interrupt 4
{
    uint8_t next;

    if (RI) {
        RI = 0;
        next = (uint8_t)((rx_head + 1U) & (RX_BUF_SIZE - 1U));
        if (next != rx_tail) {
            rx_buf[rx_head] = SBUF;
            rx_head = next;
        }
    }
}
