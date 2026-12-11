/*
 * mqtt_pub_task.c – Publishes telemetry and events: core 0 (H2, H3, H7).
 *
 * Woken by a message on telemetry_q. It will turn each one into JSON and
 * publish it, holding the backlog while MQTT is down. For now it only
 * receives.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "app_msgs.h"
#include "app_queues.h"
#include "config.h"
#include "tasks.h"

#define TASK_NAME "mqtt_pub"

static void mqtt_pub_task(void *arg)
{
    out_msg_t msg;

    for (;;) {
        if (xQueueReceive(telemetry_q, &msg, portMAX_DELAY) == pdTRUE) {
            /* TODO: build the JSON and publish it */
        }
    }
}

void mqtt_pub_task_start(void)
{
    BaseType_t ok = xTaskCreatePinnedToCore(mqtt_pub_task, TASK_NAME, MQTT_PUB_TASK_STACK, NULL,
                                            MQTT_PUB_TASK_PRIO, NULL, MQTT_PUB_TASK_CORE);
    configASSERT(ok == pdPASS);
}
