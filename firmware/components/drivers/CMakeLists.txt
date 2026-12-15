# drivers – thin wrappers over the ESP-IDF drivers for each part.
# Headers only for now; each .c file is added as its driver is written.
idf_component_register(SRCS "tick.c"
                       INCLUDE_DIRS "."
                       REQUIRES logic esp_driver_i2c esp_driver_gptimer)
