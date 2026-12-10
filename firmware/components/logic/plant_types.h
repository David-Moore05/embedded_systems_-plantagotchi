/*
 * plant_types.h – The types that describe the plant, shared by every layer.
 *
 * A reading from the sensors, the mood worked out from it, the reason when
 * the plant is Sad, the waterer's state, and the telemetry and event messages
 * built from them. Plain C, no FreeRTOS or ESP-IDF.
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

/* Everything known about the plant after one control cycle. ctrl sends it to
 * display on mood_mbox, and it is the body of each telemetry message. */
typedef struct {
    reading_t    reading;
    mood_t       mood;
    reason_t     reason;
    pump_state_t pump;
} plant_state_t;

/* One telemetry message (H2). */
typedef struct {
    plant_state_t plant;
    uint32_t      misses;
} telemetry_t;

/* What an event is about (H3). */
typedef enum {
    EVENT_BOOT,
    EVENT_MOOD,
    EVENT_PUMP,
} event_type_t;

/* One event (H3). Only the part that matches type is filled in. */
typedef struct {
    event_type_t type;
    union {
        struct { int32_t reset_reason; } boot;
        struct { mood_t from, to; reason_t reason; } mood;
        struct { pump_state_t from, to; uint8_t moisture_pct; } pump;
    };
} event_t;
