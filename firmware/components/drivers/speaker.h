/*
 * speaker.h – The speaker, driven by an LEDC square wave through a 2N3904 (IO7).
 *
 * GPIO 23 drives the transistor's base through 1 kΩ; the speaker sits between
 * 5 V and the collector. A tone is a 50 % duty square wave at its frequency.
 * speaker_tone() returns at once and the tone stops by itself, so the
 * calling task never waits for a sound to finish.
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"

/* Sets up the LEDC timer and channel on gpio, silent. */
esp_err_t speaker_init(int gpio);

/* Plays freq_hz for duration_ms, then goes silent. Replaces any tone
 * already playing. */
esp_err_t speaker_tone(uint32_t freq_hz, uint32_t duration_ms);

/* Stops any tone now. The pin stays low, so no current flows through the
 * speaker while it is silent. */
void speaker_off(void);
