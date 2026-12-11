/*
 * wifi.c – Wi-Fi station with automatic reconnection (from the L16 sample).
 *
 * Everything here is driven by events from the default event loop. The
 * handlers must not block (they run in the event loop task), so a retry is
 * scheduled with a one-shot esp_timer rather than a delay.
 */
#include <string.h>
#include "wifi.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_log.h"
#include "sdkconfig.h"

#define BACKOFF_MIN_MS  500
#define BACKOFF_MAX_MS  30000   /* no retry ever waits longer than this (H8) */
#define BACKOFF_FACTOR  2
#define JITTER_PCT      25      /* each wait is moved by up to +/- this much */
#define PCT             100
#define US_PER_MS       1000

static const char *TAG = "wifi";
static EventGroupHandle_t events;
static esp_timer_handle_t retry_timer;
static uint32_t backoff_ms = BACKOFF_MIN_MS;

static void retry_cb(void *arg)
{
    esp_wifi_connect();
}

static void on_wifi(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *d = data;
        xEventGroupClearBits(events, WIFI_UP);
        /* exponential backoff with jitter: 0.5, 1, 2, 4 ... 30 s, +/- 25%,
         * so a building full of devices doesn't reconnect in lock-step */
        uint32_t spread = backoff_ms * JITTER_PCT / PCT;
        uint32_t wait = backoff_ms - spread + esp_random() % (2 * spread + 1);
        if (wait > BACKOFF_MAX_MS) wait = BACKOFF_MAX_MS;
        ESP_LOGW(TAG, "disconnected (reason %d), retry in %lu ms", d->reason, (unsigned long)wait);
        esp_timer_start_once(retry_timer, (uint64_t)wait * US_PER_MS);

        backoff_ms *= BACKOFF_FACTOR;
        if (backoff_ms > BACKOFF_MAX_MS) backoff_ms = BACKOFF_MAX_MS;
    }
}

static void on_ip(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    ip_event_got_ip_t *e = data;
    ESP_LOGI(TAG, "got IP " IPSTR, IP2STR(&e->ip_info.ip));
    backoff_ms = BACKOFF_MIN_MS;
    xEventGroupSetBits(events, WIFI_UP);
}

void wifi_start(EventGroupHandle_t net_events)
{
    events = net_events;
    const esp_timer_create_args_t targs = { .callback = retry_cb, .name = "wifi_retry" };
    ESP_ERROR_CHECK(esp_timer_create(&targs, &retry_timer));

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_ip, NULL, NULL));

    wifi_config_t cfg = { 0 };
    strlcpy((char *)cfg.sta.ssid, CONFIG_WIFI_SSID, sizeof cfg.sta.ssid);
    strlcpy((char *)cfg.sta.password, CONFIG_WIFI_PASSWORD, sizeof cfg.sta.password);
    cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;   /* refuse weaker networks */

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &cfg));
    ESP_ERROR_CHECK(esp_wifi_start());              /* -> WIFI_EVENT_STA_START */
}
