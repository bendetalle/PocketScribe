idf_component_register(
    SRCS "standby.cpp"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES nvs_flash esp_timer driver esp_driver_gpio ble_keyboard display lvgl__lvgl
)
