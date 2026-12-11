/*
 * tick.h – The GPTimer that wakes ctrl every control period (RT2).
 *
 * Its ISR only calls vTaskNotifyGiveFromISR() on the given task.
 */
#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* Starts the timer. Call it last in app_main, once notify exists. */
esp_err_t tick_init(uint32_t period_ms, TaskHandle_t notify);
