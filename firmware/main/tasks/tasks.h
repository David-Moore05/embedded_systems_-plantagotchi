/*
 * tasks.h – Starts each of the five tasks.
 *
 * Each *_task_start() creates its task pinned to its core, with the priority
 * and stack size from config.h. app_main calls them after the queues exist.
 */
#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* Returns ctrl's handle, so the tick timer can wake it. */
TaskHandle_t ctrl_task_start(void);

/* Returns stats' handle, so cmd can send it the load percentage. */
TaskHandle_t stats_task_start(void);

/* stats is the task that cmd sends the load percentage to. */
void cmd_task_start(TaskHandle_t stats);

void display_task_start(void);
void mqtt_pub_task_start(void);
