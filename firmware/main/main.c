/*
 * main.c – Starts the Plantagotchi.
 *
 * For now it only brings up the network (Wi-Fi and MQTT, from the L16
 * sample). Queues, drivers, tasks and the tick timer are added here as they
 * are written, in the order in docs/05-architecture.md ("Start-up order").
 */
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"
#include "nvs_flash.h"
#include "esp_err.h"
#include "wifi.h"
#include "mqtt.h"

#define CMD_QUEUE_LEN 4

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
    nvs_init();

    EventGroupHandle_t net_events = xEventGroupCreate();
    QueueHandle_t cmd_q = xQueueCreate(CMD_QUEUE_LEN, sizeof(mqtt_cmd_t));
    configASSERT(net_events && cmd_q);

    wifi_start(net_events);
    mqtt_start(net_events, cmd_q);
}
