idf_component_register(SRCS "solve.c" "command_state.c" "pins_state.c" "receiver.c"
                    PRIV_REQUIRES nvs_flash esp_event esp_netif esp_wifi esp_driver_gpio
                    INCLUDE_DIRS ".")
