idf_component_register(
    SRCS "editor.cpp" "projects.cpp" "md_parser.cpp" "md_editor.cpp" "frontmatter.cpp" "ws_structure.cpp" "project_config.cpp" "keymap.cpp" "binder_ui.cpp" "outliner_ui.cpp" "pocketscribe_nav.cpp" "inspector_ui.cpp" "dual_boot.cpp" "device_backup.cpp" "sleep_stats.cpp" "text_counts.cpp" "editor_ui_fmt.cpp" "editor_ui.cpp" "wifi_icon.c" "ps_icons.c" "ps_font_lexend_14.c" "ps_font_lexend_16.c" "ps_font_lexend_20.c" "ps_font_lexend_22.c" "ps_font_lexend_26.c" "ps_font_lexend_30.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "private_include"
    PRIV_REQUIRES display sd_card ble_keyboard kb_layout wifi_manager git_sync standby battery lvgl__lvgl fonts nvs_flash esp_app_format spi_flash esp_psram app_update esp_partition mbedtls bootloader_support
)

if(CONFIG_DRAFTLING_HAS_USB_MSC)
    idf_component_optional_requires(PRIVATE usb_msc)
endif()
