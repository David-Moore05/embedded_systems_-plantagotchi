/*
 * config.h – Every tuning number for the firmware, in one place.
 *
 * Task priorities, cores and stack sizes, periods and queue depths. The
 * values come from docs/05-architecture.md ("Tasks and what they own" and
 * "Queues and mailboxes"). Only the files in main/ include it; they pass
 * the values on to the modules that need them.
 */
#pragma once

/* ---- Pins ----
 * Not set yet: they are added when the wiring is done, and must match
 * docs/07-wiring.md. */

/* ---- Task priorities (rate-monotonic: the shortest period gets the highest) ---- */
#define CTRL_TASK_PRIO      6
#define DISPLAY_TASK_PRIO   4
#define CMD_TASK_PRIO       3
#define MQTT_PUB_TASK_PRIO  2
#define STATS_TASK_PRIO     1

/* ---- Task cores: real-time work on core 1, network work on core 0 (RT8) ---- */
#define RT_CORE   1
#define NET_CORE  0

#define CTRL_TASK_CORE      RT_CORE
#define DISPLAY_TASK_CORE   RT_CORE
#define CMD_TASK_CORE       NET_CORE
#define MQTT_PUB_TASK_CORE  NET_CORE
#define STATS_TASK_CORE     NET_CORE

/* ---- Task stack sizes in bytes ----
 * Starting values. Cut them down once stats reports the real high-water
 * marks (T4). */
#define CTRL_TASK_STACK      4096
#define DISPLAY_TASK_STACK   4096
#define CMD_TASK_STACK       4096
#define MQTT_PUB_TASK_STACK  4096
#define STATS_TASK_STACK     4096

/* ---- Periods ---- */
#define CTRL_PERIOD_MS     100    /* tick ISR wakes ctrl (RT2) */
#define BLINK_PERIOD_MS    250    /* display redraws the blink frame */
#define STATS_PERIOD_MS    10000  /* stats publishes (H4) */

/* ---- Queue depths ---- */
#define TELEMETRY_QUEUE_LEN  64
#define CMD_QUEUE_LEN        4
#define SETTINGS_QUEUE_LEN   4
#define MAILBOX_LEN          1    /* xQueueOverwrite needs a depth of 1 */
