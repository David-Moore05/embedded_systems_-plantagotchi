/*
 * ctrl_task.c – The control loop: highest priority, core 1 (RT4–RT7, W3, T1).
 *
 * The tick ISR wakes ctrl every CTRL_PERIOD_MS. Each cycle it:
 *   1. counts any missed ticks (RT7)
 *   2. applies new settings from cmd
 *   3. reads the sensors
 *   4. steps the waterer and sets the pump LED (W1–W3)
 *   5. works out the mood
 *   6. sends the results on: the plant state to display every cycle,
 *      telemetry every telemetry period, an event when the mood or pump changes
 *   7. records its own timing for stats (T1)
 *
 * ctrl never waits on another task: every send uses a timeout of 0 (RT5). If
 * telemetry_q is full, the oldest message is dropped and counted. ctrl never
 * logs; stats reports its figures.
 */
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "app_msgs.h"
#include "app_queues.h"
#include "config.h"
#include "tasks.h"
#include "mood.h"
#include "pump.h"
#include "sensors.h"
#include "settings.h"
#include "waterer.h"

#define TASK_NAME "ctrl"
#define US_PER_MS 1000

/* ---- What ctrl remembers between cycles. Only ctrl touches these. ---- */
static settings_t    settings;            /* working copy; cmd keeps the master */
static waterer_t     waterer;
static mood_state_t  mood;
static plant_state_t plant;               /* the result of the last cycle */
static ctrl_timing_t timing;              /* worst figures and counters for stats */
static int64_t       last_wake_us;        /* 0 until the first cycle */
static int64_t       last_telemetry_us;   /* 0 = telemetry is due straight away */
static bool          have_reading;        /* false until the first good read */

static uint32_t ms_since_boot(int64_t now_us)
{
    return (uint32_t)(now_us / US_PER_MS);
}

/* ---- Sending (never waits) ---- */

/* Puts msg on telemetry_q. If the queue is full, drops the oldest message to
 * make room and counts it in dropped. */
static void send_out(const out_msg_t *msg)
{
    if (xQueueSend(telemetry_q, msg, 0) == pdTRUE) {
        return;
    }
    out_msg_t oldest;
    xQueueReceive(telemetry_q, &oldest, 0);
    xQueueSend(telemetry_q, msg, 0);
    timing.dropped++;
}

static void send_event(const event_t *event, int64_t now_us)
{
    out_msg_t msg = { .type = OUT_EVENT, .t_ms = ms_since_boot(now_us), .event = *event };
    send_out(&msg);
}

static void send_telemetry(int64_t now_us)
{
    out_msg_t msg = {
        .type = OUT_TELEMETRY,
        .t_ms = ms_since_boot(now_us),
        .telemetry = { .plant = plant, .misses = timing.misses },
    };
    send_out(&msg);
}

/* Sends an event for each thing that changed since the last cycle (H3). */
static void send_changes(const plant_state_t *before, int64_t now_us)
{
    if (plant.mood != before->mood || plant.reason != before->reason) {
        event_t e = { .type = EVENT_MOOD };
        e.mood.from = before->mood;
        e.mood.to = plant.mood;
        e.mood.reason = plant.reason;
        send_event(&e, now_us);
    }
    if (plant.pump != before->pump) {
        event_t e = { .type = EVENT_PUMP };
        e.pump.from = before->pump;
        e.pump.to = plant.pump;
        e.pump.moisture_pct = plant.reading.moisture_pct;
        send_event(&e, now_us);
    }
}

/* Sends telemetry once every telemetry period (H2). */
static void send_telemetry_if_due(int64_t now_us)
{
    int64_t period_us = (int64_t)settings.value[SET_PERIOD_MS] * US_PER_MS;
    if (now_us - last_telemetry_us < period_us) {
        return;
    }
    send_telemetry(now_us);
    last_telemetry_us = now_us;
}

/* ---- The steps of one cycle ---- */

/* Takes every waiting setting change from cmd. cmd has already checked them. */
static void apply_new_settings(void)
{
    setting_msg_t change;
    while (xQueueReceive(settings_q, &change, 0) == pdTRUE) {
        if (change.id < SET_COUNT) {
            settings.value[change.id] = change.value;
        }
    }
}

/* Reads the sensors, runs the waterer and mood, and drives the pump LED. */
static void sense_decide_act(int64_t now_us)
{
    reading_t reading;
    if (sensors_read(&reading) == ESP_OK) {
        plant.reading = reading;   /* on a failed read, keep the last good one */
        have_reading = true;
    }
    if (!have_reading) {
        return;                    /* nothing to act on yet: the pump stays off */
    }

    plant.pump = waterer_step(&waterer, plant.reading.moisture_pct, now_us, &settings);
    pump_set(waterer_pump_on(&waterer));

    plant.mood = mood_update(&mood, &plant.reading, &plant.reason);
}

/* A notification count above 1 means ctrl was late and missed ticks (RT7). */
static void count_misses(uint32_t ticks)
{
    if (ticks > 1) {
        timing.misses += ticks - 1;
    }
}

/* Keeps the worst period and run time, and posts them for stats (T1). */
static void record_timing(int64_t wake_us, int64_t done_us)
{
    if (last_wake_us != 0) {
        uint32_t period_us = (uint32_t)(wake_us - last_wake_us);
        if (period_us > timing.worst_period_us) {
            timing.worst_period_us = period_us;
        }
    }
    last_wake_us = wake_us;

    uint32_t exec_us = (uint32_t)(done_us - wake_us);
    if (exec_us > timing.worst_exec_us) {
        timing.worst_exec_us = exec_us;
    }

    xQueueOverwrite(ctrl_timing_mbox, &timing);
}

/* ---- The task ---- */

static void ctrl_task(void *arg)
{
    (void)arg;

    settings_defaults(&settings);
    waterer_init(&waterer);
    mood_init(&mood);
    plant.mood = mood.mood;
    plant.reason = mood.reason;
    plant.pump = waterer.state;

    event_t boot = { .type = EVENT_BOOT };
    boot.boot.reset_reason = (int32_t)esp_reset_reason();
    send_event(&boot, esp_timer_get_time());

    for (;;) {
        uint32_t ticks = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        int64_t wake_us = esp_timer_get_time();
        count_misses(ticks);

        plant_state_t before = plant;
        apply_new_settings();
        sense_decide_act(wake_us);

        xQueueOverwrite(mood_mbox, &plant);
        send_changes(&before, wake_us);
        send_telemetry_if_due(wake_us);

        record_timing(wake_us, esp_timer_get_time());
    }
}

TaskHandle_t ctrl_task_start(void)
{
    TaskHandle_t handle = NULL;
    BaseType_t ok = xTaskCreatePinnedToCore(ctrl_task, TASK_NAME, CTRL_TASK_STACK, NULL,
                                            CTRL_TASK_PRIO, &handle, CTRL_TASK_CORE);
    configASSERT(ok == pdPASS);
    return handle;
}