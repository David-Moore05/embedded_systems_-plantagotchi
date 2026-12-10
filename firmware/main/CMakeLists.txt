idf_component_register(SRCS "main.c" "app_queues.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES net logic nvs_flash)
