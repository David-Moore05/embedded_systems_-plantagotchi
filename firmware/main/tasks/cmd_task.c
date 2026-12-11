/*
 * cmd_task.c – Handles commands from the host: core 0 (H5).
 *
 * Woken by a command on cmd_q. It will parse it, change settings, send them
 * to ctrl and reply. For now it only receives.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "app_queues.h"
#include "config.h"
#include "mqtt.h"
#include "tasks.h"

#define TASK_NAME "cmd"

/* arg is the stats task's handle, for the load command. */
static void cmd_task(void *arg)
{
    mqtt_cmd_t cmd;

    for (;;) {
        if (xQueueReceive(cmd_q, &cmd, portMAX_DELAY) == pdTRUE) {
            /* TODO: parse, apply and reply */
        }
    }
}

void cmd_task_start(TaskHandle_t stats)
{
    BaseType_t ok = xTaskCreatePinnedToCore(cmd_task, TASK_NAME, CMD_TASK_STACK, stats,
                                            CMD_TASK_PRIO, NULL, CMD_TASK_CORE);
    configASSERT(ok == pdPASS);
}
