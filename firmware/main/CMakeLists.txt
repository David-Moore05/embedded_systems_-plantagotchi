idf_component_register(SRCS "main.c" "app_queues.c" "stub_drivers.c"
                            "tasks/ctrl_task.c" "tasks/display_task.c" "tasks/cmd_task.c"
                            "tasks/mqtt_pub_task.c" "tasks/stats_task.c"
                       INCLUDE_DIRS "." "tasks"
                       PRIV_REQUIRES net logic protocol drivers nvs_flash esp_timer)
