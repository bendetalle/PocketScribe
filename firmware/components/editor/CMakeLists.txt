idf_component_register(
    SRCS "editor.cpp" "projects.cpp" "md_parser.cpp" "md_editor.cpp" "frontmatter.cpp" "ws_structure.cpp" "project_config.cpp" "keymap.cpp" "binder_ui.cpp" "outliner_ui.cpp" "pocketscribe_nav.cpp" "inspector_ui.cpp" "dual_boot.cpp" "sleep_stats.cpp" "editor_ui.cpp" "wifi_icon.c" "ps_icons.c" "ps_font_lexend_14.c" "ps_font_lexend_16.c" "ps_font_lexend_20.c" "ps_font_lexend_22.c" "ps_font_lexend_26.c" "ps_font_lexend_30.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "private_include"
    PRIV_REQUIRES display sd_card ble_keyboard kb_layout wifi_manager git_sync standby battery lvgl__lvgl fonts nvs_flash esp_app_format spi_flash esp_psram app_update esp_partition
)

# Kconfig-conditional REQUIRES must use idf_component_optional_requires()
# after register: CONFIG_* is empty during the early-expansion pass that
# builds the requires graph.
if(CONFIG_DRAFTLING_HAS_USB_HOST)
    idf_component_optional_requires(PRIVATE usb_kbd)
endif()

if(CONFIG_DRAFTLING_HAS_TAB5_KBD)
    idf_component_optional_requires(PRIVATE tab5_kbd)
endif()
if(CONFIG_DRAFTLING_HAS_MATRIX_KBD)
    idf_component_optional_requires(PRIVATE matrix_kbd)
endif()

if(CONFIG_DRAFTLING_HAS_USB_MSC)
    idf_component_optional_requires(PRIVATE usb_msc)
endif()

if(CONFIG_KB_LAYOUT_ENABLE_VI OR CONFIG_KB_LAYOUT_ENABLE_KO OR
   CONFIG_KB_LAYOUT_ENABLE_JA OR CONFIG_KB_LAYOUT_ENABLE_ZH OR
   CONFIG_KB_LAYOUT_ENABLE_TA99 OR CONFIG_KB_LAYOUT_ENABLE_TA_TW OR
   CONFIG_KB_LAYOUT_ENABLE_TA_TV OR CONFIG_KB_LAYOUT_ENABLE_BN_NJ OR
   CONFIG_KB_LAYOUT_ENABLE_TE_RTS OR CONFIG_KB_LAYOUT_ENABLE_TE_PO OR
   CONFIG_KB_LAYOUT_ENABLE_TE_AP)
    idf_component_optional_requires(PRIVATE ime)
endif()

if(CONFIG_DRAFTLING_HAS_KERMIT)
    idf_component_optional_requires(PRIVATE kermit)
endif()

if(CONFIG_DRAFTLING_HAS_FW_UPDATE)
    idf_component_optional_requires(PRIVATE fw_update)
endif()

if(CONFIG_DRAFTLING_HAS_WIFI_FILE_SERVER)
    idf_component_optional_requires(PRIVATE wifi_file_server)
endif()
