/*
 * waterer.c – The auto-waterer's state machine (W1, W2).
 *
 * Used by the ctrl task, which calls waterer_step() once every control cycle
 * and drives the pump LED from waterer_pump_on().
 *
 *   Idle     → Watering  when moisture drops below water_on
 *   Watering → Idle      when moisture reaches water_off
 *   Watering → Lockout   when watering has lasted water_timeout
 *   Lockout  → Idle      when the lockout has lasted water_lockout
 *
 * The gap between water_on and water_off stops the pump flicking on and off
 * when the reading wobbles. Time comes in as an argument, so this file stays
 * plain C with no FreeRTOS or ESP-IDF, and can be tested on a computer.
 */
#include "waterer.h"

#define US_PER_MS 1000

static int64_t ms_to_us(int32_t ms)
{
    return (int64_t)ms * US_PER_MS;
}

/* Moves to a new state and remembers when it started. */
static void enter(waterer_t *w, pump_state_t state, int64_t now_us)
{
    w->state = state;
    w->since_us = now_us;
}

static void step_idle(waterer_t *w, uint8_t moisture, int64_t now_us, const settings_t *cfg)
{
    if (moisture < cfg->value[SET_WATER_ON]) {
        enter(w, PUMP_WATERING, now_us);
    }
}

static void step_watering(waterer_t *w, uint8_t moisture, int64_t now_us, const settings_t *cfg)
{
    if (moisture >= cfg->value[SET_WATER_OFF]) {
        enter(w, PUMP_IDLE, now_us);
        return;
    }

    /* Still dry after the timeout: the sensor may be out of the soil (W2). */
    int64_t watering_for_us = now_us - w->since_us;
    if (watering_for_us >= ms_to_us(cfg->value[SET_WATER_TIMEOUT_MS])) {
        enter(w, PUMP_LOCKOUT, now_us);
    }
}

static void step_lockout(waterer_t *w, int64_t now_us, const settings_t *cfg)
{
    int64_t locked_for_us = now_us - w->since_us;
    if (locked_for_us >= ms_to_us(cfg->value[SET_WATER_LOCKOUT_MS])) {
        enter(w, PUMP_IDLE, now_us);
    }
}

void waterer_init(waterer_t *w)
{
    enter(w, PUMP_IDLE, 0);
}

pump_state_t waterer_step(waterer_t *w, uint8_t moisture, int64_t now_us, const settings_t *cfg)
{
    switch (w->state) {
    case PUMP_IDLE:
        step_idle(w, moisture, now_us, cfg);
        break;
    case PUMP_WATERING:
        step_watering(w, moisture, now_us, cfg);
        break;
    case PUMP_LOCKOUT:
        step_lockout(w, now_us, cfg);
        break;
    }
    return w->state;
}

bool waterer_pump_on(const waterer_t *w)
{
    return w->state == PUMP_WATERING;
}