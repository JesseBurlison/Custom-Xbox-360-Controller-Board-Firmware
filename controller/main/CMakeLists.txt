idf_component_register(SRCS "main.c" "inputs.c" "link.c" "ring.c" "rumble.c" "settings.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES pad_core pad_radio xinput_usb ws2812
                                     esp_driver_gpio esp_driver_spi esp_driver_ledc
                                     esp_timer esp_wifi nvs_flash)
