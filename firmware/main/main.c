/*
 * main.c – Starts the Plantagotchi.
 *
 * app_main follows the start-up order in docs/05-architecture.md. Steps that
 * aren't written yet are marked TODO and filled in as each area is done.
 */
#include "nvs_flash.h"
#include "esp_err.h"
#include "app_queues.h"
#include "tasks.h"
#include "config.h"
#include "tick.h"
#include "wifi.h"
#include "mqtt.h"

/* Wi-Fi keeps calibration data in NVS, so it must be ready first. */
static void nvs_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
}

void app_main(void)
{
    /* 1. NVS */
    nvs_init();

    /* 2. Queues, mailboxes and the event group */
    app_queues_init();

    /* 3. Drivers: sensors, LCD, speaker, pump off (TODO: needs the pins) */

    /* 4. Tasks, pinned to their cores. ctrl's handle goes to the tick timer
     * in step 6. */
    TaskHandle_t ctrl = ctrl_task_start();
    display_task_start();
    TaskHandle_t stats = stats_task_start();
    cmd_task_start(stats);
    mqtt_pub_task_start();

    /* 5. Network. Control doesn't depend on it. */
    wifi_start(net_events);
    mqtt_start(net_events, cmd_q);

    /* 6. Tick timer, last, so ctrl gets no tick before everything exists */
    ESP_ERROR_CHECK(tick_init(CTRL_PERIOD_MS, ctrl));
}
