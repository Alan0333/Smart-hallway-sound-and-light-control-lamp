#ifndef CONFIG_H
#define CONFIG_H

/*
 * Stairwell sound-and-light controller
 * Target: STC89C52RC (AT89C52-compatible core), 11.0592 MHz, 5 V
 * Actual hardware: DS3231 (I2C), BH1750 (I2C + ADDR), 3-wire sound OUT,
 *                  on-board LEDs D1/D2/D3 on P3.5/P3.6/P3.7, OLED on P1.0/P1.1.
 *
 * All project-specific settings are collected here.  The Keil project uses
 * the AT89C52 device profile because STC's device database is not part of
 * the stock Keil installation; the generated HEX is loaded with STC-ISP.
 */

typedef unsigned char uint8_t;
typedef unsigned int uint16_t;       /* 16 bit on C51 */
typedef unsigned long uint32_t;      /* 32 bit on C51 */
typedef signed char int8_t;
typedef signed int int16_t;

/* Timer 0: mode 1, approx 1 ms tick.  At 11.0592 MHz the reload is 0xFC66
 * (64614 = 65536 - 922), so one tick is 922 * 12 / 11059200 = 1.000434 ms.
 * 3 s is 3.0013 s (0.043 % long), while Timer2 gives exactly 9600 baud. */
#define FOSC_HZ                         11059200UL
#define T0_RELOAD                       ((uint16_t)(65536UL - (FOSC_HZ + 6000UL) / 12000UL))

/* Lighting control */
#define OFF_DELAY_TICKS                 30U     /* 30 x 100 ms = 3 s */
#define LIGHT_DEFAULT_THRESHOLD         100U    /* lux */
#define LIGHT_HYSTERESIS_LUX            10U     /* dark -> bright at threshold + 10 lx */
#define LIGHT_THRESHOLD_MIN             10U
#define LIGHT_THRESHOLD_MAX             500U
#define LIGHT_THRESHOLD_STEP            10U
/* Exponential light filter: each new BH1750 sample moves 1/4 of the way
 * towards the raw value.  This smooths flicker/noise without an array. */
#define LIGHT_FILTER_SHIFT              2U

/* Night PWM dimming on D1/D2/D3.  Timer0 is a 1 ms tick and the PWM period
 * is 10 ticks = 100 Hz.  Full duty is 10/10; night duty is 3/10 (30 %). */
#define NIGHT_START_HOUR                23U
#define NIGHT_END_HOUR                  6U
#define LAMP_PWM_STEPS                  10U
#define LAMP_DUTY_DAY                   10U
#define LAMP_DUTY_NIGHT                 3U
/* On-board LEDs of the STC12/STC89 V1.0 board: D1=P3.5, D2=P3.6, D3=P3.7,
 * active low (0 = on).  Set to 1 only if your board is wired active-high. */
#define LED_ON_LEVEL                    0U

/* 0 = final build: only allow sound/light control inside the ON-OFF window.
 * 1 = demo build: ignore the schedule completely (SCH:IGNORED on OLED).
 * The demo Keil project defines this as 1; the normal project leaves it 0. */
#ifndef IGNORE_SCHEDULE_WINDOW
#define IGNORE_SCHEDULE_WINDOW          0U
#endif

/* Sound input: set to 0 for the common active-low DO modules, 1 for active-high. */
#define SOUND_ACTIVE_LEVEL              0U
/* Sound display/detection uses a 100 ms window, not a latched score.
 * level = active samples in the window * 80 / window length (0..80).
 * Assert at 60/80 (>=75 % active in the window); release immediately when
 * the next window is below 60.  No low release threshold (no hysteresis):
 * once SND drops below 60 the 3 s countdown must start decreasing.
 * The window is updated every 100 ms, so the display never latches at zero. */
#define SOUND_WINDOW_MS                 100U
#define SOUND_SCORE_MAX                 80U
#define SOUND_ASSERT_SCORE              60U
/* Adaptive threshold: start with 10 quiet windows (~1 s), then require
 * noise_floor + margin (never below 60; capped at 78). */
#define SOUND_ADAPT_MARGIN              20U
#define SOUND_ADAPT_CAL_WINDOWS         10U
#define SOUND_THRESHOLD_MAX             78U

/* Defaults used when DS3231 SRAM has no valid settings or RTC has no valid time. */
#define DEFAULT_ON_HOUR                 18U
#define DEFAULT_ON_MIN                  0U
#define DEFAULT_OFF_HOUR                6U
#define DEFAULT_OFF_MIN                 0U
#define DEFAULT_RTC_YEAR                26U     /* 2026 */
#define DEFAULT_RTC_MONTH               12U     /* calibrated initial value: 2026-12-23 14:26:00 */
#define DEFAULT_RTC_DATE                23U
#define DEFAULT_RTC_HOUR                14U
#define DEFAULT_RTC_MIN                 26U

/* Separate software-I2C buses:
 *   OLED   : SCL=P1.0, SDA=P1.1
 *   BH1750 : SCL=P1.3, SDA=P1.4, ADDR=GND (address 0x23)
 *   DS3231 : SCL=P2.1, SDA=P2.0   (address 0x68)
 * Sound OUT=P3.2 (digital, active low); LEDs D1/D2/D3=P3.5/P3.6/P3.7;
 * UART P3.0/P3.1 is used for STC-ISP download and 9600 8N1 settings. */
#define BH1750_ADDR                     0x46U   /* 7-bit 0x23, write address */
#define OLED_ADDR                       0x78U   /* 7-bit 0x3C, write address */
#define OLED_COL_OFFSET                 0U      /* 2 for SH1106 / 1.3 inch modules */
#define DS3231_ADDR                     0xD0U   /* 7-bit 0x68, write address */
#define DS3231_SRAM_BASE                0x14U   /* first SRAM register */

#endif
