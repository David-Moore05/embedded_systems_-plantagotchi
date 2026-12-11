/*
 * pump.h – The blue LED that stands in for the pump (IO5).
 */
#pragma once

#include <stdbool.h>
#include "esp_err.h"

/* Sets up the LED's GPIO, with the LED off. */
esp_err_t pump_init(int gpio);

void pump_set(bool on);
