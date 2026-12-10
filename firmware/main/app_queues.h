/*
 * app_queues.h – The handles of every queue, mailbox and the event group.
 *
 * app_main calls app_queues_init() once, before any task starts. The tasks
 * only use the handles after that, so no locking is needed.
 */
#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"

extern EventGroupHandle_t net_events;           /* WIFI_UP, MQTT_UP */

extern QueueHandle_t mood_mbox;                 /* plant_state_t */
extern QueueHandle_t telemetry_q;               /* out_msg_t */
extern QueueHandle_t cmd_q;                     /* mqtt_cmd_t */
extern QueueHandle_t settings_q;                /* setting_msg_t */
extern QueueHandle_t ctrl_timing_mbox;          /* ctrl_timing_t */
extern QueueHandle_t display_timing_mbox;       /* display_timing_t */

/* Creates everything above. Stops the program if memory runs out. */
void app_queues_init(void);
