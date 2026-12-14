/*
 * pump.c – The blue "pump" LED, a plain active-high GPIO output (IO5).
 *
 * Called only by ctrl, so it needs no locking.
 */
#include "pump.h"
#include "driver/gpio.h"

#define PUMP_NO_GPIO  (-1)

static int s_gpio = PUMP_NO_GPIO;

esp_err_t pump_init(int gpio)
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << gpio,
        .mode = GPIO_MODE_OUTPUT,
    };
    esp_err_t err = gpio_config(&cfg);
    if (err != ESP_OK) {
        return err;
    }
    s_gpio = gpio;
    pump_set(false);
    return ESP_OK;
}

void pump_set(bool on)
{
    if (s_gpio == PUMP_NO_GPIO) {
        return;
    }
    gpio_set_level(s_gpio, on);
}
