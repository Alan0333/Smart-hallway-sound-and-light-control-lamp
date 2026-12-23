#include <reg52.h>
#include "config.h"
#include "sound.h"

sbit SOUND_PIN = P3 ^ 2;

volatile uint8_t sound_present = 0;

/* Last completed 100 ms window, scaled to 0..80 for the OLED. */
static volatile uint8_t level = 0;
static uint16_t window_samples = 0;
static uint16_t window_active = 0;
static volatile uint8_t active_level = SOUND_ACTIVE_LEVEL;

/* Adaptive gate: the first 10 windows (~1 s) measure ambient noise without
 * asserting sound_present.  Afterwards threshold = noise_floor + margin,
 * clamped to [SOUND_ASSERT_SCORE, SOUND_THRESHOLD_MAX].  While no sound is
 * present the floor follows quiet-room changes slowly; it falls faster than
 * it rises, so a short cough does not permanently desensitise the input. */
static uint8_t noise_floor = 0;
static volatile uint8_t threshold = SOUND_ASSERT_SCORE;
static uint8_t cal_windows = SOUND_ADAPT_CAL_WINDOWS;

void sound_init(void)
{
    SOUND_PIN = 1;                       /* quasi-bidirectional input */
    level = 0;
    window_samples = 0;
    window_active = 0;
    sound_present = 0;
    active_level = SOUND_ACTIVE_LEVEL;
    noise_floor = 0;
    threshold = SOUND_ASSERT_SCORE;
    cal_windows = SOUND_ADAPT_CAL_WINDOWS;
}

uint8_t sound_get_level(void)
{
    return level;
}

uint8_t sound_get_threshold(void)
{
    return threshold;
}

uint8_t sound_get_raw(void)
{
    return SOUND_PIN ? 1U : 0U;
}

uint8_t sound_get_active_level(void)
{
    return active_level;
}

/* Runtime test helper for serial command A0/A1.  It restarts the short
 * ambient-noise calibration and is not persisted. */
void sound_set_active_level(uint8_t level_in)
{
    active_level = (level_in != 0U) ? 1U : 0U;
    level = 0;
    window_samples = 0;
    window_active = 0;
    sound_present = 0;
    noise_floor = 0;
    threshold = SOUND_ASSERT_SCORE;
    cal_windows = SOUND_ADAPT_CAL_WINDOWS;
}

static uint8_t clamp_threshold(uint8_t candidate)
{
    if (candidate < SOUND_ASSERT_SCORE) {
        return SOUND_ASSERT_SCORE;
    }
    if (candidate > SOUND_THRESHOLD_MAX) {
        return SOUND_THRESHOLD_MAX;
    }
    return candidate;
}

/*
 * Called exactly once per Timer0 tick (~1.000434 ms at 11.0592 MHz).
 * Active means digital OUT equals the configured active level (default 0).
 * Every 100 ticks a new window value is computed:
 *   level = active samples * 80 / 100.
 * Before calibration completes sound_present is forced to zero.  After that
 * it is simply (level >= adaptive threshold); below threshold it releases in
 * the next window (no low-threshold hysteresis, no sticky block).
 */
void sound_tick_1ms(void)
{
    uint8_t active;
    uint16_t scaled;

    active = ((SOUND_PIN ? 1U : 0U) == active_level) ? 1U : 0U;

    window_samples++;
    if (active) {
        window_active++;
    }

    if (window_samples >= SOUND_WINDOW_MS) {
        scaled = (uint16_t)((window_active * SOUND_SCORE_MAX) / SOUND_WINDOW_MS);
        level = (uint8_t)scaled;

        if (cal_windows > 0U) {
            noise_floor = (uint8_t)(((uint16_t)noise_floor + level + 1U) >> 1);
            cal_windows--;
            sound_present = 0;
            if (cal_windows == 0U) {
                threshold = clamp_threshold((uint8_t)(noise_floor + SOUND_ADAPT_MARGIN));
            }
        } else {
            if (!sound_present) {
                if (level < noise_floor) {
                    noise_floor = (uint8_t)(noise_floor -
                        ((noise_floor - level + 3U) >> 2));
                } else if (level < threshold) {
                    noise_floor = (uint8_t)(noise_floor +
                        ((level - noise_floor + 7U) >> 3));
                }
                threshold = clamp_threshold((uint8_t)(noise_floor + SOUND_ADAPT_MARGIN));
            }
            sound_present = (level >= threshold) ? 1U : 0U;
        }

        window_samples = 0;
        window_active = 0;
    }
}
