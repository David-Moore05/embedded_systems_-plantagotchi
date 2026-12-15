/*
 * stub_drivers.c – Pretend sensors and pump, so ctrl can run before the real
 * drivers are wired up.
 *
 * Replace with the real drivers: delete this file, remove it from
 * main/CMakeLists.txt, and add sensors.c and pump.c to the drivers component.
 * The function names are the same, so ctrl_task.c doesn't change.
 *
 * The pretend plant dries out slowly and is watered quickly while the pump
 * is on, so the waterer goes round its cycle on its own: moisture drops from
 * 50 % by 1 % a second, the pump turns on below 30 %, and moisture rises by
 * 1 % a cycle until it reaches 45 %. Light and temperature stay in the Happy
 * bands. Called from ctrl, so nothing here logs or waits.
 */
#include <stdbool.h>
#include "pump.h"
#include "sensors.h"

#define START_MOISTURE    50
#define READS_PER_DRY     10     /* lose 1 % every 10 reads, i.e. every second */
#define MAX_PCT           100
#define STUB_LIGHT_PCT    60
#define STUB_TEMP_C       21.0f

static uint8_t moisture = START_MOISTURE;
static int reads_since_dry;
static bool pump_on;

esp_err_t sensors_init(const sensors_pins_t *pins)
{
    (void)pins;
    return ESP_OK;
}

esp_err_t sensors_read(reading_t *out)
{
    if (pump_on && moisture < MAX_PCT) {
        moisture++;
    }

    reads_since_dry++;
    if (reads_since_dry >= READS_PER_DRY) {
        reads_since_dry = 0;
        if (!pump_on && moisture > 0) {
            moisture--;
        }
    }

    out->moisture_pct = moisture;
    out->light_pct = STUB_LIGHT_PCT;
    out->temp_c = STUB_TEMP_C;
    return ESP_OK;
}

esp_err_t pump_init(int gpio)
{
    (void)gpio;
    pump_on = false;
    return ESP_OK;
}

void pump_set(bool on)
{
    pump_on = on;
}