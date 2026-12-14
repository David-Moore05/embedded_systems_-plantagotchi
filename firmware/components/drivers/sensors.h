/*
 * sensors.h – Reads soil moisture, light and temperature on ADC1 (IO1, IO2).
 *
 * The parts, as wired in docs/07-wiring.md:
 *   moisture – DFRobot capacitive Moisture Sensor V2, GPIO 36 (wetter = higher)
 *   light    – PT5I850AC phototransistor with a resistor to GND, GPIO 39
 *              (brighter = higher)
 *   temp     – LM35, GPIO 34, read at 0 dB attenuation (T = mV / 10)
 *
 * Moisture and light come back as 0–100 % using the calibration values in
 * sensors.c; temperature comes back in °C. Called only by ctrl (and by the
 * bring-up test app).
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

/* One ADC reading: the raw count and the calibrated voltage. */
typedef struct {
    int raw;
    int mv;
} sensor_sample_t;

/* Raw readings from all three sensors, for calibration. */
typedef struct {
    sensor_sample_t moisture;
    sensor_sample_t light;
    sensor_sample_t temp;
} sensors_raw_t;

esp_err_t sensors_init(const sensors_pins_t *pins);

/* Reads all three sensors into *out. */
esp_err_t sensors_read(reading_t *out);

/* Reads the raw ADC count and millivolts of each sensor into *out. */
esp_err_t sensors_read_raw(sensors_raw_t *out);
