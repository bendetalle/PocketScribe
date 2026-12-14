#pragma once

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Crisp 16x16 1-bit (LV_COLOR_FORMAT_I1) icons for PocketScribe's E-Ink UI.
 * Palette: bit 0 = transparent, bit 1 = opaque black. */
extern const lv_image_dsc_t ps_icon_project;
extern const lv_image_dsc_t ps_icon_folder_closed;
extern const lv_image_dsc_t ps_icon_folder_open;
extern const lv_image_dsc_t ps_icon_scene;
extern const lv_image_dsc_t ps_icon_sync_on;
extern const lv_image_dsc_t ps_icon_sync_off;
extern const lv_image_dsc_t ps_icon_battery;
extern const lv_image_dsc_t ps_icon_kbd;

/* 96x72 1-bit (LV_COLOR_FORMAT_I1) minimalist keycap + folded page
 * emblem and 392x47 Montserrat PocketScribe wordmark for PocketScribe's
 * boot loading screen (RD-009 / US-035). */
extern const lv_image_dsc_t ps_emblem_boot;
extern const lv_image_dsc_t ps_wordmark_boot;

#ifdef __cplusplus
}
#endif
