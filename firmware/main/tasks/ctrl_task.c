/*
 * ctrl_task.c – The control loop: highest priority, core 1 (RT4, RT5).
 *
 * Woken by the tick ISR every control period. It will read the sensors, step
 * the waterer and mood, and send results on with a timeout of 0. For now it
 * only waits for the tick.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "config.h"
#include "tasks.h"

#define TASK_NAME "ctrl"

static void ctrl_task(void *arg)
{
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        /* TODO: one control cycle */
    }
}

TaskHandle_t ctrl_task_start(void)
{
    TaskHandle_t handle = NULL;
    BaseType_t ok = xTaskCreatePinnedToCore(ctrl_task, TASK_NAME, CTRL_TASK_STACK, NULL,
                                            CTRL_TASK_PRIO, &handle, CTRL_TASK_CORE);
    configASSERT(ok == pdPASS);
    return handle;
}
