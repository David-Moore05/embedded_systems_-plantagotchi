/*
 * mqtt.c – MQTT client: connection, last will, status and incoming commands
 * (from the L16 sample).
 *
 * The event handler runs in the MQTT client's own task, so it only copies
 * each command into cmd_q and returns; the cmd task does the parsing.
 */
#include <stdatomic.h>
#include <string.h>
#include "mqtt.h"
#include "mqtt_client.h"
#include "esp_event.h"
#include "esp_netif.h"          /* IP_EVENT: the client starts on the first IP address */
#include "esp_log.h"
#include "wifi.h"               /* WIFI_UP */

#define TOPIC_STATUS    MQTT_TOPIC_ROOT "/status"
#define TOPIC_CMD       MQTT_TOPIC_ROOT "/cmd"
#define STATUS_ONLINE   "online"
#define STATUS_OFFLINE  "offline"
#define QOS_CMD         1
#define QOS_STATUS      1
#define RETAIN          1
#define LEN_FROM_STRING 0       /* tells esp-mqtt to use strlen() on the payload */
#define KEEPALIVE_S     30

static const char *TAG = "mqtt";
static esp_mqtt_client_handle_t client;
static EventGroupHandle_t events;
static QueueHandle_t commands;

static void on_mqtt(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    esp_mqtt_event_handle_t e = data;
    switch ((esp_mqtt_event_id_t)id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "connected");
        esp_mqtt_client_subscribe(client, TOPIC_CMD, QOS_CMD);
        esp_mqtt_client_publish(client, TOPIC_STATUS, STATUS_ONLINE, LEN_FROM_STRING, QOS_STATUS, RETAIN);
        xEventGroupSetBits(events, MQTT_UP);
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "disconnected (the client reconnects by itself)");
        xEventGroupClearBits(events, MQTT_UP);
        break;
    case MQTT_EVENT_DATA: {
        /* topic and data are NOT null-terminated: copy into our own buffer */
        mqtt_cmd_t cmd = { 0 };
        int n = e->data_len < MQTT_CMD_MAX_LEN - 1 ? e->data_len : MQTT_CMD_MAX_LEN - 1;
        memcpy(cmd.text, e->data, n);
        if (xQueueSend(commands, &cmd, 0) != pdTRUE) ESP_LOGW(TAG, "command dropped");
        break;
    }
    default:
        break;
    }
}

/* Start the client on the first IP address. After that it reconnects by itself.
 * Two callers can race here, so the flag is atomic: only the first one starts. */
static void on_first_ip(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    static atomic_bool started;
    if (atomic_exchange(&started, true)) return;
    ESP_ERROR_CHECK(esp_mqtt_client_start(client));
}

void mqtt_start(EventGroupHandle_t net_events, QueueHandle_t cmd_q)
{
    events = net_events;
    commands = cmd_q;

    esp_mqtt_client_config_t cfg = {
        .broker.address.uri = CONFIG_BROKER_URI,
        .session.keepalive = KEEPALIVE_S,
        .session.last_will = {                  /* the broker publishes this if we vanish */
            .topic = TOPIC_STATUS,
            .msg = STATUS_OFFLINE,
            .qos = QOS_STATUS,
            .retain = RETAIN,
        },
    };
    client = esp_mqtt_client_init(&cfg);
    ESP_ERROR_CHECK(esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, on_mqtt, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_first_ip, NULL, NULL));

    /* If Wi-Fi already has an IP, the event above has been missed: start now. */
    if (xEventGroupGetBits(events) & WIFI_UP) on_first_ip(NULL, IP_EVENT, IP_EVENT_STA_GOT_IP, NULL);
}

bool mqtt_publish(const char *topic, const char *payload, int qos, bool retain)
{
    /* events is NULL until mqtt_start() runs. mqtt_pub and stats start before
     * the network, and ctrl's boot event can reach mqtt_pub that early. */
    if (events == NULL || !(xEventGroupGetBits(events) & MQTT_UP)) return false;
    return esp_mqtt_client_publish(client, topic, payload, LEN_FROM_STRING, qos, retain) >= 0;
}
