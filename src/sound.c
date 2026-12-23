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

void sound_init(void)
{
    SOUND_PIN = 1;                       /* quasi-bidirectional input */
    level = 0;
    window_samples = 0;
    window_active = 0;
    sound_present = 0;
    active_level = SOUND_ACTIVE_LEVEL;
}

/* Live 0..80 sound-activity value from the digital OUT of the sound module.
 * It is the fraction of active 1 ms samples in the last 100 ms window,
 * scaled to 0..80.  It is NOT a calibrated dB/SPL measurement.
 * There is intentionally no sticky/steady-block state: a person speaking
 * close to the microphone produces a continuous active level, and a latched
 * block would leave SND at zero indefinitely. */
uint8_t sound_get_level(void)
{
    return level;
}

uint8_t sound_get_raw(void)
{
    return SOUND_PIN ? 1U : 0U;
}

uint8_t sound_get_active_level(void)
{
    return active_level;
}

/* Runtime test helper for serial command A0/A1.  The response is not
 * persisted; once the correct polarity is known, change SOUND_ACTIVE_LEVEL
 * in config.h (or tell the author) so it is the power-on default. */
void sound_set_active_level(uint8_t level_in)
{
    active_level = (level_in != 0U) ? 1U : 0U;
    level = 0;
    window_samples = 0;
    window_active = 0;
    sound_present = 0;
}

/*
 * Called exactly once per Timer0 tick (~1.000434 ms at 11.0592 MHz).
 *
 * Active means the digital OUT equals SOUND_ACTIVE_LEVEL (default 0/low:
 * the usual module gives a high level when quiet and pulses low on sound).
 * A new 100 ms window starts immediately after the previous one completes.
 * sound_present is asserted when the window has at least 60/80 activity and
 * released immediately when the next window is below 60/80.  There is no
 * low release threshold: SND < 60 must stop reloading the 3 s countdown.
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

        sound_present = (level >= SOUND_ASSERT_SCORE) ? 1U : 0U;

        window_samples = 0;
        window_active = 0;
    }
}
