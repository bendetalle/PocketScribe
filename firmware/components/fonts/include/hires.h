#pragma once

/*
 * Hi-res UI font set for LVGL (Hack v3.003 Regular + Greybeard Hebrew subset),
 * slots 11 / 14 / 16 / 18.
 *
 * Slot -> Hack pixel size -> line_height -> monospace cell width:
 *   hires_11: 19 px, line_height 23, cell 11
 *   hires_14: 21 px, line_height 26, cell 13
 *   hires_16: 25 px, line_height 30, cell 15
 *   hires_18: 28 px, line_height 34, cell 17
 *
 * Hack license: MIT + Bitstream Vera (https://github.com/source-foundry/Hack)
 * Greybeard license: MIT (https://github.com/flowchartsman/greybeard)
 */

#include "lvgl.h"
#include "sdkconfig.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const lv_font_t hires_11;
extern const lv_font_t hires_14;
extern const lv_font_t hires_16;
extern const lv_font_t hires_18;

#ifdef CONFIG_KB_LAYOUT_ENABLE_UA
extern const lv_font_t hires_cyrillic_11;
extern const lv_font_t hires_cyrillic_14;
extern const lv_font_t hires_cyrillic_16;
extern const lv_font_t hires_cyrillic_18;
#endif

#ifdef CONFIG_KB_LAYOUT_ENABLE_HE
extern const lv_font_t hires_hebrew_11;
extern const lv_font_t hires_hebrew_14;
extern const lv_font_t hires_hebrew_16;
extern const lv_font_t hires_hebrew_18;
#endif

#ifdef CONFIG_DRAFTLING_HAS_LATIN_EXT_A
extern const lv_font_t hires_latina_11;
extern const lv_font_t hires_latina_14;
extern const lv_font_t hires_latina_16;
extern const lv_font_t hires_latina_18;
#endif

#ifdef CONFIG_DRAFTLING_HAS_LATIN_EXT_X
extern const lv_font_t hires_latinx_11;
extern const lv_font_t hires_latinx_14;
extern const lv_font_t hires_latinx_16;
extern const lv_font_t hires_latinx_18;
#endif

void hires_init(void);

#ifdef __cplusplus
}
#endif
