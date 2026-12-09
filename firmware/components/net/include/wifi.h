/*
 * wifi.h – Wi-Fi station that stays connected (from the L16 sample).
 *
 * Connects to CONFIG_WIFI_SSID and reconnects with exponential backoff
 * (0.5 s up to 30 s) whenever the link drops. Sets WIFI_UP in the network
 * event group while the device has an IP address. Started once by app_main.
 */
#pragma once
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#define WIFI_UP BIT0    /* set in the network event group while connected */

/* Start Wi-Fi and keep it connected. NVS must already be initialised.
 * Also creates the default event loop, so call it before mqtt_start(). */
void wifi_start(EventGroupHandle_t net_events);
