/*
 * sensor_math.h – The maths that turns raw sensor values into readings
 * (IO1, IO2).
 *
 * Used by sensors.c. Kept apart from the ADC code so it is plain C, with no
 * ESP-IDF, and can be unit tested on a computer (see test/run.sh).
 */
#pragma once

#include <stdint.h>

/* The average of count samples. 0 if count is 0. */
int sensor_math_average(const int *samples, int count);

/* Turns a raw ADC value into 0–100 %, where raw_at_0 reads as 0 % and
 * raw_at_100 as 100 %, rounded to the nearest whole percent. Works whichever
 * of the two is larger, and clamps values outside them to 0 or 100. 0 if the
 * two are equal. */
uint8_t sensor_math_pct(int raw, int raw_at_0, int raw_at_100);

/* Turns the LM35's output in millivolts into °C (10 mV per °C). */
float sensor_math_lm35_c(int mv);
