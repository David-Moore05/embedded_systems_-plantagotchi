/*
 * sensors.h – Reads soil moisture, light and temperature on ADC1 (IO1, IO2).
 *
 * Moisture and light come back as 0–100 % using the calibration values in
 * sensors.c; temperature comes back in °C from the LM35.
 */
#pragma once

#include "esp_err.h"
#include "plant_types.h"

/* The GPIO of each sensor. They must be ADC1 pins (C3). */
typedef struct {
    int moisture_gpio;
    int light_gpio;
    int temp_gpio;
} sensors_pins_t;

esp_err_t sensors_init(const sensors_pins_t *pins);

/* Reads all three sensors into *out. */
esp_err_t sensors_read(reading_t *out);
