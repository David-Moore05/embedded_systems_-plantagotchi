/*
 * pump.h – The blue LED on GPIO 13 that stands in for the pump (IO5).
 *
 * The LED is active high: pump_set(true) drives the pin high and lights it.
 * Called only by ctrl (and by the bring-up test app).
 */
#pragma once

#include <stdbool.h>
#include "esp_err.h"

/* Sets up the LED's GPIO, with the LED off. */
esp_err_t pump_init(int gpio);

/* Turns the LED on or off. Does nothing before pump_init. */
void pump_set(bool on);
