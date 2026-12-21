/* PocketScribe — Xteink X4 Classic (X4 v2) ESP32-S3 Firmware Entrypoint.
 *
 * Upstream Draftling multi-board bring-up (~25 other hardware models) was
 * pruned in RD-023 (see docs/ARCHITECTURE.md for provenance).
 */

#include <inttypes.h>
#include <stdio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_log.h>
#include <esp_pm.h>
#include <esp_sleep.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <nvs_flash.h>
#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include <driver/rtc_io.h>

#include "sdkconfig.h"
#include "app_config.h"
#include "battery.h"
#include "ble_keyboard.h"
#include "display.h"
#include "display_flip.h"
#include "display_margins.h"
#include "display_orientation.h"
#include "display_refresh_mode.h"
#include "display_scale.h"
#include "display_type.h"
#include "editor.h"
#include "editor_ui.h"
#include "git_sync.h"
#include "lvgl_port.h"
#include "sd_card.h"
#include "standby.h"
#include "wifi_manager.h"
#if defined(CONFIG_DRAFTLING_HAS_USB_MSC)
#include "usb_msc.h"
#endif

static const char *TAG = "PocketScribe";

/* Press and release one synthetic HID key, used by the X4 hardware buttons. */
static void inject_key(uint8_t keycode)
{
    kb_event_t ev = {};
    ev.keycode = keycode;
    ev.pressed = true;
    editor_ui_handle_key(&ev);
    ev.pressed = false;
    editor_ui_handle_key(&ev);
}

/* ---- Pre-sleep autosave, Sleep Stats screen & peripheral teardown ---- */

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

static void pre_sleep_xteink_x4_classic_deinit(void)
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

/* ---- Xteink X4 Classic hardware button pollers ----
 *
 * Power (GPIO3, deep-sleep wake): short = F1 (Menu), 2 s hold = deep sleep.
 * Up    (GPIO0, BTN_LEFT_PIN):    short = Up,        2 s hold = forget BLE keyboards.
 * Down / Left / Right / Enter / Esc: single-click navigation keys.
 * Debounce: 5 consecutive 30 ms samples to reject EPD boost transients.
 */
#define BTN_POLL_PERIOD_MS         30
#define BTN_LONG_PRESS_MS          2000
#define BTN_LONG_PRESS_TICKS       (BTN_LONG_PRESS_MS / BTN_POLL_PERIOD_MS)
#define XTEINK_X4C_DEBOUNCE_SAMPLES 5

typedef struct {
    bool down;
    int  stable;
    int  hold;
    bool long_fired;
} btn_state_t;

typedef enum { BTN_EV_NONE, BTN_EV_SHORT, BTN_EV_LONG } btn_event_t;

static btn_event_t btn_update(btn_state_t *b, bool raw_down,
                              int samples, int long_ticks)
{
    if (raw_down == b->down) {
        b->stable = 0;
        if (b->down && long_ticks > 0 && !b->long_fired && ++b->hold >= long_ticks) {
            b->long_fired = true;
            return BTN_EV_LONG;
        }
        return BTN_EV_NONE;
    }
    if (++b->stable < samples) return BTN_EV_NONE;
    b->stable = 0;
    b->down = raw_down;
    bool was_long = b->long_fired;
    b->hold = 0;
    b->long_fired = false;
    return (!b->down && !was_long) ? BTN_EV_SHORT : BTN_EV_NONE;
}

typedef struct { int pin; uint8_t keycode; } btn_key_t;

static void btn_keys_poll(const btn_key_t *keys, btn_state_t *st,
                          int n, int samples)
{
    for (int i = 0; i < n; i++) {
        bool raw_down = gpio_get_level((gpio_num_t)keys[i].pin) == 0;
        if (btn_update(&st[i], raw_down, samples, 0) == BTN_EV_SHORT)
            inject_key(keys[i].keycode);
    }
}

static void xteink_x4_classic_power_key_poll_cb(void *arg)
{
    (void)arg;
    static btn_state_t st;
    bool raw_down = gpio_get_level((gpio_num_t)WAKEUP_GPIO_NUM) == 0;
    switch (btn_update(&st, raw_down, XTEINK_X4C_DEBOUNCE_SAMPLES,
                       BTN_LONG_PRESS_TICKS)) {
    case BTN_EV_LONG:
        ESP_LOGI(TAG, "X4 Classic Power button: 2 s long press -- "
                      "requesting deep sleep (GPIO%d)", WAKEUP_GPIO_NUM);
        editor_ui_request_sleep();
        break;
    case BTN_EV_SHORT:
        inject_key(KB_KEY_F1);
        break;
    default:
        break;
    }
}

static void xteink_x4_classic_nav_poll_cb(void *arg)
{
    (void)arg;
    static btn_state_t up_st;
    switch (btn_update(&up_st, gpio_get_level((gpio_num_t)BTN_LEFT_PIN) == 0,
                       XTEINK_X4C_DEBOUNCE_SAMPLES, BTN_LONG_PRESS_TICKS)) {
    case BTN_EV_LONG:
        ESP_LOGI(TAG, "X4 Classic Up button: 2 s long press -- "
                      "requesting forget all keyboards (GPIO%d)", BTN_LEFT_PIN);
        editor_ui_request_forget_ble();
        break;
    case BTN_EV_SHORT:
        inject_key(KB_KEY_UP);
        break;
    default:
        break;
    }

    static btn_state_t confirm_st, back_st;
    if (ble_keyboard_nc_pending()) {
        if (btn_update(&confirm_st, gpio_get_level((gpio_num_t)BTN_CONFIRM_PIN) == 0,
                       XTEINK_X4C_DEBOUNCE_SAMPLES, 0) == BTN_EV_SHORT) {
            ble_keyboard_nc_reply(true);
        }
        if (btn_update(&back_st, gpio_get_level((gpio_num_t)BTN_BACK_PIN) == 0,
                       XTEINK_X4C_DEBOUNCE_SAMPLES, 0) == BTN_EV_SHORT) {
            ble_keyboard_nc_reply(false);
        }
        return;
    }

    static const btn_key_t kButtons[] = {
        { BTN_RIGHT_PIN,        KB_KEY_DOWN },
        { BTN_BOTTOM_LEFT_PIN,  KB_KEY_LEFT },
        { BTN_BOTTOM_RIGHT_PIN, KB_KEY_RIGHT },
        { BTN_CONFIRM_PIN,      KB_KEY_ENTER },
        { BTN_BACK_PIN,         KB_KEY_ESCAPE },
    };
    static btn_state_t st[5];
    btn_keys_poll(kButtons, st, 5, XTEINK_X4C_DEBOUNCE_SAMPLES);
}

static void xteink_x4_classic_btn_init(void)
{
    gpio_config_t g = {};
    g.intr_type    = GPIO_INTR_DISABLE;
    g.mode         = GPIO_MODE_INPUT;
    g.pin_bit_mask = (1ULL << WAKEUP_GPIO_NUM) |
                     (1ULL << BTN_LEFT_PIN) | (1ULL << BTN_RIGHT_PIN) |
                     (1ULL << BTN_BOTTOM_LEFT_PIN) | (1ULL << BTN_BOTTOM_RIGHT_PIN) |
                     (1ULL << BTN_CONFIRM_PIN) | (1ULL << BTN_BACK_PIN);
    g.pull_up_en   = GPIO_PULLUP_ENABLE;
    g.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_config(&g);

    esp_timer_create_args_t pargs = {};
    pargs.callback = xteink_x4_classic_power_key_poll_cb;
    pargs.name     = "x4c_power";
    esp_timer_handle_t pt = NULL;
    ESP_ERROR_CHECK(esp_timer_create(&pargs, &pt));
    ESP_ERROR_CHECK(esp_timer_start_periodic(pt, (uint64_t)BTN_POLL_PERIOD_MS * 1000));

    esp_timer_create_args_t nargs = {};
    nargs.callback = xteink_x4_classic_nav_poll_cb;
    nargs.name     = "x4c_nav";
    esp_timer_handle_t nt = NULL;
    ESP_ERROR_CHECK(esp_timer_create(&nargs, &nt));
    ESP_ERROR_CHECK(esp_timer_start_periodic(nt, (uint64_t)BTN_POLL_PERIOD_MS * 1000));

    ESP_LOGI(TAG, "Xteink X4 Classic button pollers started "
                  "(Power=GPIO%d; Up=GPIO%d Down=GPIO%d Left=GPIO%d "
                  "Right=GPIO%d Enter=GPIO%d Esc=GPIO%d)",
             WAKEUP_GPIO_NUM, BTN_LEFT_PIN, BTN_RIGHT_PIN,
             BTN_BOTTOM_LEFT_PIN, BTN_BOTTOM_RIGHT_PIN,
             BTN_CONFIRM_PIN, BTN_BACK_PIN);
}

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "PocketScribe - %s", BOARD_NAME);
    {
        esp_reset_reason_t rst  = esp_reset_reason();
        uint32_t           wake = esp_sleep_get_wakeup_causes();
        ESP_LOGI(TAG, "Boot: reset_reason=%d wakeup_causes=0x%" PRIx32,
                 (int)rst, wake);
    }

    /* Initialize NVS (required for Wi-Fi, BLE, and editor preferences). */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

#if CONFIG_PM_ENABLE
    {
        esp_pm_config_t pm = {};
        pm.max_freq_mhz       = CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ;
        pm.min_freq_mhz       = 80;
        pm.light_sleep_enable = false;
        esp_err_t pm_err = esp_pm_configure(&pm);
        if (pm_err != ESP_OK) {
            ESP_LOGW(TAG, "esp_pm_configure failed: %s", esp_err_to_name(pm_err));
        }
    }
#endif

    display_margins_init();
    display_orientation_init();
    display_flip_init();
    display_scale_init();
#if CONFIG_DRAFTLING_DISPLAY_FAST_REFRESH_OPTION
    display_refresh_mode_init();
#endif
    display_type_init();

    /* Release deep-sleep digital-pad holds and latch peripheral power rail (GPIO1). */
    gpio_deep_sleep_hold_dis();
    {
        gpio_config_t g = {};
        g.intr_type    = GPIO_INTR_DISABLE;
        g.mode         = GPIO_MODE_OUTPUT;
        g.pin_bit_mask = (1ULL << XTEINK_POWER_LATCH_PIN);
        gpio_config(&g);
        gpio_set_level((gpio_num_t)XTEINK_POWER_LATCH_PIN, 1);
    }

    /* Shared I2C bus for CW2017 fuel gauge. */
    i2c_master_bus_handle_t shared_i2c_bus = NULL;
    {
        i2c_master_bus_config_t bus_cfg = {};
        bus_cfg.i2c_port          = 0;
        bus_cfg.sda_io_num        = (gpio_num_t)I2C_SDA_PIN;
        bus_cfg.scl_io_num        = (gpio_num_t)I2C_SCL_PIN;
        bus_cfg.clk_source        = I2C_CLK_SRC_DEFAULT;
        bus_cfg.glitch_ignore_cnt = 7;
        bus_cfg.flags.enable_internal_pullup = true;
        esp_err_t bus_err = i2c_new_master_bus(&bus_cfg, &shared_i2c_bus);
        if (bus_err != ESP_OK) {
            ESP_LOGE(TAG, "Shared I2C bus init failed: %s", esp_err_to_name(bus_err));
            shared_i2c_bus = NULL;
        }
    }
    display_set_shared_i2c_bus(shared_i2c_bus);

    ESP_LOGI(TAG, "Initializing display...");
    display_init(-1, -1, -1, -1, -1, -1, DISPLAY_WIDTH, DISPLAY_HEIGHT);

    ESP_LOGI(TAG, "Initializing LVGL...");
    draftling_lvgl_port_init(DISPLAY_LOGICAL_WIDTH, DISPLAY_LOGICAL_HEIGHT,
                             DISPLAY_ROTATE_EFFECTIVE, DISPLAY_SCALE);

    ESP_LOGI(TAG, "Initializing CW2017 battery fuel gauge...");
    if (battery_init_cw2017(shared_i2c_bus) != 0) {
        ESP_LOGW(TAG, "CW2017 fuel gauge init failed; battery indicator disabled");
    }

    ESP_LOGI(TAG, "Creating editor UI...");
    editor_ui_set_board_name(BOARD_NAME);
    if (draftling_lvgl_port_lock(-1)) {
        editor_ui_init();
        draftling_lvgl_port_unlock();
    }

    /* Power-cycle MicroSD slot (active-low GPIO6: HIGH 80 ms -> LOW) and mount 1-bit SDMMC. */
    ESP_LOGI(TAG, "Initializing SD card...");
    {
        gpio_config_t sd_pwr = {};
        sd_pwr.intr_type    = GPIO_INTR_DISABLE;
        sd_pwr.mode         = GPIO_MODE_OUTPUT;
        sd_pwr.pin_bit_mask = (1ULL << SD_POWER_EN_PIN);
        gpio_config(&sd_pwr);
        gpio_set_level((gpio_num_t)SD_POWER_EN_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(80));
        gpio_set_level((gpio_num_t)SD_POWER_EN_PIN, 0);
    }
    esp_err_t sd_ret = sd_card_init(SD_CLK_PIN, SD_CMD_PIN, SD_D0_PIN, SD_MOUNT_POINT);
    if (sd_ret != ESP_OK) {
        ESP_LOGE(TAG, "SD card init failed: %s", esp_err_to_name(sd_ret));
        if (draftling_lvgl_port_lock(-1)) {
            editor_ui_set_status("ERROR: SD card not ready");
            draftling_lvgl_port_unlock();
        }
    }

    /* BLE keyboard bring-up + X4 Homescreen / cold-boot splash routing. */
    ESP_LOGI(TAG, "Initializing Bluetooth keyboard...");
    bool cold_boot = (esp_sleep_get_wakeup_causes() & BIT(ESP_SLEEP_WAKEUP_UNDEFINED)) != 0;
    if (draftling_lvgl_port_lock(-1)) {
        editor_ui_set_ble_prompt_text(cold_boot
                                          ? "Starting PocketScribe..."
                                          : "Searching for BLE keyboard...");
        draftling_lvgl_port_unlock();
    }
    ble_keyboard_init();
    if (draftling_lvgl_port_lock(-1)) {
        if (cold_boot) {
            editor_ui_schedule_boot_splash(1500);
        } else {
            editor_ui_show_file_browser();
        }
        draftling_lvgl_port_unlock();
    }

    ESP_LOGI(TAG, "Initializing Git sync...");
    git_sync_init();

    ESP_LOGI(TAG, "Initializing standby manager...");
    standby_init();
    standby_set_pre_sleep_cb(pre_sleep_xteink_x4_classic_deinit);
    standby_set_sleep_request_cb(editor_ui_request_idle_sleep);

    xteink_x4_classic_btn_init();

    ESP_LOGI(TAG, "PocketScribe ready.");
}
