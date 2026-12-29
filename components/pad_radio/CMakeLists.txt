idf_component_register(SRCS "pad_radio.c"
                       INCLUDE_DIRS "include"
                       REQUIRES pad_core freertos
                       PRIV_REQUIRES esp_wifi esp_event esp_netif esp_timer nvs_flash)
