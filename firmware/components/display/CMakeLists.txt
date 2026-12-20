idf_component_register(
    SRCS "display_xteink_epd.cpp" "display_margins.cpp" "display_orientation.cpp" "display_flip.cpp" "display_scale.cpp" "display_refresh_mode.cpp" "epd_ssd1677_quick.cpp" "epd_uc8179_quick.cpp" "display_type.cpp" "display_panel.cpp" "lvgl_port.cpp"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES driver esp_driver_gpio esp_driver_spi esp_lcd esp_timer lvgl__lvgl nvs_flash
)

idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
target_sources(${lvgl_lib} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/lv_mem_psram.c")
target_link_libraries(${lvgl_lib} PRIVATE idf::esp_hw_support)

target_sources(${lvgl_lib} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/lv_rtl_line_width.c")
idf_build_set_property(LINK_OPTIONS "-Wl,--wrap=lv_text_get_line_width" APPEND)

target_sources(${lvgl_lib} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/lv_wrap_spaces.c")
idf_build_set_property(LINK_OPTIONS "-Wl,--wrap=lv_text_get_next_line" APPEND)
idf_build_set_property(LINK_OPTIONS "-Wl,--wrap=lv_text_get_size_attributes" APPEND)

target_sources(${lvgl_lib} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/lv_glyph_aa.c")
idf_build_set_property(LINK_OPTIONS "-Wl,--wrap=lv_font_get_glyph_bitmap_internal" APPEND)
