# drivers – thin wrappers over the ESP-IDF drivers for each part.
# Each .c file is added here as its driver is written.
idf_component_register(SRCS "sensors.c" "sensor_math.c"
                       INCLUDE_DIRS "."
                       REQUIRES logic esp_driver_i2c
                       PRIV_REQUIRES esp_adc)
