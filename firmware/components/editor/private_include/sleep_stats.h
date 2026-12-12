#pragma once

/* sleep_stats.h -- Zero-power white-background Sleep Stats Screen (US-015).
 *
 * Replaces the blank white wipe in pre_sleep_autosave() with a minimalist,
 * high-whitespace (>90% white) E-Ink stats screen rendered directly via
 * display_clear(0xFF) + display_set_pixel(x, y, 0x00) before
 * display_full_refresh(). Zero LVGL allocations, zero keystroke-path overhead,
 * and 100% host ASan/UBSan testable.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#include <string>

namespace pocketscribe {

struct SleepStatsData {
    std::string project_label;
    std::string active_scene;
    uint32_t    active_scene_words  = 0;
    uint32_t    active_scene_target = 0;
    uint64_t    project_words       = 0;
    uint64_t    project_target      = 0;
    uint32_t    scene_count         = 0;
    uint32_t    draft_count         = 0;
    uint32_t    revise_count        = 0;
    uint32_t    done_count          = 0;
    int         battery_pct         = -1; /* 0..100, or -1 if unavailable */
};

typedef void (*SleepStatsClearFn)(uint8_t color, void *ctx);
typedef void (*SleepStatsPixelFn)(uint16_t x, uint16_t y, uint8_t color, void *ctx);

/* Format an integer with thousands commas (e.g. 14280 -> "14,280"). */
std::string sleep_stats_format_number(uint64_t value);

/* Collect active project & word-count stats from .pocketscribe/config.json and
 * .pocketscribe/index.json (with optional ws-structure.md folder target fallback).
 * Gracefully handles missing/empty/corrupt files. */
SleepStatsData sleep_stats_collect(const std::string &project_root,
                                   const std::string &project_name,
                                   const std::string &last_rel_file,
                                   int battery_pct);

/* Map a logical canvas pixel (lx, ly) to physical display coordinates (px, py)
 * for rotate_deg in {0, 90, 180, 270} matching lvgl_port.cpp. Returns false if
 * (lx, ly) or the mapped point is out of bounds. */
bool sleep_stats_map_pixel(int lx, int ly, int phys_w, int phys_h,
                           int rotate_deg, uint16_t *out_px, uint16_t *out_py);

/* Render the minimalist white-background Sleep Stats Screen into any 1-bit
 * framebuffer via clear_fn(0xFF) and pixel_fn(px, py, 0x00).
 * phys_w / phys_h are the unrotated, margin-shrunk logical display bounds
 * (DISPLAY_LOGICAL_WIDTH x DISPLAY_LOGICAL_HEIGHT); rotate_deg is
 * DISPLAY_ROTATE_EFFECTIVE (0, 90, 180, or 270). Adapts cleanly to both
 * landscape and portrait geometries and never writes outside [0, phys_w) x [0, phys_h). */
void sleep_stats_render(const SleepStatsData &stats,
                        int phys_w, int phys_h,
                        SleepStatsClearFn clear_fn,
                        SleepStatsPixelFn pixel_fn,
                        void *ctx,
                        int rotate_deg = 0);

} /* namespace pocketscribe */
#endif /* __cplusplus */
