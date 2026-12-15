/*
 * display_task.c – Draws the face, mood and readings: core 1 (IO3, IO6).
 *
 * Woken by a new plant state on mood_mbox, which it hands to screen_draw()
 * (drivers/screen.c) to lay out on the LCD. The only task that touches the
 * LCD. Sound (IO7) and redraw timing (T2) are still to come.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "app_queues.h"
#include "config.h"
#include "plant_types.h"
#include "tasks.h"
#include "screen.h"

#define TASK_NAME "display"

static void display_task(void *arg)
{
    plant_state_t state;

    for (;;) {
        if (xQueueReceive(mood_mbox, &state, portMAX_DELAY) == pdTRUE) {
            screen_draw(&state);
        }
    }
}

void display_task_start(void)
{
    BaseType_t ok = xTaskCreatePinnedToCore(display_task, TASK_NAME, DISPLAY_TASK_STACK, NULL,
                                            DISPLAY_TASK_PRIO, NULL, DISPLAY_TASK_CORE);
    configASSERT(ok == pdPASS);
}
