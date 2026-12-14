/*
 * protocol.h – Our MQTT protocol: builds the JSON messages the device sends
 * and parses the text commands it receives (H1–H5).
 *
 * The message formats are in docs/03-initial-plan.md ("Host protocol").
 * Each builder writes into buf and returns the JSON length, or -1 if buf is
 * too small. Plain C, no FreeRTOS or ESP-IDF.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "plant_types.h"

#define PROTO_VERSION  1          /* "v" in every message */
#define FW_VERSION     "0.1.0"    /* "fw" in the boot event */
#define PROTO_NAME_MAX 16         /* longest setting name in a command, plus '\0' */

/* Topics, after MQTT_TOPIC_ROOT (e.g. MQTT_TOPIC_ROOT "/" TOPIC_TELEMETRY).
 * status and cmd are handled by net/mqtt.c. */
#define TOPIC_TELEMETRY "telemetry"
#define TOPIC_EVENT     "event"
#define TOPIC_STATS     "stats"
#define TOPIC_REPLY     "reply"

/* The MQTT Quality of Service */
#define QOS_TELEMETRY 0 /* At most once */
#define QOS_EVENT     1 /* At least once */
#define QOS_STATS     0 /* At most once */
#define QOS_REPLY     1 /* At least once */

/* The tasks reported in stats, in the order they are listed. */
typedef enum {
    TASK_CTRL,
    TASK_DISPLAY,
    TASK_CMD,
    TASK_MQTT_PUB,
    TASK_STATS,
    TASK_COUNT,   /* number of tasks, not a task */
} task_id_t;

/* One stats message (H4). */
typedef struct {
    uint32_t misses;
    uint32_t worst_period_us;
    uint32_t worst_exec_us;
    uint32_t worst_redraw_us;
    float    cpu_pct[TASK_COUNT];
    uint32_t stack_free[TASK_COUNT];   /* bytes, high-water mark */
    uint32_t heap_free;
    uint32_t backlog;                  /* messages waiting in telemetry_q */
    uint32_t dropped;                  /* messages lost because it was full */
} stats_t;

/* The commands the host can send (H5). */
typedef enum {
    CMD_PERIOD,   /* period <ms> */
    CMD_SET,      /* set <name> <value> */
    CMD_STATUS,   /* status */
    CMD_LOAD,     /* load <percent> */
} cmd_type_t;

/* One parsed command. name is only filled in for CMD_SET. */
typedef struct {
    cmd_type_t type;
    char       name[PROTO_NAME_MAX];
    int32_t    value;
} parsed_cmd_t;

int proto_telemetry(char *buf, size_t len, uint32_t seq, uint32_t t_ms, const telemetry_t *t);
int proto_event(char *buf, size_t len, uint32_t seq, uint32_t t_ms, const event_t *e);
int proto_stats(char *buf, size_t len, uint32_t seq, uint32_t t_ms, const stats_t *s);
int proto_reply(char *buf, size_t len, uint32_t seq, const char *cmd, bool ok, const char *msg);

/* The name a task is reported under in stats ("ctrl", "display", ...). It
 * must match the name the task is created with, so stats can find it. */
const char *proto_task_name(task_id_t id);

/* Parses one command line. Returns false if it isn't a known command or its
 * arguments are missing. */
bool proto_parse_cmd(const char *text, parsed_cmd_t *out);
