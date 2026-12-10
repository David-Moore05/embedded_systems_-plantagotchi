/*
 * app_queues.c – Creates every queue, mailbox and the event group.
 *
 * Depths come from config.h and message types from app_msgs.h. A mailbox is
 * a queue of depth 1, written with xQueueOverwrite so it always holds the
 * latest value.
 */
#include "app_queues.h"
#include "app_msgs.h"
#include "config.h"
#include "mqtt.h"

EventGroupHandle_t net_events;

QueueHandle_t mood_mbox;
QueueHandle_t telemetry_q;
QueueHandle_t cmd_q;
QueueHandle_t settings_q;
QueueHandle_t ctrl_timing_mbox;
QueueHandle_t display_timing_mbox;

void app_queues_init(void)
{
    net_events = xEventGroupCreate();

    mood_mbox           = xQueueCreate(MAILBOX_LEN, sizeof(plant_state_t));
    telemetry_q         = xQueueCreate(TELEMETRY_QUEUE_LEN, sizeof(out_msg_t));
    cmd_q               = xQueueCreate(CMD_QUEUE_LEN, sizeof(mqtt_cmd_t));
    settings_q          = xQueueCreate(SETTINGS_QUEUE_LEN, sizeof(setting_msg_t));
    ctrl_timing_mbox    = xQueueCreate(MAILBOX_LEN, sizeof(ctrl_timing_t));
    display_timing_mbox = xQueueCreate(MAILBOX_LEN, sizeof(display_timing_t));

    configASSERT(net_events && mood_mbox && telemetry_q && cmd_q && settings_q
                 && ctrl_timing_mbox && display_timing_mbox);
}
