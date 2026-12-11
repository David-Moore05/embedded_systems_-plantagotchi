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

/* Starting values and valid ranges are in the table in settings.c. */
typedef enum {
    SET_PERIOD_MS,          /* telemetry period */

    /* Waterer (W1, W2) */
    SET_WATER_ON,           /* start watering below this moisture % */
    SET_WATER_OFF,          /* stop watering at this moisture % */
    SET_WATER_TIMEOUT_MS,   /* longest a watering can last */
    SET_WATER_LOCKOUT_MS,   /* rest after a timeout */

    SET_COUNT,              /* number of settings, not a setting */
} setting_id_t;

/* The current value of every setting, indexed by setting_id_t. */
typedef struct {
    int32_t value[SET_COUNT];
} settings_t;

/* Fills s with every setting's starting value. */
void settings_defaults(settings_t *s);

/* Finds the setting called name (e.g. "water_on"). False if there isn't one. */
bool settings_find(const char *name, setting_id_t *id);

/* The name of a setting, as used in commands and the status reply. */
const char *settings_name(setting_id_t id);

/* Sets one setting to value. Returns false, with the reason in err, if the
 * value is out of range or would put water_on at or above water_off. */
bool settings_set(settings_t *s, setting_id_t id, int32_t value, char *err, size_t err_len);
