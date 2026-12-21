/* PocketScribe — Xteink X4 Classic pre-sleep autosave & teardown.
 *
 * Extracted from main.cpp (US-083 / RD-026) so app_main() stays focused on
 * board bring-up while deep-sleep ordering invariants remain isolated.
 */

#include "power_sleep.h"

#include <esp_log.h>
#include <driver/gpio.h>

#include "sdkconfig.h"
#include "app_config.h"
#include "battery.h"
#include "display.h"
#include "display_flip.h"
#include "display_orientation.h"
#include "display_scale.h"
#include "editor_ui.h"
#include "lvgl_port.h"
#include "sd_card.h"
#if defined(CONFIG_DRAFTLING_HAS_USB_MSC)
#include "usb_msc.h"
#endif

static const char *TAG = "PowerSleep";

static void pre_sleep_autosave(bool lvgl_locked)
{
    ESP_LOGI(TAG, "Pre-sleep: autosave + Sleep Stats screen");
    bool msc_was_active = false;
#if defined(CONFIG_DRAFTLING_HAS_USB_MSC)
    if (usb_msc_get_mode() != USB_MSC_MODE_OFF) {
        msc_was_active = true;
        usb_msc_set_mode(USB_MSC_MODE_OFF);
    }
#endif
    if (msc_was_active) {
        ESP_LOGW(TAG, "USB MSC was active before sleep -- skipping FatFs writes "
                      "to avoid corrupting stale FAT caches");
        display_clear(0xFF);
        display_full_refresh();
        return;
    }
    if (!lvgl_locked) {
        ESP_LOGW(TAG, "pre_sleep: LVGL lock not acquired in 5 s, skipping FatFs/LVGL ops");
        return;
    }
    editor_ui_save_all_docs();
    editor_ui_render_sleep_stats(DISPLAY_LOGICAL_WIDTH, DISPLAY_LOGICAL_HEIGHT,
                                 DISPLAY_ROTATE_EFFECTIVE,
                                 battery_read_percent(),
                                 display_clear, display_set_pixel);
    display_full_refresh();
}

void pre_sleep_xteink_x4_classic_deinit(void)
{
    ESP_LOGI(TAG, "Pre-sleep: Xteink X4 Classic peripheral teardown");
    /* Acquire once and hold continuously through autosave, Sleep Stats,
     * SD teardown, display sleep prepare, and esp_deep_sleep_start(). */
    bool locked = draftling_lvgl_port_lock(5000);
    if (!locked) {
        ESP_LOGW(TAG, "pre_sleep: LVGL lock not acquired in 5 s");
    }
    pre_sleep_autosave(locked);
    (void)sd_card_deinit();
    display_deep_sleep_prepare();
    gpio_deep_sleep_hold_en();
}
