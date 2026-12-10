/*
 * app_msgs.h – The messages that travel on each queue and mailbox.
 *
 * Which queue carries which type is in docs/05-architecture.md ("Queues and
 * mailboxes"). The queues themselves are created in app_queues.c.
 */
#pragma once

#include <stdint.h>
#include "plant_types.h"
#include "settings.h"

/* mood_mbox: ctrl → display, and the body of each telemetry message. */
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

/* telemetry_q: ctrl → mqtt_pub. Telemetry and events share one queue, so both
 * are held while offline (H7). */
typedef enum {
    OUT_TELEMETRY,
    OUT_EVENT,
} out_type_t;

typedef struct {
    out_type_t type;
    uint32_t   t_ms;   /* time since boot when the message was made */
    union {
        telemetry_t telemetry;
        event_t     event;
    };
} out_msg_t;

/* settings_q: cmd → ctrl, one changed setting. */
typedef struct {
    setting_id_t id;
    int32_t      value;
} setting_msg_t;

/* ctrl_timing_mbox: ctrl → stats (RT7, T1). */
typedef struct {
    uint32_t worst_period_us;
    uint32_t worst_exec_us;
    uint32_t misses;
} ctrl_timing_t;

/* display_timing_mbox: display → stats (T2). */
typedef struct {
    uint32_t worst_redraw_us;
} display_timing_t;
