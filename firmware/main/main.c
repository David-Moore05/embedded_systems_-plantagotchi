/*
 * main.c – Starts the Plantagotchi.
 *
 * app_main follows the start-up order in docs/05-architecture.md. Steps that
 * aren't written yet are marked TODO and filled in as each area is done.
 */
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "nvs_flash.h"
#include "esp_err.h"
#include "config.h"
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

    /* 2. Queues, mailboxes and the event group (TODO: move to app_queues.c) */
    EventGroupHandle_t net_events = xEventGroupCreate();
    QueueHandle_t cmd_q = xQueueCreate(CMD_QUEUE_LEN, sizeof(mqtt_cmd_t));
    configASSERT(net_events && cmd_q);

    /* 3. Drivers: sensors, LCD, RGB LED, pump off (TODO: needs the pins) */

    /* 4. Tasks, pinned to their cores (TODO: task skeletons) */

    /* 5. Network. Control doesn't depend on it. */
    wifi_start(net_events);
    mqtt_start(net_events, cmd_q);

    /* 6. Tick timer, last, so ctrl gets no tick before everything exists (TODO) */
}
