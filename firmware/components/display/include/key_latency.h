#pragma once

/*
 * Compile-gated debug key-to-ink latency profiler (RD-021 / BL-026).
 *
 * When CONFIG_DRAFTLING_KEY_LATENCY_PROFILER is disabled (the default for
 * all release builds), every function compiles to an empty inline no-op
 * with zero RAM and zero CPU overhead.
 *
 * When enabled on ESP32-S3 hardware, timestamps are recorded in
 * microseconds via esp_timer_get_time() and logged in milliseconds via
 * ESP_LOGI after each EPD BUSY wait completes:
 *   BLE/key arrival -> draw/flush entry -> SPI push done -> EPD BUSY done
 */

#include <stdint.h>

#if defined(CONFIG_DRAFTLING_KEY_LATENCY_PROFILER) && defined(ESP_PLATFORM)

#include <esp_log.h>
#include <esp_timer.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int64_t g_ps_key_lat_slots[3]; /* [0] input_us, [1] draw_us, [2] spi_us */

static inline void key_latency_mark_input(void)
{
    g_ps_key_lat_slots[0] = esp_timer_get_time();
    g_ps_key_lat_slots[1] = 0;
    g_ps_key_lat_slots[2] = 0;
}

static inline void key_latency_mark_draw_done(void)
{
    if (g_ps_key_lat_slots[0] > 0 && g_ps_key_lat_slots[1] == 0) {
        g_ps_key_lat_slots[1] = esp_timer_get_time();
    }
}

static inline void key_latency_mark_spi_done(void)
{
    if (g_ps_key_lat_slots[0] > 0 && g_ps_key_lat_slots[2] == 0) {
        g_ps_key_lat_slots[2] = esp_timer_get_time();
    }
}

static inline void key_latency_mark_busy_done(const char *tag, int full_refresh)
{
    int64_t *s = g_ps_key_lat_slots;
    if (s[0] <= 0) return;
    int64_t now = esp_timer_get_time();
    int64_t draw_us = (s[1] >= s[0]) ? (s[1] - s[0]) : 0;
    int64_t spi_us  = (s[2] >= s[1] && s[1] > 0) ? (s[2] - s[1]) : 0;
    int64_t busy_us = (s[2] > 0 && now >= s[2]) ? (now - s[2]) : 0;
    int64_t tot_us  = (now >= s[0]) ? (now - s[0]) : 0;
    ESP_LOGI(tag ? tag : "KeyLat",
             "%s total=%.2f ms (draw=%.2f spi=%.2f busy=%.2f)",
             full_refresh ? "FULL" : "FAST",
             (double)tot_us / 1000.0,
             (double)draw_us / 1000.0,
             (double)spi_us / 1000.0,
             (double)busy_us / 1000.0);
    s[0] = s[1] = s[2] = 0;
}

#ifdef __cplusplus
}
#endif

#else /* Disabled: zero-overhead inline no-ops */

#ifdef __cplusplus
extern "C" {
#endif

static inline void key_latency_mark_input(void) {}
static inline void key_latency_mark_draw_done(void) {}
static inline void key_latency_mark_spi_done(void) {}
static inline void key_latency_mark_busy_done(const char *tag, int full_refresh)
{
    (void)tag;
    (void)full_refresh;
}

#ifdef __cplusplus
}
#endif

#endif /* CONFIG_DRAFTLING_KEY_LATENCY_PROFILER && ESP_PLATFORM */
