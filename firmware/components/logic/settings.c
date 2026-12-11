/*
 * settings.c – The settings the host can change by command (PB4).
 *
 * One table holds every setting's name, starting value and valid range, so
 * adding a setting means one new enum value in settings.h and one row here.
 * Starting values are from docs/04-requirements.md (W1, W2) and the plan's
 * period command. Plain C, no FreeRTOS or ESP-IDF.
 */
#include <stdio.h>
#include <string.h>
#include "settings.h"

typedef struct {
    const char *name;
    int32_t     start;   /* value after settings_defaults() */
    int32_t     min;
    int32_t     max;
} setting_info_t;

static const setting_info_t TABLE[SET_COUNT] = {
    /*                          name              start  min    max */
    [SET_PERIOD_MS]        = { "period",          1000,  500,   60000 },
    [SET_WATER_ON]         = { "water_on",        30,    0,     100 },
    [SET_WATER_OFF]        = { "water_off",       45,    0,     100 },
    [SET_WATER_TIMEOUT_MS] = { "water_timeout",   5000,  1000,  60000 },
    [SET_WATER_LOCKOUT_MS] = { "water_lockout",   60000, 1000,  600000 },
};

#define ERR_RANGE    "%s must be %ld to %ld"
#define ERR_ON_OFF   "water_on must be below water_off"

void settings_defaults(settings_t *s)
{
    for (int i = 0; i < SET_COUNT; i++) {
        s->value[i] = TABLE[i].start;
    }
}

bool settings_find(const char *name, setting_id_t *id)
{
    for (int i = 0; i < SET_COUNT; i++) {
        if (strcmp(name, TABLE[i].name) == 0) {
            *id = (setting_id_t)i;
            return true;
        }
    }
    return false;
}

const char *settings_name(setting_id_t id)
{
    return TABLE[id].name;
}

bool settings_set(settings_t *s, setting_id_t id, int32_t value, char *err, size_t err_len)
{
    const setting_info_t *info = &TABLE[id];
    if (value < info->min || value > info->max) {
        snprintf(err, err_len, ERR_RANGE, info->name, (long)info->min, (long)info->max);
        return false;
    }

    /* Watering must stop above where it starts, or the pump would chatter (W1). */
    int32_t on  = (id == SET_WATER_ON)  ? value : s->value[SET_WATER_ON];
    int32_t off = (id == SET_WATER_OFF) ? value : s->value[SET_WATER_OFF];
    if (on >= off) {
        snprintf(err, err_len, ERR_ON_OFF);
        return false;
    }

    s->value[id] = value;
    return true;
}
