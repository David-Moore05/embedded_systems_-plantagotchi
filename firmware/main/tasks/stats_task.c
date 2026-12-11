/*
 * stats_task.c – Reports timing and resource figures: lowest priority,
 * core 0 (H4, T4).
 *
 * Runs every stats period. It will gather CPU use, stack and timing figures
 * and publish them, and burn CPU when cmd sends it a load. For now it only
 * waits for the next period.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "config.h"
#include "tasks.h"

#define TASK_NAME "stats"

static void stats_task(void *arg)
{
    TickType_t last_wake = xTaskGetTickCount();

    for (;;) {
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(STATS_PERIOD_MS));
        /* TODO: gather and publish stats */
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
