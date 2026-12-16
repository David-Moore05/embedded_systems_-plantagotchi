/*
 * display_task.c – Draws the face, mood and readings: core 1 (IO3, IO6, T2).
 *
 * Woken by a new plant state on mood_mbox, which it hands to screen_draw()
 * (drivers/screen.c) to lay out on the LCD. The only task that touches the
 * LCD. It times each redraw and posts the worst on display_timing_mbox, where
 * stats reads it as worst_redraw_us.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include "app_msgs.h"
#include "app_queues.h"
#include "config.h"
#include "plant_types.h"
#include "tasks.h"
#include "screen.h"

#define TASK_NAME "display"

static void display_task(void *arg)
{
    (void)arg;
    plant_state_t state;
    display_timing_t timing = { 0 };

    for (;;) {
        if (xQueueReceive(mood_mbox, &state, portMAX_DELAY) == pdTRUE) {
            int64_t start_us = esp_timer_get_time();
            screen_draw(&state);
            uint32_t redraw_us = (uint32_t)(esp_timer_get_time() - start_us);

            /* Post only a new worst case; stats peeks the mailbox (T2). */
            if (redraw_us > timing.worst_redraw_us) {
                timing.worst_redraw_us = redraw_us;
                xQueueOverwrite(display_timing_mbox, &timing);
            }
        }
    }
}

void display_task_start(void)
{
    BaseType_t ok = xTaskCreatePinnedToCore(display_task, TASK_NAME, DISPLAY_TASK_STACK, NULL,
                                            DISPLAY_TASK_PRIO, NULL, DISPLAY_TASK_CORE);
    configASSERT(ok == pdPASS);
}
