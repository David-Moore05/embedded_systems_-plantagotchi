/*
 * sensor_math.c – The maths that turns raw sensor values into readings
 * (IO1, IO2).
 *
 * Used by sensors.c. Plain C, no ESP-IDF, so it can be unit tested on a
 * computer.
 */
#include "sensor_math.h"

#define PCT_MIN      0
#define PCT_MAX      100
#define ROUND_HALF   0.5f
#define LM35_MV_PER_C 10.0f

int sensor_math_average(const int *samples, int count)
{
    if (count == 0) return 0;

    long sum = 0;
    for (int i = 0; i < count; i++) {
        sum += samples[i];
    }
    return (int)(sum / count);
}

uint8_t sensor_math_pct(int raw, int raw_at_0, int raw_at_100)
{
    if (raw_at_0 == raw_at_100) return PCT_MIN;

    float pct = (float)(raw - raw_at_0) * PCT_MAX / (raw_at_100 - raw_at_0);
    if (pct <= PCT_MIN) return PCT_MIN;
    if (pct >= PCT_MAX) return PCT_MAX;
    return (uint8_t)(pct + ROUND_HALF);
}

float sensor_math_lm35_c(int mv)
{
    return mv / LM35_MV_PER_C;
}
