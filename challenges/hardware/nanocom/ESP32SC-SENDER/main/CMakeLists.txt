idf_component_register(SRCS "global_state.c" "commands.c" "sender_main.c" "clock.c" "state.c" "core.c" "crypto.c" "memory.c"
                    PRIV_REQUIRES nvs_flash esp_event esp_netif esp_wifi esp_driver_gpio esp_driver_gptimer
                    INCLUDE_DIRS ".")
