/*
 * cmd_task.c – Handles commands from the host: core 0 (H5).
 *
 * Woken by each command on cmd_q. It parses the command, carries it out and
 * publishes one JSON reply on the reply topic:
 *
 *   period <ms>          changes the telemetry period (same as set period <ms>)
 *   set <name> <value>   changes a setting (see logic/settings.c)
 *   status               reports every setting
 *   load <percent>       tells stats to burn that much CPU (overload test)
 *
 * cmd is the only task that changes settings. It keeps the master copy, and
 * sends each change to ctrl on settings_q. The master copy only changes once
 * the change is on its way to ctrl, so the two copies never disagree.
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "app_msgs.h"
#include "app_queues.h"
#include "config.h"
#include "mqtt.h"
#include "protocol.h"
#include "settings.h"
#include "tasks.h"

#define TASK_NAME "cmd"

#define LOAD_MAX_PCT    100
#define MSG_MAX         128   /* the longest reply msg, the status list */
#define REPLY_JSON_MAX  1024  
#define REPLY_TOPIC     MQTT_TOPIC_ROOT "/" TOPIC_REPLY

/* Reply texts (the msg field). */
#define MSG_UNKNOWN     "unknown command '%s'"
#define MSG_NO_SETTING  "unknown setting '%s'"
#define MSG_BUSY        "busy, try again"
#define MSG_SETTING     "%s %ld"
#define MSG_STATUS_ITEM "%s%s %ld"     /* separator, name, value */
#define MSG_STATUS_SEP  " "
#define MSG_LOAD        "load %ld"
#define MSG_LOAD_RANGE  "load must be 0 to %d"

static settings_t settings;     /* the master copy */
static TaskHandle_t stats_task; /* gets the load percentage */
static uint32_t reply_seq;

/* Checks a new value, sends it to ctrl, then keeps it. False, with the
 * reason in msg, if the value is out of range or settings_q is full. */
static bool change_setting(setting_id_t id, int32_t value, char *msg, size_t len)
{
    settings_t next = settings;
    if (!settings_set(&next, id, value, msg, len)) return false;

    setting_msg_t change = { id, value };
    if (xQueueSend(settings_q, &change, 0) != pdTRUE) {
        snprintf(msg, len, MSG_BUSY);
        return false;
    }
    settings = next;
    return true;
}

static bool do_set(const char *name, int32_t value, char *msg, size_t len)
{
    setting_id_t id;
    if (!settings_find(name, &id)) {
        snprintf(msg, len, MSG_NO_SETTING, name);
        return false;
    }
    if (!change_setting(id, value, msg, len)) return false;
    snprintf(msg, len, MSG_SETTING, name, (long)value);
    return true;
}

/* Lists every setting as "name value", separated by spaces. */
static bool do_status(char *msg, size_t len)
{
    size_t used = 0;
    msg[0] = '\0';
    for (int id = 0; id < SET_COUNT; id++) {
        const char *sep = (id == 0) ? "" : MSG_STATUS_SEP;
        used += snprintf(msg + used, len - used, MSG_STATUS_ITEM,
                         sep, settings_name(id), (long)settings.value[id]);
    }
    return true;
}

static bool do_load(int32_t pct, char *msg, size_t len)
{
    if (pct < 0 || pct > LOAD_MAX_PCT) {
        snprintf(msg, len, MSG_LOAD_RANGE, LOAD_MAX_PCT);
        return false;
    }
    xTaskNotify(stats_task, (uint32_t)pct, eSetValueWithOverwrite);
    snprintf(msg, len, MSG_LOAD, (long)pct);
    return true;
}

/* Carries out one command. Returns ok, with the reply text in msg. */
static bool run_command(const char *text, char *msg, size_t len)
{
    parsed_cmd_t cmd;
    if (!proto_parse_cmd(text, &cmd)) {
        snprintf(msg, len, MSG_UNKNOWN, text);
        return false;
    }

    switch (cmd.type) {
    case CMD_PERIOD: return do_set(settings_name(SET_PERIOD_MS), cmd.value, msg, len);
    case CMD_SET:    return do_set(cmd.name, cmd.value, msg, len);
    case CMD_STATUS: return do_status(msg, len);
    case CMD_LOAD:   return do_load(cmd.value, msg, len);
    }
    return false;
}

static void send_reply(const char *text, bool ok, const char *msg)
{
    char json[REPLY_JSON_MAX];
    proto_reply(json, sizeof json, reply_seq, text, ok, msg);
    reply_seq++;
    mqtt_publish(REPLY_TOPIC, json, QOS_REPLY, false);
}

static void cmd_task(void *arg)
{
    mqtt_cmd_t cmd;
    char msg[MSG_MAX];

    for (;;) {
        xQueueReceive(cmd_q, &cmd, portMAX_DELAY);
        bool ok = run_command(cmd.text, msg, sizeof msg);
        send_reply(cmd.text, ok, msg);
    }
}

void cmd_task_start(TaskHandle_t stats)
{
    settings_defaults(&settings);
    stats_task = stats;
    BaseType_t ok = xTaskCreatePinnedToCore(cmd_task, TASK_NAME, CMD_TASK_STACK, NULL,
                                            CMD_TASK_PRIO, NULL, CMD_TASK_CORE);
    configASSERT(ok == pdPASS);
}
