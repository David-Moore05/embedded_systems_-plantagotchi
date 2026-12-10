/*
 * waterer.h – The auto-waterer's state machine (W1, W2).
 *
 * Idle → Watering below the on threshold; Watering → Idle at the off
 * threshold; Watering → Lockout after the timeout; Lockout → Idle after the
 * lockout time. Time comes in as an argument, so this stays plain C.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "plant_types.h"
#include "settings.h"

/* What waterer_step remembers between calls. */
typedef struct {
    pump_state_t state;
    int64_t      since_us;   /* when the current state started */
} waterer_t;

/* Starts the waterer in Idle. */
void waterer_init(waterer_t *w);

/* Moves the state machine on by one control cycle and returns the new state. */
pump_state_t waterer_step(waterer_t *w, uint8_t moisture, int64_t now_us, const settings_t *cfg);

/* True while the pump LED should be on. */
bool waterer_pump_on(const waterer_t *w);
