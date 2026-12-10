/*
 * plant_types.h – The types that describe the plant, shared by every layer.
 *
 * A reading from the sensors, the mood worked out from it, the reason when
 * the plant is Sad, and the waterer's state. Plain C, no FreeRTOS or ESP-IDF.
 */
#pragma once

#include <stdint.h>

/* One set of sensor readings (IO1, IO2). */
typedef struct {
    uint8_t moisture_pct;  /* 0–100 */
    uint8_t light_pct;     /* 0–100 */
    float   temp_c;
} reading_t;

/* The plant's mood (PB1). */
typedef enum {
    MOOD_HAPPY,
    MOOD_OKAY,
    MOOD_SAD,
    MOOD_DEAD,
} mood_t;

/* Why the plant is Sad, most urgent first (PB3). REASON_NONE when not Sad. */
typedef enum {
    REASON_NONE,
    REASON_THIRSTY,
    REASON_SOGGY,
    REASON_HOT,
    REASON_COLD,
    REASON_DARK,
    REASON_BRIGHT,
} reason_t;

/* The waterer's state (W1, W2). */
typedef enum {
    PUMP_IDLE,
    PUMP_WATERING,
    PUMP_LOCKOUT,
} pump_state_t;
