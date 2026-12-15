/*
 * display_task.c – Draws the face, mood and readings: core 1 (IO3, IO6, IO7).
 *
 * Woken by a new plant state on mood_mbox. It will redraw the changed LCD
 * fields and play the new mood's sound. For now it only waits.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "app_queues.h"
#include "config.h"
#include "plant_types.h"
#include "tasks.h"

#define TASK_NAME "display"

static void display_task(void *arg)
{
    plant_state_t state;

    for (;;) {
        if (xQueueReceive(mood_mbox, &state, portMAX_DELAY) == pdTRUE) {
            /* TODO: redraw what changed */
        }
    }
}

void display_task_start(void)
{
    BaseType_t ok = xTaskCreatePinnedToCore(display_task, TASK_NAME, DISPLAY_TASK_STACK, NULL,
                                            DISPLAY_TASK_PRIO, NULL, DISPLAY_TASK_CORE);
    configASSERT(ok == pdPASS);
}
