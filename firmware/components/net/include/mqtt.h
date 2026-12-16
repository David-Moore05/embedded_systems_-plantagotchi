/*
 * mqtt.h – MQTT client for the course protocol (from the L16 sample).
 *
 * Connects to CONFIG_BROKER_URI once Wi-Fi is up, publishes a retained
 * "online" on <root>/status (with "offline" as the last will), and copies
 * every command received on <root>/cmd into the command queue. Sets MQTT_UP
 * in the network event group while connected. The client reconnects by itself.
 */
#pragma once
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "sdkconfig.h"

#define MQTT_UP          BIT1                          /* set in the network event group while connected */
#define MQTT_TOPIC_ROOT  "cs4447/" CONFIG_TEAM_NAME    /* every topic starts with this */
#define MQTT_CMD_MAX_LEN 64                            /* longer commands are cut short */

/* One command as received on <root>/cmd, null-terminated. The type carried on cmd_q. */
typedef struct {
    char text[MQTT_CMD_MAX_LEN];
} mqtt_cmd_t;

/* Create the MQTT client. It connects as soon as Wi-Fi has an IP address.
 * Call after wifi_start(). Commands go to cmd_q (sent with timeout 0). */
void mqtt_start(EventGroupHandle_t net_events, QueueHandle_t cmd_q);

/* Publish payload on a full topic (e.g. MQTT_TOPIC_ROOT "/telemetry").
 * Returns false at once if MQTT is down or not started yet. May block briefly while sending,
 * so call it only from core-0 tasks, never from ctrl. */
bool mqtt_publish(const char *topic, const char *payload, int qos, bool retain);
