/*
 * tick.c – The GPTimer that wakes ctrl every control period (RT2).
 *
 * main.c calls tick_init() last, once the ctrl task exists. From then on a
 * hardware timer counts up in microseconds and raises an alarm every period.
 * The alarm's ISR does one thing only: it gives ctrl a task notification, so
 * all the real work happens in the task, never in the ISR.
 *
 * ctrl takes the notifications with ulTaskNotifyTake(). If it ever finds more
 * than one waiting, it was late and counts a deadline miss (RT7).
 */
#include "driver/gptimer.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "tick.h"

#define TIMER_HZ       1000000   /* 1 MHz: one count per microsecond */
#define COUNTS_PER_MS  (TIMER_HZ / 1000)

static const char *TAG = "tick";

/* The ISR. Runs every period, so it must stay short and must not block.
 * IRAM_ATTR keeps it in RAM so it can still run while flash is busy. */
static bool IRAM_ATTR on_alarm(gptimer_handle_t timer, const gptimer_alarm_event_data_t *edata,
                               void *user_ctx)
{
    (void)timer;   /* not needed */
    (void)edata;   /* not needed */

    TaskHandle_t ctrl = (TaskHandle_t)user_ctx;
    BaseType_t woke_higher_task = pdFALSE;
    vTaskNotifyGiveFromISR(ctrl, &woke_higher_task);

    /* True tells the driver to switch straight to ctrl when the ISR ends. */
    return woke_higher_task == pdTRUE;
}

esp_err_t tick_init(uint32_t period_ms, TaskHandle_t notify)
{
    ESP_RETURN_ON_FALSE(notify != NULL, ESP_ERR_INVALID_ARG, TAG, "no task to wake");

    /* 1. Create a timer that counts up once per microsecond. */
    gptimer_handle_t timer = NULL;
    gptimer_config_t timer_config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = TIMER_HZ,
    };
    ESP_RETURN_ON_ERROR(gptimer_new_timer(&timer_config, &timer), TAG, "create timer");

    /* 2. Run on_alarm at each alarm, and pass it the task to wake. */
    gptimer_event_callbacks_t callbacks = { .on_alarm = on_alarm };
    ESP_RETURN_ON_ERROR(gptimer_register_event_callbacks(timer, &callbacks, notify),
                        TAG, "register ISR");

    /* 3. Alarm every period, then jump back to 0 and count again. The
     * hardware does the reload, so the period doesn't drift. */
    gptimer_alarm_config_t alarm_config = {
        .alarm_count = (uint64_t)period_ms * COUNTS_PER_MS,
        .reload_count = 0,
        .flags.auto_reload_on_alarm = true,
    };
    ESP_RETURN_ON_ERROR(gptimer_set_alarm_action(timer, &alarm_config), TAG, "set alarm");

    /* 4. Switch it on. */
    ESP_RETURN_ON_ERROR(gptimer_enable(timer), TAG, "enable timer");
    ESP_RETURN_ON_ERROR(gptimer_start(timer), TAG, "start timer");
    return ESP_OK;
}