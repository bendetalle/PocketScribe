/*
 * Hi-res font set: runtime fallback router (Hack typeface, slots 11/14/16/18).
 *
 *   base --> hires_NN_ext (router)
 *        --> hires_hebrew_NN   --> hires_NN_he_next (router)   [Hebrew]
 *        --> hires_latina_NN   --> hires_NN_la_next (router)   [Latin Extended-A]
 *        --> hires_latinx_NN   --> hires_NN_lx_next (router)   [Latin Extended-X]
 *        --> hires_cyrillic_NN                                 [Ukrainian]
 */

#include "lvgl.h"
#include "font_slots.h"
#include "sdkconfig.h"
#include "hires.h"

#ifdef CONFIG_DRAFTLING_HAS_LATIN_EXT_X
#define HAS_LATINX 1
#endif

static bool router_get_glyph_dsc(const lv_font_t *font,
                                 lv_font_glyph_dsc_t *dsc,
                                 uint32_t letter,
                                 uint32_t letter_next)
{
    LV_UNUSED(font);
    LV_UNUSED(dsc);
    LV_UNUSED(letter);
    LV_UNUSED(letter_next);
    return false;
}

static const void *router_get_glyph_bitmap(lv_font_glyph_dsc_t *dsc,
                                           lv_draw_buf_t *draw_buf)
{
    LV_UNUSED(dsc);
    LV_UNUSED(draw_buf);
    return NULL;
}

#define ROUTER(name, lh, bl)                                  \
    lv_font_t name = {                                        \
        .get_glyph_dsc    = router_get_glyph_dsc,             \
        .get_glyph_bitmap = router_get_glyph_bitmap,          \
        .line_height      = (lh),                             \
        .base_line        = (bl),                             \
        .subpx            = LV_FONT_SUBPX_NONE,               \
        .underline_position  = -1,                            \
        .underline_thickness = 1,                             \
        .dsc              = NULL,                             \
        .fallback         = NULL,                             \
        .user_data        = NULL,                             \
    }

ROUTER(hires_11_ext, 23, 5);
ROUTER(hires_14_ext, 26, 6);
ROUTER(hires_16_ext, 30, 6);
ROUTER(hires_18_ext, 34, 7);

ROUTER(hires_11_he_next, 23, 5);
ROUTER(hires_14_he_next, 26, 6);
ROUTER(hires_16_he_next, 30, 6);
ROUTER(hires_18_he_next, 34, 7);

ROUTER(hires_11_lx_next, 23, 5);
ROUTER(hires_14_lx_next, 26, 6);
ROUTER(hires_16_lx_next, 30, 6);
ROUTER(hires_18_lx_next, 34, 7);

ROUTER(hires_11_la_next, 23, 5);
ROUTER(hires_14_la_next, 26, 6);
ROUTER(hires_16_la_next, 30, 6);
ROUTER(hires_18_la_next, 34, 7);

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

#ifdef HAS_LATINX
extern const lv_font_t hires_latinx_11;
extern const lv_font_t hires_latinx_14;
extern const lv_font_t hires_latinx_16;
extern const lv_font_t hires_latinx_18;
#endif

typedef struct {
    const lv_font_t *base;
    lv_font_t *ext;
    lv_font_t *he_next;
    lv_font_t *la_next;
    lv_font_t *lx_next;
    const lv_font_t *hebrew;
    const lv_font_t *latina;
    const lv_font_t *latinx;
    const lv_font_t *cyrillic;
} slot_chain_t;

#ifdef CONFIG_KB_LAYOUT_ENABLE_HE
#define HE(n) &hires_hebrew_##n
#else
#define HE(n) NULL
#endif
#ifdef CONFIG_DRAFTLING_HAS_LATIN_EXT_A
#define LA(n) &hires_latina_##n
#else
#define LA(n) NULL
#endif
#ifdef HAS_LATINX
#define LX(n) &hires_latinx_##n
#else
#define LX(n) NULL
#endif
#ifdef CONFIG_KB_LAYOUT_ENABLE_UA
#define CY(n) &hires_cyrillic_##n
#else
#define CY(n) NULL
#endif

#define SLOT(n) { &hires_##n, &hires_##n##_ext, &hires_##n##_he_next, &hires_##n##_la_next, \
                  &hires_##n##_lx_next, HE(n), LA(n), LX(n), CY(n) }

#define SLOT_ENTRY(n) SLOT(n),
static const slot_chain_t s_slots[] = {
    DRAFTLING_HIRES_SLOTS(SLOT_ENTRY)
};

void hires_init(void)
{
    for (size_t i = 0; i < sizeof(s_slots) / sizeof(s_slots[0]); i++) {
        const slot_chain_t *c = &s_slots[i];
        lv_font_t *tail = c->ext;
        if (c->hebrew) { tail->fallback = c->hebrew; tail = c->he_next; }
        if (c->latina) { tail->fallback = c->latina; tail = c->la_next; }
        if (c->latinx) { tail->fallback = c->latinx; tail = c->lx_next; }
        if (c->cyrillic) tail->fallback = c->cyrillic;
    }
}
