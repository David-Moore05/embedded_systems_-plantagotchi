# The firmware's main/ folder is on the include path only for config.h, so
# the bring-up app uses the same pin numbers as the firmware.
idf_component_register(SRCS "bringup.c"
                       PRIV_INCLUDE_DIRS "../../../main"
                       PRIV_REQUIRES drivers esp_driver_uart)
