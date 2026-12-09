idf_component_register(SRCS "wifi.c" "mqtt.c"
                       INCLUDE_DIRS "include"
                       REQUIRES freertos
                       PRIV_REQUIRES esp_wifi esp_netif esp_event esp_timer mqtt)
