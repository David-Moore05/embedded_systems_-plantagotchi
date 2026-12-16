# drivers – thin wrappers over the ESP-IDF drivers for each part.
# Each .c file is added here as its driver is written.
idf_component_register(SRCS "lcd.c" "faces.c" "screen.c" "sensors.c" "pump.c" "speaker.c" "tick.c"
                       INCLUDE_DIRS "."
                       REQUIRES logic esp_adc esp_driver_gpio esp_driver_ledc esp_driver_gptimer esp_timer)
