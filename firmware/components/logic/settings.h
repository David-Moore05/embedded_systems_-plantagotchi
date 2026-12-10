/*
 * settings.h – The settings that can be changed by command (PB4): the
 * telemetry period and the waterer. The mood thresholds are fixed, in mood.c.
 *
 * One ID per setting, and settings_t holding a value for each. Their names,
 * defaults and valid ranges go in one table in settings.c.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Each setting's starting value (from docs/04-requirements.md) is in brackets. */
typedef enum {
    SET_PERIOD_MS,          /* telemetry period (1000) */

    /* Waterer (W1, W2) */
    SET_WATER_ON,           /* start watering below this moisture % (30) */
    SET_WATER_OFF,          /* stop watering at this moisture % (45) */
    SET_WATER_TIMEOUT_MS,   /* longest a watering can last (5000) */
    SET_WATER_LOCKOUT_MS,   /* rest after a timeout (60000) */

    SET_COUNT,              /* number of settings, not a setting */
} setting_id_t;

/* The current value of every setting, indexed by setting_id_t. */
typedef struct {
    int32_t value[SET_COUNT];
} settings_t;

/* Fills s with every setting's starting value. */
void settings_defaults(settings_t *s);

/* Sets the setting called name (e.g. "water_on") to value. Returns false, with
 * the reason in err, if the name is unknown or the value is out of range. */
bool settings_set(settings_t *s, const char *name, int32_t value, char *err, size_t err_len);
