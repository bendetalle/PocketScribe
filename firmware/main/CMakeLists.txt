set(MAIN_PRIV_REQS display sd_card ble_keyboard editor wifi_manager git_sync standby battery nvs_flash bt esp_hid driver esp_driver_gpio esp_driver_spi esp_driver_i2c esp_event esp_pm)

idf_component_register(
    SRCS "main.cpp" "power_sleep.cpp"
    INCLUDE_DIRS "."
    PRIV_REQUIRES ${MAIN_PRIV_REQS}
)

if(CONFIG_DRAFTLING_HAS_USB_MSC)
    idf_component_optional_requires(PRIVATE usb_msc)
endif()
