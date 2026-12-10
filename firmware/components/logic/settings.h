/*
 * settings.h – The settings that can be changed by command (PB4).
 *
 * One ID per setting. Their names, defaults and valid ranges go in one table
 * in settings.c, written in the Settings area.
 */
#pragma once

/* How far a reading must move back past a mood threshold before the mood
 * changes back, so the face doesn't flicker at a boundary (PB2). Fixed, not
 * a setting. */
#define MOOD_HYSTERESIS 3

/* Each setting's starting value (from docs/04-requirements.md) is in brackets. */
typedef enum {
    SET_PERIOD_MS,          /* telemetry period (1000) */

    /* Waterer (W1, W2) */
    SET_WATER_ON,           /* start watering below this moisture % (30) */
    SET_WATER_OFF,          /* stop watering at this moisture % (45) */
    SET_WATER_TIMEOUT_MS,   /* longest a watering can last (5000) */
    SET_WATER_LOCKOUT_MS,   /* rest after a timeout (60000) */

    /* Dead (PB1) */
    SET_DEAD_M,             /* moisture below (10) */
    SET_DEAD_T_LOW,         /* temperature below (5) */
    SET_DEAD_T_HIGH,        /* temperature at or above (35) */

    /* Sad (PB1) */
    SET_THIRSTY_M,          /* moisture below (25) */
    SET_SOGGY_M,            /* moisture above (80) */
    SET_DARK_L,             /* light below (15) */
    SET_BRIGHT_L,           /* light above (90) */
    SET_COLD_T,             /* temperature below (12) */
    SET_HOT_T,              /* temperature above (30) */

    /* Happy bands; between these and the Sad limits the plant is Okay (PB1) */
    SET_HAPPY_M_LOW,        /* (40) */
    SET_HAPPY_M_HIGH,       /* (70) */
    SET_HAPPY_L_LOW,        /* (30); the top of the band is SET_BRIGHT_L */
    SET_HAPPY_T_LOW,        /* (16) */
    SET_HAPPY_T_HIGH,       /* (26) */

    SET_COUNT,              /* number of settings, not a setting */
} setting_id_t;
