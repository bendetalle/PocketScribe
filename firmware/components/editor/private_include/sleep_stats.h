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

    /* Extended telemetry (RD-014 / BL-014) */
    int64_t     session_delta       = 0;  /* words added/removed since last baseline */
    bool        has_session_delta   = false;
    bool        has_history         = false;
    bool        has_today           = false;
    int64_t     today_net           = 0;
    uint64_t    today_added         = 0;
    uint32_t    streak_days         = 0;
    uint32_t    total_active_days   = 0;
    std::string last_history_date;
};

typedef void (*SleepStatsClearFn)(uint8_t color, void *ctx);
typedef void (*SleepStatsPixelFn)(uint16_t x, uint16_t y, uint8_t color, void *ctx);

/* Format an integer with thousands commas (e.g. 14280 -> "14,280"). */
std::string sleep_stats_format_number(uint64_t value);

/* Locate Word-Smith ws-history.md in priority order:
 * 1) <project_root>/ws-history.md
 * 2) <project_root>/Word-Smith/ws-history.md
 * 3) <parent(project_root)>/Word-Smith/ws-history.md
 * Sets *out_exists if non-null. Returns candidate path. */
std::string sleep_stats_find_history_file(const std::string &project_root,
                                          bool *out_exists = nullptr);

/* Persist the baseline word count in <project_root>/.pocketscribe/sleep_state.json
 * so subsequent Git pulls do not inflate session_delta. */
bool sleep_stats_reset_baseline(const std::string &project_root, uint64_t words);

/* Collect active project & word-count stats from .pocketscribe/config.json,
 * .pocketscribe/index.json, and optional Word-Smith/ws-history.md.
 * Read-only; today_ymd ("YYYY-MM-DD") may be empty when RTC/SNTP is unset. */
SleepStatsData sleep_stats_collect(const std::string &project_root,
                                   const std::string &project_name,
                                   const std::string &last_rel_file,
                                   int battery_pct,
                                   const std::string &today_ymd = "");

/* Refresh active file in index.json, compute session delta against
 * .pocketscribe/sleep_state.json, update baseline, and atomically update
 * Word-Smith/ws-history.md if present and today_ymd is valid (year >= 2020).
 * Gracefully skips ws-history.md when absent. */
SleepStatsData sleep_stats_commit_session(const std::string &project_root,
                                          const std::string &project_name,
                                          const std::string &last_rel_file,
                                          int battery_pct,
                                          const std::string &today_ymd = "");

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
