/*
 * mood.h – Works out the plant's mood from a reading (PB1–PB3).
 *
 * The rules are checked from Dead to Happy and the first match wins. The
 * thresholds are fixed constants in mood.c, not settings. The state remembers the current mood so a reading must move past a threshold
 * by the hysteresis margin before the mood changes back (PB2).
 */
#pragma once

#include "plant_types.h"

/* What mood_update remembers between calls. */
typedef struct {
    mood_t   mood;
    reason_t reason;
} mood_state_t;

/* Starts the plant as Happy with no reason. */
void mood_init(mood_state_t *s);

/* Returns the mood for reading r, and the Sad reason in *reason
 * (REASON_NONE when not Sad). */
mood_t mood_update(mood_state_t *s, const reading_t *r, reason_t *reason);
