/*
 * mqtt_pub_task.c – Publishes telemetry and events: core 0 (H2, H3, H7).
 *
 * Woken by each message on telemetry_q. It turns the message into JSON and
 * publishes it: telemetry at QoS 0, events at QoS 1, each with its own seq.
 *
 * telemetry_q is the offline backlog. While MQTT is down, this task holds the
 * message it took and waits for MQTT_UP, so up to 64 more wait in the queue
 * (ctrl drops the oldest when it is full). Once MQTT is back, they are all
 * published in order.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"
#include "app_msgs.h"
#include "app_queues.h"
#include "config.h"
#include "mqtt.h"
#include "protocol.h"
#include "tasks.h"

#define TASK_NAME "mqtt_pub"

#define JSON_MAX          256   /* the longest telemetry or event message */
#define PUBLISH_RETRY_MS  500   /* wait after a failed publish, so the task never spins */
#define TELEMETRY_TOPIC   MQTT_TOPIC_ROOT "/" TOPIC_TELEMETRY
#define EVENT_TOPIC       MQTT_TOPIC_ROOT "/" TOPIC_EVENT

static uint32_t telemetry_seq;
static uint32_t event_seq;

/* Publishes, and if that fails, waits for MQTT and tries again until it works. */
static void publish_until_sent(const char *topic, const char *json, int qos)
{
    while (!mqtt_publish(topic, json, qos, false)) {
        vTaskDelay(pdMS_TO_TICKS(PUBLISH_RETRY_MS));
        xEventGroupWaitBits(net_events, MQTT_UP, pdFALSE, pdTRUE, portMAX_DELAY);
    }
}

static void publish_telemetry(const out_msg_t *msg)
{
    char json[JSON_MAX];
    proto_telemetry(json, sizeof json, telemetry_seq, msg->t_ms, &msg->telemetry);
    publish_until_sent(TELEMETRY_TOPIC, json, QOS_TELEMETRY);
    telemetry_seq++;
}

static void publish_event(const out_msg_t *msg)
{
    char json[JSON_MAX];
    proto_event(json, sizeof json, event_seq, msg->t_ms, &msg->event);
    publish_until_sent(EVENT_TOPIC, json, QOS_EVENT);
    event_seq++;
}

static void mqtt_pub_task(void *arg)
{
    out_msg_t msg;

    for (;;) {
        xQueueReceive(telemetry_q, &msg, portMAX_DELAY);
        switch (msg.type) {
        case OUT_TELEMETRY: publish_telemetry(&msg); break;
        case OUT_EVENT:     publish_event(&msg);     break;
        }
    }
}

void mqtt_pub_task_start(void)
{
    BaseType_t ok = xTaskCreatePinnedToCore(mqtt_pub_task, TASK_NAME, MQTT_PUB_TASK_STACK, NULL,
                                            MQTT_PUB_TASK_PRIO, NULL, MQTT_PUB_TASK_CORE);
    configASSERT(ok == pdPASS);
}
