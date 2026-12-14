/*
 * stats_task.c – Reports timing and resource figures: lowest priority,
 * core 0 (H4, RT7, T4).
 *
 * Every STATS_PERIOD_MS it gathers ctrl's and display's worst-case timings
 * from their mailboxes, each task's CPU share and free stack, the free heap
 * and the telemetry backlog. It logs them on the serial port and publishes
 * them on the stats topic (skipped while MQTT is down). ctrl never prints its
 * own figures, so measuring never slows the control loop.
 *
 * It also makes the CPU load for the overload test (T3): cmd sends it a
 * percentage with a task notification, and it burns that share of each
 * 100 ms slice in a busy loop.
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "app_msgs.h"
#include "app_queues.h"
#include "config.h"
#include "mqtt.h"
#include "protocol.h"
#include "tasks.h"

#define TASK_NAME "stats"

#define SLICE_MS           100   /* the load is burned in slices this long */
#define SLICES_PER_PERIOD  (STATS_PERIOD_MS / SLICE_MS)
#define US_PER_MS          1000
#define PCT                100
#define MAX_TASKS          32    /* room for every task in the system, ours and ESP-IDF's */
#define JSON_MAX           512
#define STATS_TOPIC        MQTT_TOPIC_ROOT "/" TOPIC_STATS

/* Every slice leaves at least one tick free, so core 0's idle task still
 * runs at load 100 (the task watchdog checks it). */
#define BURN_MAX_US        ((SLICE_MS - portTICK_PERIOD_MS) * US_PER_MS)

static uint32_t load_pct;
static uint32_t stats_seq;

/* Run-time counters from the last report, to work out each task's share of
 * the time since then. */
static uint32_t last_task_time[TASK_COUNT];
static uint32_t last_total_time;

static TaskStatus_t tasks[MAX_TASKS];   /* static: too big for the stack */

/* Picks up a new load percentage from cmd, if one has been sent. */
static void check_for_load(void)
{
    uint32_t pct;
    if (xTaskNotifyWait(0, 0, &pct, 0) == pdTRUE) {
        load_pct = pct;
    }
}

/* Busy-waits for load_pct of one slice. */
static void burn(void)
{
    int64_t burn_us = (int64_t)SLICE_MS * US_PER_MS * load_pct / PCT;
    if (burn_us > BURN_MAX_US) burn_us = BURN_MAX_US;

    int64_t end_us = esp_timer_get_time() + burn_us;
    while (esp_timer_get_time() < end_us) {
    }
}

/* Fills in each of our tasks' CPU share since the last report, and its
 * smallest free stack so far. */
static void gather_tasks(stats_t *s)
{
    uint32_t total_time;
    UBaseType_t count = uxTaskGetSystemState(tasks, MAX_TASKS, &total_time);
    uint32_t elapsed = total_time - last_total_time;

    for (int id = 0; id < TASK_COUNT; id++) {
        for (UBaseType_t i = 0; i < count; i++) {
            if (strcmp(tasks[i].pcTaskName, proto_task_name(id)) != 0) continue;

            uint32_t ran = tasks[i].ulRunTimeCounter - last_task_time[id];
            s->cpu_pct[id] = elapsed ? (float)ran * PCT / elapsed : 0;
            s->stack_free[id] = tasks[i].usStackHighWaterMark;
            last_task_time[id] = tasks[i].ulRunTimeCounter;
        }
    }
    last_total_time = total_time;
}

static void gather(stats_t *s)
{
    ctrl_timing_t ctrl = { 0 };
    display_timing_t display = { 0 };
    xQueuePeek(ctrl_timing_mbox, &ctrl, 0);
    xQueuePeek(display_timing_mbox, &display, 0);

    memset(s, 0, sizeof *s);
    s->misses = ctrl.misses;
    s->worst_period_us = ctrl.worst_period_us;
    s->worst_exec_us = ctrl.worst_exec_us;
    s->dropped = ctrl.dropped;
    s->worst_redraw_us = display.worst_redraw_us;
    s->heap_free = esp_get_free_heap_size();
    s->backlog = uxQueueMessagesWaiting(telemetry_q);
    gather_tasks(s);
}

static void report(void)
{
    stats_t s;
    char json[JSON_MAX];

    gather(&s);
    uint32_t t_ms = esp_timer_get_time() / US_PER_MS;
    proto_stats(json, sizeof json, stats_seq, t_ms, &s);
    ESP_LOGI(TASK_NAME, "%s", json);
    if (mqtt_publish(STATS_TOPIC, json, QOS_STATS, false)) {
        stats_seq++;
    }
}

static void stats_task(void *arg)
{
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        for (int slice = 0; slice < SLICES_PER_PERIOD; slice++) {
            check_for_load();
            burn();
            vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SLICE_MS));
        }
        report();
    }
}

TaskHandle_t stats_task_start(void)
{
    TaskHandle_t handle = NULL;
    BaseType_t ok = xTaskCreatePinnedToCore(stats_task, TASK_NAME, STATS_TASK_STACK, NULL,
                                            STATS_TASK_PRIO, &handle, STATS_TASK_CORE);
    configASSERT(ok == pdPASS);
    return handle;
}
