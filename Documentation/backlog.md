# 📋 PocketScribe — Active Sprint User Stories & Operational Backlog

---

## 🔥 Active Sprint User Stories (`NOW`)

### `US-090` — Diagnose & Fix Xteink X4 Physical Hardware Button Responsiveness (`BL-051`)
- **Initiative:** `RD-028` | **Target KR:** `OKR-03.1` | **Status:** `Todo`
- **Narrative:** As a PocketScribe writer using the Xteink X4 v2 hardware buttons (Power, Up, Down, Left, Right, Confirm, Back), I want physical button presses and 2-second long presses to register reliably, so that I can navigate menus, wake/sleep, and confirm dialogs without a BLE keyboard.
- **Acceptance Criteria:**
  - **Scenario 1: Reliable Short-Click & Long-Press Detection on X4 v2**
    - **Given** `firmware/main/main.cpp` (`xteink_x4_classic_power_key_poll_cb`, `xteink_x4_classic_nav_poll_cb`, `btn_update`) and ESP-IDF power management (`light_sleep_enable`)
    - **When** pressing or holding Power, Up, Down, Left, Right, Confirm, or Back on Xteink X4 v2
    - **Then** normal short taps register reliably without requiring an excessive `150 ms` hold, 2-second long presses still fire cleanly, EPD boost transients do not cause phantom clicks, and `editor.cpp` has `0` changes.

### `US-091` — Audit & Fix 2-Pane / Reference Shortcuts & Keep Titles Visible in `Ctrl+H` Focus Mode (`BL-050`, `BL-047`)
- **Initiative:** `RD-028` | **Target KR:** `OKR-01.2` | **Status:** `Todo`
- **Narrative:** As a writer drafting with a reference note in 2-pane split view, I want all split-pane and reference-pane shortcuts (`Ctrl+1..4`, `Ctrl+Tab`, `Alt+P`, `Ctrl+K`) to work reliably and both pane filenames to stay visible when `Ctrl+H` Focus Mode is active, so that I never lose track of which file I am editing or reading.
- **Acceptance Criteria:**
  - **Scenario 1: Working Split-Pane & Reference-Pane Shortcuts**
    - **Given** `editor_ui.cpp`, `keymap.cpp`, and `inspector_ui.cpp`
    - **When** pressing `Ctrl+1` (Single), `Ctrl+2` (50/50), `Ctrl+3` (2/3 <-> 1/3), `Ctrl+4` (Swap), `Ctrl+Tab` (Switch Pane), `Alt+P` (Pin Reference), or `Ctrl+K` (Pin Note)
    - **Then** every shortcut dispatches cleanly to the expected split/pane/reference action in both single-pane and 2-pane modes without keymap conflicts or swallowed events.
  - **Scenario 2: Per-Pane File Titles Visible in `Ctrl+H` Focus Mode**
    - **Given** 2-pane split mode is active and the writer toggles Focus Mode (`Ctrl+H`)
    - **When** global header/footer bars are hidden
    - **Then** compact per-pane title headers remain visible showing the filename of both the left/top and right/bottom panes, with `0` changes to `editor.cpp`.

### `US-092` — Smooth Fold-Scrolling in Editor Scroll Mode (`BL-046`)
- **Initiative:** `RD-028` | **Target KR:** `OKR-01.1` | **Status:** `Todo`
- **Narrative:** As a PocketScribe writer navigating a long scene, I want moving down past the bottom of the screen in default Scroll mode to scroll smoothly by line/small margin rather than jumping an entire page, so that I keep my visual place while reading and editing.
- **Acceptance Criteria:**
  - **Scenario 1: Smooth Line/Margin Scroll at Viewport Fold**
    - **Given** `editor_ui.cpp` viewport scrolling in default Scroll mode
    - **When** the cursor moves below the bottom visible line (or above the top visible line)
    - **Then** the viewport advances smoothly by a small line/margin step instead of jumping a full screen page, preserving `≤ 100 ms` keystroke-to-glass E-Ink latency and `0` changes to `editor.cpp`.

### `US-093` — Wake from Deep Sleep to Last Viewed Document & Open New Notes Directly (`BL-049`, `BL-052`)
- **Initiative:** `RD-028` | **Target KR:** `OKR-01.2` | **Status:** `Todo`
- **Narrative:** As a writer picking up my Xteink X4 throughout the day, I want waking from deep sleep to reopen the last viewed document and creating a new note to open it directly in the editor, so that I can start writing immediately without navigating file lists every time.
- **Acceptance Criteria:**
  - **Scenario 1: Reopen Last Viewed Document on Wake**
    - **Given** an open document in `editor_ui.cpp` / `project_config` before entering deep sleep
    - **When** the device wakes from deep sleep (or reboots after sleep)
    - **Then** PocketScribe restores the last active project and document directly into the editor (falling back cleanly to Homescreen if the file no longer exists).
  - **Scenario 2: Open Newly Created Note Directly**
    - **Given** the writer creates a new note/scene via Homescreen, Binder, or Outliner (`pocketscribe_nav.cpp` / `editor_ui.cpp`)
    - **When** the new `.md` file is confirmed and created
    - **Then** it opens immediately in the editor instead of returning to the file list, with `0` changes to `editor.cpp`.

### `US-094` — Default Last-Modified File Sorting & Top-Level `F1` "Switch to CrossPoint" (`BL-054`, `BL-048`)
- **Initiative:** `RD-028` | **Target KR:** `OKR-01.2`, `OKR-03.1` | **Status:** `Todo`
- **Narrative:** As a writer switching between active notes and companion e-reading, I want files sorted with the most recently modified note at the top by default and `Switch to CrossPoint` placed in the top-level `F1` (`Ctrl+M`) menu, so that my latest draft and dual-boot toggle are each one step away.
- **Acceptance Criteria:**
  - **Scenario 1: Default Last-Modified Descending File Sort**
    - **Given** `binder_ui.cpp` (and `project_config.cpp` / file browser lists)
    - **When** listing `.md` notes in a folder/project without an overriding manual `ws-structure.md` order (or in default file sort)
    - **Then** files sort by last-modified timestamp descending (newest at the top) with deterministic alphabetical tie-breaking.
  - **Scenario 2: Top-Level `F1` Menu Dual-Boot Entry**
    - **Given** `editor_ui.cpp` `MENU_LVL_MAIN` and an alternate CrossPoint/other app image present
    - **When** the writer opens the `F1` / `Ctrl+M` Menu
    - **Then** `Switch to <CrossPoint/Other>` appears directly in the top-level menu (no submenu required) with `0` changes to `editor.cpp`.

### `US-095` — Tag-Triggered ESP-IDF Firmware Release Workflow (`.github/workflows/release.yml`)
- **Initiative:** `RD-027` | **Target KR:** `OKR-04.1` | **Status:** `Todo`
- **Narrative:** As a PocketScribe writer or maintainer, I want pushing a `v*` SemVer tag to automatically build `xteink_x4_classic` in GitHub Actions and publish a GitHub Release with app-only, merged full-flash, and SHA-256 artifacts, so that anyone can install verified binaries without setting up ESP-IDF locally.
- **Acceptance Criteria:**
  - **Scenario 1: Automated `v*` Tag Build & Release Publishing**
    - **Given** `.github/workflows/release.yml` triggered on `push.tags: ['v*']`
    - **When** a `vMAJOR.MINOR.PATCH` tag is pushed to GitHub
    - **Then** the workflow builds `xteink_x4_classic` using ESP-IDF v6.1+, fails if `pocketscribe.bin` exceeds `0x640000` (`6.25 MB`), merges a full-flash `.bin` (`bootloader` @ `0x0`, `partition-table` @ `0x8000`, `ota_data_initial` @ `0xe000`, `pocketscribe.bin` @ `0x10000`), generates `SHA256SUMS.txt`, and publishes a GitHub Release with those assets using only the built-in `GITHUB_TOKEN` (`contents: write`) and zero custom secrets.

### `US-096` — Expand CI Matrix to All Host ASan/UBSan Test Suites (`.github/workflows/ci.yml`)
- **Initiative:** `RD-027` | **Target KR:** `OKR-04.1` | **Status:** `Todo`
- **Narrative:** As a maintainer reviewing pull requests, I want GitHub Actions CI to run every host test suite under `firmware/components/editor/test/*/run.sh` and `firmware/components/git_sync/test/host/run.sh`, so that regressions in frontmatter, Binder/Outliner, keymap, undo, or `ws-structure.md` are caught automatically before merging.
- **Acceptance Criteria:**
  - **Scenario 1: Full Host Test Coverage on Push & PR**
    - **Given** `.github/workflows/ci.yml`
    - **When** code changes are pushed to `main` or opened in a pull request (excluding `Documentation/**`, `*.md`, `.gitignore`)
    - **Then** CI runs `python3 -m py_compile linux/tools/gen_sdkconfig.py`, all `firmware/components/editor/test/*/run.sh` runners (`frontmatter`, `host`, `phase2`, `phase3`, `phase4`, `phase5`, `undo`, `ws_structure`), and `firmware/components/git_sync/test/host/run.sh`, failing the check if any suite fails.

### `US-097` — Zero-Install ESP Web Tools Browser Flasher on GitHub Pages
- **Initiative:** `RD-027` | **Target KR:** `OKR-04.1` | **Status:** `Todo`
- **Narrative:** As a non-technical writer with an Xteink X4 v2, I want to flash PocketScribe directly from Chrome or Edge over USB-C via a GitHub Pages web installer, so that I can install or update firmware in ~30 seconds without Python, `esptool`, or a terminal.
- **Acceptance Criteria:**
  - **Scenario 1: Static ESP Web Tools Page & Release Manifest**
    - **Given** a static installer page and `manifest.json` referencing the published GitHub Release binary offsets (`0x0`, `0x8000`, `0xe000`, `0x10000`)
    - **When** a user opens the GitHub Pages URL in a WebSerial-capable browser (Chrome/Edge) and clicks **Install PocketScribe**
    - **Then** ESP Web Tools prompts for the serial port, flashes the verified release binary cleanly, and reports completion, with any vendored third-party assets documented in `THIRD_PARTY_LICENSES.md`.

### `US-098` — Document Release Tagging, Prebuilt Downloads & Browser Flasher
- **Initiative:** `RD-027` | **Target KR:** `OKR-04.1` | **Status:** `Todo`
- **Narrative:** As a new PocketScribe user or contributor, I want clear documentation for downloading prebuilt releases, verifying SHA-256 checksums, choosing app-only (`ota_0` / dual-boot safe) vs. full-flash installs, and tagging new releases, so that installs and releases are repeatable and safe.
- **Acceptance Criteria:**
  - **Scenario 1: Complete Install & Release Documentation**
    - **Given** `README.md` and `Documentation/releases.md`
    - **When** a writer or maintainer follows the install or release instructions
    - **Then** the docs clearly cover the ESP Web Tools browser flasher, `SHA256SUMS.txt` verification (`shasum -a 256 -c`), app-only `ota_0` vs. full-flash CrossPoint dual-boot guidance, and the `vMAJOR.MINOR.PATCH` release tagging process with `0` changes to `editor.cpp`.

### `US-101` — Live Clean vs. Fast E-Ink Refresh Mode Toggle (`BL-027`)
- **Initiative:** `RD-021` | **Target KR:** `OKR-01.1` | **Status:** `Done`
- **Narrative:** As a PocketScribe writer proofreading a chapter on the Xteink X4 v2, I want a single remappable shortcut (`Ctrl+Shift+R`, avoiding collision with `Ctrl+E` Folder Binder) to toggle between **Fast** (drafting) and **Clean** (full-refresh proofreading) E-Ink modes with NVS persistence, so that I can trade speed for razor-sharp contrast on demand.
- **Acceptance Criteria:**
  - **Scenario 1: Live Toggle & NVS Persistence**
    - **Given** the writer is in the editor
    - **When** the writer presses `Ctrl+Shift+R` (`KeyAction::EditorToggleRefreshMode`)
    - **Then** `display_set_clean_mode(!clean)` toggles live between Fast and Clean mode, persists the setting in NVS (`epdrefresh`/`clean`), updates the status bar (`"Refresh: Clean (proofreading)"` / `"Refresh: Fast (drafting)"`), and promotes refreshes to full clears while Clean mode is active, with `0` changes to `editor.cpp`.

### `US-102` — Beta Panel Timing Presets (`Balanced`, `Fast 1 / 2 / 3`)
- **Initiative:** `RD-021` | **Target KR:** `OKR-01.1` | **Status:** `Done`
- **Narrative:** As an Xteink X4 v2 owner with a different panel batch, I want selectable runtime timing presets (`Balanced`, `Fast 1`, `Fast 2`, `Fast 3`) persisted in NVS, so that I can tune settle delay and full-refresh cadence without rebuilding firmware.
- **Acceptance Criteria:**
  - **Scenario 1: Preset Parameter Mapping & NVS Persistence**
    - **Given** `epd_timing_preset_t` (`Balanced`: `600 ms` / `30`, `Fast 1`: `450 ms` / `45`, `Fast 2`: `300 ms` / `60`, `Fast 3`: settle disabled / `90`)
    - **When** `display_set_timing_preset()` is called
    - **Then** the UC8279 settle timer and full-refresh interval immediately use the preset parameters and persist across reboots in NVS (`epdrefresh`/`preset`), with `0` changes to `editor.cpp`.

### `US-103` — Compile-Gated Debug Key-to-Ink Latency Profiler (`BL-026`)
- **Initiative:** `RD-021` | **Target KR:** `OKR-01.1` | **Status:** `Done`
- **Narrative:** As a PocketScribe developer verifying keystroke latency on hardware, I want a compile-gated profiler (`CONFIG_DRAFTLING_KEY_LATENCY_PROFILER`, `default n`) logging millisecond breakdowns (`input -> draw -> SPI -> BUSY`), so that release builds incur zero overhead while debug builds produce empirical timing data.
- **Acceptance Criteria:**
  - **Scenario 1: Zero Release Overhead & Complete Stage Logging**
    - **Given** `firmware/components/display/include/key_latency.h` and `CONFIG_DRAFTLING_KEY_LATENCY_PROFILER` (`default n`)
    - **When** the flag is disabled (default release build)
    - **Then** every profiler call compiles to an empty inline no-op; when enabled, `display_xteink_epd.cpp` and `editor_ui.cpp` log `total`, `draw`, `spi`, and `busy` durations in milliseconds via `ESP_LOGI`, with `0` changes to `editor.cpp`.

---

## ✅ Completed User Stories (`DONE` — `RD-018`)

### `US-087` — Implement GitHub RFC 8628 OAuth Device Flow Client & Atomic `git.cfg` Writer
- **Initiative:** `RD-018` | **Target KR:** `OKR-04.3` | **Status:** `Done`
- **Narrative:** As a PocketScribe writer without a developer background, I want PocketScribe to run GitHub's native RFC 8628 OAuth Device Authorization Flow directly over HTTPS with zero backend relay server, so that I can authorize my device from my phone without creating a manual PAT.
- **Acceptance Criteria:**
  - **Scenario 1: Device Code Request & Bounded JSON Parsing**
    - **Given** a configured GitHub OAuth App `client_id` (via Kconfig / build config, zero `client_secret`) and active Wi-Fi
    - **When** the OAuth Device Flow starts (`POST https://github.com/login/device/code` with `Accept: application/json` over `esp_http_client` + `esp_crt_bundle_attach`)
    - **Then** the response is parsed with bounded JSON helpers (`ps_json` / safe parser) to extract `device_code`, `user_code`, `verification_uri` (and optional `verification_uri_complete`), `expires_in`, and `interval`, rejecting malformed, oversized, or non-`https://` verification URIs cleanly.
  - **Scenario 2: RFC 8628 Token Polling, Profile Fetch & Secret Hygiene**
    - **Given** an active `device_code` session polling `POST https://github.com/login/oauth/access_token`
    - **When** GitHub returns `authorization_pending`, `slow_down`, `expired_token`, `access_denied`, or `access_token`
    - **Then** polling respects `interval` (adding `+5 s` on `slow_down`), terminates cleanly on `expired_token`, `access_denied`, or user cancellation, fetches `GET https://api.github.com/user` (`login`, `name`, `email`) on grant, zeroizes transient `device_code`/token buffers with `mbedtls_platform_zeroize()`, and passes host ASan/UBSan state-machine & parser tests (with clean WASM/Linux stubs).
  - **Scenario 3: Atomic `git.cfg` Persistence & Manual PAT Compatibility**
    - **Given** an authenticated GitHub token, repository URL (`https://github.com/<owner>/<repo>.git`), branch, and optional subpath
    - **When** saving configuration for a target project or `Word-Smith/` directory
    - **Then** `<target>/git.cfg` is written atomically via `ps_fs::write_atomic()`, existing manual `git.cfg` PAT files continue to load and sync identically, and `git.cfg` remains excluded from Git commits and `ps_path.h` note paths.

### `US-088` — Add LVGL QR Code Sign-In Modal & Wi-Fi-Gated Device Flow UI
- **Initiative:** `RD-018` | **Target KR:** `OKR-04.3` | **Status:** `Done`
- **Narrative:** As a PocketScribe writer setting up sync on my Xteink X4, I want to launch GitHub Sign-In from `Menu -> Sync...` (or when syncing an unconfigured device), see a crisp E-Ink QR code and short verification code, and cancel cleanly at any time, so that I can scan and approve access on my phone in seconds.
- **Acceptance Criteria:**
  - **Scenario 1: LVGL QR Widget Enablement Across Targets**
    - **Given** `firmware/sdkconfig.defaults.xteink_x4_classic` (and `web_client` / `linux` configs)
    - **When** building `xteink_x4_classic`, `web_client`, and `linux`
    - **Then** `CONFIG_LV_USE_QRCODE=y` (and required `CONFIG_LV_USE_CANVAS=y`) is enabled cleanly without breaking `web_client` WASM, `linux/tools/gen_sdkconfig.py`, or exceeding the `6.25 MB` OTA slot budget, and `editor.cpp` has `0` changes.
  - **Scenario 2: Sync Menu Entry & High-Contrast QR Modal**
    - **Given** `firmware/components/editor/editor_ui.cpp` (`MENU_LVL_SYNC`) and `wifi_manager`
    - **When** the writer selects `GitHub Sign-In (QR)...` (or chooses Sign-In when no `git.cfg` exists)
    - **Then** Wi-Fi connects automatically if offline (using `s_sync_wifi_owned` settle discipline), an E-Ink-optimized high-contrast `lv_qrcode` (`verification_uri_complete` or `verification_uri`) + prominent `user_code` + remaining expiry countdown render on screen without blocking the LVGL task, and pressing `Esc`/`Back` cancels polling, cleans up the modal, and settles owned Wi-Fi.

### `US-089` — On-Device GitHub Repository, Branch & `Word-Smith/` Picker
- **Initiative:** `RD-018` | **Target KR:** `OKR-04.3`, `OKR-02.1` | **Status:** `Done`
- **Narrative:** As a writer who just approved PocketScribe on my phone, I want to pick my GitHub repository (public or private) and bind it to a local project or `Word-Smith/` folder right on the X4 screen, so that I can start syncing my Obsidian vault immediately without touching a computer.
- **Acceptance Criteria:**
  - **Scenario 1: Authenticated Repository List & Wrap-Around Picker**
    - **Given** a valid GitHub OAuth `access_token` from `US-087`/`US-088`
    - **When** PocketScribe queries `GET https://api.github.com/user/repos` (with `Authorization: Bearer <token>`, `User-Agent`, and bounded pagination/parsing)
    - **Then** accessible repositories (`full_name`, `default_branch`, visibility) appear in a keyboard-driven wrap-around picker (`Up`/`Down`/`PageUp`/`PageDown`/`Enter`/`Esc`) with safe handling for empty lists or network errors.
  - **Scenario 2: Project / `Word-Smith/` Binding & Immediate Initial Sync**
    - **Given** a selected GitHub repository
    - **When** the writer selects an existing local project, creates a new project folder, or selects `Word-Smith/` companion sync (with optional vault `path=` subfolder)
    - **Then** `<target>/git.cfg` is persisted atomically via `ps_fs::write_atomic()`, `project_config_load()` refreshes immediately, the writer can trigger `git_sync_start()` right away without rebooting, and `editor.cpp` remains untouched (`0` diff).

---

## ✅ Completed User Stories (`DONE` — `RD-019`)

### `US-084` — Enable ESP-IDF Power Management (`CONFIG_PM_ENABLE`), Tickless Idle & BLE Modem Sleep (`BL-028`)
- **Initiative:** `RD-019` | **Target KR:** `OKR-04.2` | **Status:** `Done`
- **Narrative:** As an Xteink X4 writer drafting long sessions away from a charger, I want ESP-IDF dynamic frequency scaling, FreeRTOS tickless idle, and BLE modem sleep enabled on `xteink_x4_classic` with safe PM locks around time-critical EPD SPI and Wi-Fi/USB transfers, so that active writing battery life extends significantly without hurting `≤ 100 ms` keystroke-to-glass latency.
- **Acceptance Criteria:**
  - **Scenario 1: Power Management & BLE Modem Sleep Config**
    - **Given** `firmware/sdkconfig.defaults.xteink_x4_classic` and `firmware/main/main.cpp`
    - **When** the `xteink_x4_classic` firmware boots
    - **Then** `CONFIG_PM_ENABLE=y`, `CONFIG_FREERTOS_USE_TICKLESS_IDLE=y`, and `CONFIG_BT_CTRL_MODEM_SLEEP=y` are active, and `esp_pm_configure()` configures dynamic frequency scaling (`max_freq_mhz` down to `80 MHz`, with `light_sleep_enable` / PM lock behavior verified safe for EPD SPI-DMA, BLE HID, USB MSC, and Wi-Fi sync).
  - **Scenario 2: Zero Keystroke Latency or Peripheral Regression**
    - **Given** `firmware/components/editor/editor.cpp` and `display_xteink_epd.cpp`
    - **When** typing continuously or waking from idle ticks
    - **Then** `editor.cpp` has `0` changes, EPD SPI-DMA and BLE keystrokes remain reliable without dropped frames or missed keys, and `pocketscribe.bin` stays comfortably under the `6.25 MB` OTA slot budget.

### `US-085` — Add Configurable Desk-Range BLE TX Power (`-9 dBm` Default) in `ble_keyboard` & Connectivity Settings (`BL-028`)
- **Initiative:** `RD-019` | **Target KR:** `OKR-04.2` | **Status:** `Done`
- **Narrative:** As a PocketScribe writer using a BLE keyboard right beside my Xteink X4, I want BLE transmit power to default to `-9 dBm` (desk range) with a user-configurable setting under `Device... -> Connectivity`, so that the radio doesn't waste battery broadcasting at `+3 dBm` while still letting me boost range when needed.
- **Acceptance Criteria:**
  - **Scenario 1: Default `-9 dBm` TX Power & NVS Persistence**
    - **Given** `firmware/components/ble_keyboard/ble_keyboard.cpp` and `include/ble_keyboard.h`
    - **When** `ble_keyboard_init()` / `ble_keyboard_enable()` starts the BLE stack or the user changes TX power
    - **Then** `esp_ble_tx_power_set()` applies the configured level (defaulting to `-9 dBm` / `ESP_PWR_LVL_N9` when unset in NVS `ble_kb`) across active BLE power types and persists the selection in NVS.
  - **Scenario 2: Connectivity Settings UI**
    - **Given** `firmware/components/editor/editor_ui.cpp` (`MENU_LVL_BLE`)
    - **When** the writer opens `Menu -> Device... -> Connectivity -> Bluetooth...`
    - **Then** a BLE TX Power selector (e.g., `Desk (-9 dBm)`, `Medium (-3 dBm)`, `Max (+3 dBm)`) updates the live radio setting immediately and survives reboot/deep sleep (and `web_client` / `linux` stubs compile cleanly).

### `US-086` — Implement Fast BLE Keyboard Wake-to-Type via Cached GATT Handles (`BL-024`)
- **Initiative:** `RD-019` | **Target KR:** `OKR-04.2` | **Status:** `Done`
- **Narrative:** As a writer whose BLE keyboard sleeps between paragraphs, I want PocketScribe to cache GATT service/HID report handles in NVS and skip redundant full service discovery on bonded reconnects, so that I can resume typing within `< 250 ms` of link encryption without a 1–3 second stall.
- **Acceptance Criteria:**
  - **Scenario 1: Cached GATT Reconnect Path**
    - **Given** `firmware/sdkconfig.defaults.xteink_x4_classic` and `firmware/components/ble_keyboard/ble_keyboard.cpp`
    - **When** a previously bonded keyboard reconnects after sleeping or power-cycling
    - **Then** `CONFIG_BT_GATTC_CACHE_NVS_FLASH=y` (and/or NVS-cached GATT handle routing) avoids full blocking `esp_hidh_dev_open()` service discovery + report-map re-reads, delivering HID input events in `< 250 ms` post-encryption.
  - **Scenario 2: Safe Fallback & Cache Invalidation**
    - **Given** a newly paired keyboard, a firmware/attribute change on the keyboard, or `ble_keyboard_forget_all()`
    - **When** cached handles are absent, rejected by GATT, or bonds are erased
    - **Then** `ble_keyboard.cpp` clears stale cache entries and falls back cleanly to full GATT discovery without crashing, leaking locks, or dropping `s_link_authenticated` security checks.

---

## ✅ Completed User Stories (`DONE` — `RD-026`)

### `US-081` — Defer Sleep & BLE Forget Out of `esp_timer`, Guard USB MSC & Single-Lock Deep-Sleep Teardown (`BL-041`)
- **Initiative:** `RD-026` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As an Xteink X4 writer relying on auto-sleep, USB Mass Storage, and hardware buttons, I want deep-sleep teardown and `ble_keyboard_forget_all()` deferred out of the 3.5 KB `esp_timer` task with an atomic once-guard, USB MSC protected against FAT32 corruption on sleep, and a single continuous LVGL lock held into `esp_deep_sleep_start()`, so that sleep and USB transfers never overflow stacks, race, or corrupt my SD card.
- **Acceptance Criteria:**
  - **Scenario 1: Atomic Once-Guard & `esp_timer` Offload (`F-20`)**
    - **Given** `standby.cpp`, `main.cpp`, and `editor_ui.cpp`
    - **When** inactivity timeout, no-keyboard timeout, Power-button sleep, or Up-button 2 s hold (`ble_keyboard_forget_all()`) fires
    - **Then** `standby_enter_sleep()` executes at most once via `__atomic_exchange_n`, and neither deep-sleep teardown nor `ble_keyboard_forget_all()` runs inside the `esp_timer` task — both are deferred onto the LVGL task.
  - **Scenario 2: USB MSC FAT32 Guard & Spinlock-Protected `s_lock` Init (`F-21`)**
    - **Given** `usb_msc.cpp`, `editor_ui.cpp`, and `main.cpp`
    - **When** USB MSC mode is active (`RO` or `RW`) and idle timers or deep sleep trigger
    - **Then** `standby_set_idle_inhibit(true)` blocks autonomous idle sleep while MSC is active, `pre_sleep_autosave()` stops MSC and skips FatFs writes (`editor_ui_save_all_docs()` and `editor_ui_render_sleep_stats()`) if MSC was active, and lazy `s_lock` creation in `usb_msc.cpp` is guarded with a `portMUX_TYPE` spinlock.
  - **Scenario 3: Single Continuous LVGL Lock Through Deep-Sleep Teardown (`F-22`)**
    - **Given** `pre_sleep_xteink_x4_classic_deinit()` and `pre_sleep_autosave()` in `main.cpp`
    - **When** deep-sleep teardown runs
    - **Then** `draftling_lvgl_port_lock(5000)` is acquired once at the start of teardown and held continuously across autosave, Sleep Stats, `sd_card_deinit()`, and `display_deep_sleep_prepare()` into `esp_deep_sleep_start()`.

### `US-082` — Fix Cross-Task UI, Key-Repeat, Wi-Fi Deadlock, BLE, EPD SPI-DMA & Driver Concurrency Races (`BL-042`)
- **Initiative:** `RD-026` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a daily PocketScribe writer using BLE keyboards, Wi-Fi Git sync, and E-Ink refresh, I want cross-task races across `editor_ui`, `wifi_manager`, `ble_keyboard`, `display_xteink_epd`, `battery`, `lvgl_port`, and `sd_card` resolved cleanly, so that the device never deadlocks, drops Wi-Fi transitions, repeats stuck keys, or corrupts buffers.
- **Acceptance Criteria:**
  - **Scenario 1: Audited Concurrency & Driver Fixes (`F-23`, `F-24` + Driver/UI Med/Low)**
    - **Given** `editor_ui.cpp`, `wifi_manager.cpp`, `ble_keyboard.cpp`, `display_xteink_epd.cpp`, `battery.cpp`, `lvgl_port.cpp`, and `sd_card.cpp`
    - **When** key-repeat, Wi-Fi state callbacks, BLE LED/RPA/boot-ext handling, EPD SPI-DMA transfers, and `fmt_task`/`git_sync_cb` UI updates run concurrently
    - **Then** `s_repeat_*` is race-free, `wifi_state_cb()` uses a spinlock queue without taking the LVGL mutex, BLE `send_leds()`/RPA/boot-ext are hardened, EPD SPI-DMA uses a completion semaphore, `fmt_task`/`git_sync_cb` marshal via `lv_async_call`, and driver thread/buffer hygiene fixes land with `0` changes to `editor.cpp`.

### `US-083` — Modularize `editor_ui.cpp`/`main.cpp`, Optimize Hot Non-Typing Paths & Option B1 History Scrub (`BL-043`)
- **Initiative:** `RD-026` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a maintainer preparing PocketScribe for public release, I want `editor_ui.cpp` and `main.cpp` cleanly modularized, key PSRAM/search/cache efficiency wins landed outside `editor.cpp`, and private names/historical internal docs scrubbed from git history via Option B1 (`git-filter-repo`), so that the codebase is maintainable, fast, and safe to open-source.
- **Acceptance Criteria:**
  - **Scenario 1: Modularization, Efficiency Wins & Option B1 Scrub (§5C-2/3, §5D, `P-03`)**
    - **Given** `editor_ui.cpp`, `main.cpp`, `git_merge.c`, `git_pack.c`, `git_odb.c`, `display_xteink_epd.cpp`, `inspector_ui.cpp`, `pocketscribe_nav.cpp`, and git history
    - **When** modularization, PSRAM/binary-search/caching optimizations, and Option B1 history rewrite run
    - **Then** `editor_ui.cpp` and `main.cpp` are split cleanly, PSRAM and search/walk wins are verified, private names and historical `AGENTS.md`/`Documentation/governance.md` are removed from history, and `editor.cpp` has `0` changes.

---

## ✅ Completed User Stories (`DONE` — `RD-025`)

### `US-074` — Harden `git_sync` Against Untrusted OIDs, Overflows, HTTP Creds & Packfile Edge Cases (`BL-034`)
- **Initiative:** `RD-025` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a writer syncing Obsidian vaults over GitHub HTTPS, I want `git_sync` to validate OIDs and symrefs, prevent integer/stack/buffer overflows and recursion exhaustion, enforce `https://` with redacted URL logging, and safely handle packfile deltas and zero-OIDs, so that malformed or malicious remote Git data cannot crash, traverse paths, or leak my token.
- **Acceptance Criteria:**
  - **Scenario 1: Untrusted Remote & Packfile Defense (`F-02`–`F-06`, `F-13`–`F-16`, `F-27`)**
    - **Given** `git_net.c`, `git_odb.c`, `git_pack.c`, `git_merge.c`, `git_util.c`, and `git_sync.cpp`
    - **When** sync encounters invalid/non-hex OIDs, `..` symrefs, `strtoul("-1")`/size overflows, long summaries/`resp_path`, deeply nested trees (`> MAX_TREE_DEPTH`), `http://` URLs with userinfo, truncated/corrupt/bomb packfiles, or zero-OID tree entries
    - **Then** invalid inputs are rejected cleanly without UB, overflow, NULL deref, or cleartext credential exposure, and all `git_sync` host ASan/UBSan tests pass.

### `US-075` — Harden BLE Keyboard Pairing, Reconnect Authentication & PIN Log Hygiene (`BL-035`)
- **Initiative:** `RD-025` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a PocketScribe writer using a BLE keyboard in public spaces, I want automatic reconnect restricted to bonded keyboards, explicit Pairing Mode for new devices, enforced MITM/encryption authentication with physical Numeric Comparison confirmation, and no PINs logged at `ESP_LOGI`, so that nearby attackers cannot inject unauthorized keystrokes or read pairing passkeys.
- **Acceptance Criteria:**
  - **Scenario 1: Authenticated Bond-Only Reconnect & Pairing (`F-08`, `F-18`)**
    - **Given** `firmware/components/ble_keyboard/ble_keyboard.cpp`
    - **When** disconnected, receiving a pairing request, handling `auth_cmpl`, or receiving HID input reports
    - **Then** only `is_bonded_addr()` auto-reconnects, unknown keyboards require explicit Pairing Mode, `ESP_BLE_SM_ONLY_ACCEPT_SPECIFIED_SEC_AUTH` is enabled, failed auth disconnects immediately, HID input requires `s_link_authenticated`, and PINs are never logged at `ESP_LOGI`.

### `US-076` — Wipe Plaintext `wifi.cfg`/`git.cfg` on Forget/Reset, Enforce WPA2/PMF & Zeroize Secrets (`BL-036`)
- **Initiative:** `RD-025` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a device owner lending, retiring, or resetting my Xteink X4, I want forgetting Wi-Fi or running Factory Reset to wipe SD-stored credentials cleanly (skipping unsaved draft writes on reset), passworded Wi-Fi networks to enforce WPA2-PSK + PMF, secret RAM buffers wiped with `mbedtls_platform_zeroize()`, and release logs downgraded to `WARN`, so that credentials do not linger or downgrade unexpectedly.
- **Acceptance Criteria:**
  - **Scenario 1: Credential Wipe, WPA2/PMF & Secret Zeroization (`F-09`, `F-12`, `F-13`, `F-18`)**
    - **Given** `wifi_manager.cpp`, `git_sync.cpp`, `editor_ui.cpp`, and `sdkconfig.defaults.xteink_x4_classic`
    - **When** `wifi_manager_forget()` or `factory_reset_now()` runs, a passworded AP connects, or secret buffers leave scope
    - **Then** `/sdcard/wifi.cfg` is removed on forget/reset (with `git.cfg` wiped or explicitly warned and `editor_ui_save_all_docs()` skipped on reset), `WIFI_AUTH_WPA2_PSK` + PMF is set when password is non-empty, secret buffers call `mbedtls_platform_zeroize()`, release logs default to `WARN`, and dual-boot Secure Boot/Flash Encryption trade-offs are documented.

### `US-077` — Enforce Safe `.md`-Only Path Containment on `@` Pins, `last_rel` & `Save As` (`BL-037`)
- **Initiative:** `RD-025` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a writer opening projects and pinning research notes across folders, I want `@` pin resolution, project `last_rel` restore, and `Save As` to share a strict `.md`-only path validator blocking traversal and dotfiles, so that crafted configs or filenames cannot read or overwrite `wifi.cfg`, `git.cfg`, or `.project.meta`.
- **Acceptance Criteria:**
  - **Scenario 1: Shared `join_safe_path()` Guard (`F-10`, `F-11`)**
    - **Given** `inspector_ui.cpp` (`resolve_pin_abs_path()`) and `editor_ui.cpp` (`on_proj` `last_rel`, `save_prompt_confirm()`)
    - **When** a path contains `.`, `..`, leading `.`, `\`, non-`.md` extension, or targets `wifi.cfg`/`git.cfg`/`.project.meta`
    - **Then** the path is rejected safely without opening or overwriting credential/metadata files.

### `US-078` — Verify Alternate Dual-Boot App Image & Safe Teardown Before Switching (`BL-038`)
- **Initiative:** `RD-025` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As an Xteink X4 dual-boot owner switching between PocketScribe and CrossPoint/CrossInk, I want `dual_boot.cpp` to run full `esp_image_verify()` and `chip_id` validation, query the real partition count, check save errors, and shut down USB MSC/BLE cleanly before rebooting, so that switching to a corrupt alternate image can never boot-loop my device.
- **Acceptance Criteria:**
  - **Scenario 1: Verified Dual-Boot Slot Switch (`F-25`)**
    - **Given** `firmware/components/editor/dual_boot.cpp` and its switch caller in `editor_ui.cpp`
    - **When** switching to the alternate OTA slot
    - **Then** `esp_image_verify(ESP_IMAGE_VERIFY, ...)` + `chip_id` check passes before writing `otadata`, slot count comes from `esp_ota_get_app_partition_count()`, save errors abort the switch cleanly, and `usb_msc`/`ble_keyboard` stop before `esp_restart()`.

### `US-079` — Consolidate Crash-Safe `ps_fs`/`ps_json` Helpers & Bounded Recursion (`BL-039`)
- **Initiative:** `RD-025` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a writer relying on PocketScribe's SD card for drafts and project metadata, I want all six duplicated `write_file_atomic()` implementations, file readers, and JSON parsers consolidated into shared crash-safe `ps_fs.h`/`ps_json.h` helpers with depth/size limits, so that power loss or malformed JSON never destroys my files or overflows the task stack.
- **Acceptance Criteria:**
  - **Scenario 1: Crash-Safe Atomic Writes & Bounded Parsing (`F-19`, `F-05`, `§5C-4`)**
    - **Given** `ws_structure.cpp`, `project_config.cpp`, `inspector_ui.cpp`, `outliner_ui.cpp`, `keymap.cpp`, and `sleep_stats.cpp`
    - **When** files are written atomically, directories walked, or JSON parsed
    - **Then** all 6 writers route through one shared `ps_fs` helper backed by `sd_card_replace_with()` / `.bak` rollback (never deleting the original before replacement is safe), with explicit `MAX_TREE_DEPTH`/`MAX_JSON_DEPTH`, file read caps, UTF-16 surrogate pair handling, and `uint32_t` range clamping.

### `US-080` — Fix Editor Module Correctness & Data-Integrity Bugs (`BL-040`)
- **Initiative:** `RD-025` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a daily writer using Homescreen, Binder, Outliner, Inspector, Keymap, Markdown auto-bullets, and Sleep Stats, I want the audited high/medium correctness bugs across those modules fixed cleanly, so that navigation, keybindings, deletion, frontmatter, and Sleep Stats behave reliably without crashes or data corruption.
- **Acceptance Criteria:**
  - **Scenario 1: Audited Module Bug Fixes (`F-28`–`F-32` + Med/Low)**
    - **Given** `pocketscribe_nav.cpp`, `inspector_ui.cpp`, `keymap.cpp`, `md_editor.cpp`, `sleep_stats.cpp`, `binder_ui.cpp`, `outliner_ui.cpp`, `frontmatter.cpp`, `ws_structure.cpp`, and `projects.cpp`
    - **When** exercising modal teardown (`LV_EVENT_DELETE`), transient state resets, `Ctrl+Up/Down`, delete-card taps, rebound `NavCycleFlag` flush, `vault_wide`/picker rotation, keymap staged load/`Space`/`Tab`/`skip_json_value`, `md_enter()`/`md_line_info_t`, and `sleep_stats` 512 B buffer/`ferror()`/`INT64_MIN`/`HISTORY_MARK_END`
    - **Then** each audited bug is fixed and covered by host ASan/UBSan tests with `0` changes to `editor.cpp`.

---

## ✅ Completed User Stories (`DONE` — `RD-024`)

### `US-069` — Root `THIRD_PARTY_LICENSES.md`, `NOTICE`, SIL OFL 1.1 Compliance, `deb/copyright` & `dual_boot.cpp` Attribution (`BL-030`)
- **Initiative:** `RD-024` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a maintainer preparing PocketScribe for public open-source release, I want root `THIRD_PARTY_LICENSES.md` and `NOTICE` files reproducing full SIL OFL 1.1 notices (Lexend Deca, Montserrat, Noto Sans Mono), Bitstream Vera + MIT (Hack), MIT (Draftling, XType, FreeInk, Greybeard, LVGL, TinyUSB, miniz), ISC (Kconfiglib), and Apache-2.0 (`esp_tinyusb`, ESP-IDF, OpenSSL) notices—linked from `LICENSE` and `README.md`—plus an accurate `linux/packaging/deb/copyright` and an XType attribution header in `dual_boot.cpp`, so that PocketScribe complies 100% with every retained upstream font and library license.
- **Acceptance Criteria:**
  - **Scenario 1: Full SIL OFL 1.1 & Third-Party License Compliance (`P-01`, `P-02`)**
    - **Given** all retained fonts (`ps_font_lexend_*.c`, `ps_sleep_font.h`, `ps_motif_data.h`, `hires_*.c`) and retained libraries/dependencies in the post-`RD-023` repository
    - **When** `THIRD_PARTY_LICENSES.md`, `NOTICE`, `LICENSE`, and `README.md` are inspected
    - **Then** `THIRD_PARTY_LICENSES.md` contains the complete verbatim SIL OFL 1.1 text, upstream copyright lines for Lexend Deca, Montserrat, and Noto Sans Mono (explicitly clarifying Modified Versions are under OFL-1.1, not MIT, and do not use Reserved Font Names), full Bitstream Vera + MIT + ISC + Apache-2.0 references for all retained components, root `NOTICE` covers Apache-2.0 components, and both `LICENSE` and `README.md` link to `THIRD_PARTY_LICENSES.md` and `NOTICE`.
  - **Scenario 2: Accurate `deb/copyright` & `dual_boot.cpp` Attribution Header**
    - **Given** `linux/packaging/deb/copyright` and `firmware/components/editor/dual_boot.cpp`
    - **When** both files are checked against actual retained paths and upstream sources
    - **Then** `linux/packaging/deb/copyright` references only existing post-`RD-023` paths (zero references to deleted `harfbuzz/src/COPYING`, `cjk/*`, `ime/dict/*`, or `lowres_*`), `dual_boot.cpp` carries a clear XType MIT attribution header, and `editor.cpp` has `0` changes.

### `US-070` — Private Repo/Project Scrub, `.gitignore` Credential Guards, Studio Hook Cleanup & Public `README.md` (`BL-031`)
- **Initiative:** `RD-024` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a maintainer preparing to make PocketScribe public, I want private repo/project references scrubbed from tracked files, sensitive credential/local files added to `.gitignore`, internal studio boilerplate/duplicate hooks cleaned up, and `README.md`/packaging metadata updated for PocketScribe, so that external contributors have clean docs and cannot accidentally commit secrets.
- **Acceptance Criteria:**
  - **Scenario 1: Clean Tracked Files, `.gitignore` & Public Docs (`P-03`, `P-07`, `P-11`, `P-14`, `P-15`)**
    - **Given** tracked docs, comments, tests, `.gitignore`, `scripts/`, `.githooks/`, packaging metadata, and `README.md`
    - **When** private names are replaced with generic placeholders, `.gitignore` adds credential/build guards, duplicate `verify-story` / internal hooks are cleaned up, and `README.md` includes build/flash/test instructions
    - **Then** zero private repo/project names remain in tracked files, credential filenames are ignored by git, and all host tests still pass.

### `US-071` — `web_client` Security Hardening (`OP_READ` `git.cfg`, `?keylog`, CSP/`innerHTML`, `serve.py`, `http_client_web.c`) (`BL-032`)
- **Initiative:** `RD-024` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a writer testing PocketScribe in the browser simulator, I want `git.cfg` unreadable via `OP_READ`, `?keylog` `localStorage` persistence removed, strict CSP without inline `<script>` or `innerHTML`, `serve.py` bound to `127.0.0.1`, and `https://`/header validation in `http_client_web.c`, so that credentials and drafts are protected in web builds.
- **Acceptance Criteria:**
  - **Scenario 1: Hardened Web Client Boundary (`P-04`, `P-05`, `P-08`, `P-12`)**
    - **Given** `web_client/src/files_web.c`, `web_client/src/http_client_web.c`, `web_client/web/client.js`, `web_client/web/index.html`, and `web_client/tools/serve.py`
    - **When** `OP_READ` targets `git.cfg`, `?keylog` is passed in URL, or `http_client_web.c` receives `http://` or CRLF headers
    - **Then** `OP_READ` rejects `git.cfg` while `OP_WRITE` still accepts it, `?keylog` does not persist keystrokes to `localStorage`, CSP + safe DOM construction are active, `serve.py` defaults to `127.0.0.1`, and `http_client_web.c` enforces `https://` and rejects header newlines.

### `US-072` — `linux/` & Build Supply-Chain Security (`wifi_linux.c`, `http_client_linux.c`, `nvs_linux.cpp`, Makefile Pinning) (`BL-033`)
- **Initiative:** `RD-024` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a Linux builder and contributor, I want plaintext Wi-Fi passwords removed from `nmcli` `argv`, CRLF/negative `Content-Length` rejected in `http_client_linux.c`, `settings.nvs` created with `0600` permissions, and downloaded build dependencies pinned by commit SHA + SHA-256 digest, so that Linux builds and local tests are safe against credential leaks and supply-chain tampering.
- **Acceptance Criteria:**
  - **Scenario 1: Hardened Linux Shims & Pinned Downloads (`P-06`, `P-09`, `P-10`, `P-13`)**
    - **Given** `linux/src/wifi_linux.c`, `linux/src/http_client_linux.c`, `linux/src/nvs_linux.cpp`, `web_client/Makefile`, `linux/Makefile`, and `firmware/components/git_sync/test/host/run.sh`
    - **When** Wi-Fi connects, HTTP headers/lengths are parsed, `settings.nvs` is created, or external dependencies are fetched
    - **Then** passwords never appear in process `argv` and SSIDs cannot inject `nmcli` flags, CRLF and negative `Content-Length` are rejected with `pthread_once` TLS init, `settings.nvs` uses `0600` perms, and external downloads verify pinned commit SHAs / SHA-256 digests with macOS `shasum -a 256` fallback.

### `US-073` — Zero `editor.cpp` Diff & Full Host/WASM/Linux/ESP-IDF Verification Gate
- **Initiative:** `RD-024` | **Target KR:** `OKR-04.1` | **Status:** `Done`
- **Narrative:** As a maintainer, I want `RD-024` verified with zero changes to `editor.cpp`, all host ASan/UBSan test suites passing, clean `web_client` WASM build, clean `linux` config/check, and clean ESP-IDF `xteink_x4_classic` build.
- **Acceptance Criteria:**
  - **Scenario 1: Full Verification Gate**
    - **Given** all completed `RD-024` changes (`US-069`–`US-072`)
    - **When** `git diff firmware/components/editor/editor.cpp`, host ASan/UBSan suites, `web_client` WASM, `linux/tools/gen_sdkconfig.py`, and ESP-IDF `xteink_x4_classic` run
    - **Then** `editor.cpp` has `0` changes and every test and build passes cleanly.

---

## ✅ Completed User Stories (`DONE` — `RD-023`)

### `US-064` — Prune Dormant `fw_update`, `wifi_file_server`, `kermit`, `draftbox` & Dead `editor_ui.cpp` Features
- **Initiative:** `RD-023` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As a maintainer preparing PocketScribe for public release, I want unreachable/dormant upstream components (`fw_update`, `wifi_file_server`, `kermit`, `draftbox`, `draftling_logo`) and dead `editor_ui.cpp` features (EPUB reader, Draftbox UI, Wi-Fi File Server UI, Kermit UI, FW Update UI, Fountain autocomplete, and 1-option `newfmt` picker) removed, so that dormant security surfaces (`F-01`, `F-07`, `F-17`, `F-26`) and ~140+ KB of flash bloat are eliminated.
- **Acceptance Criteria:**
  - **Scenario 1: Dead Components & UI Removed Cleanly**
    - **Given** the PocketScribe firmware, `web_client`, and `linux` sources
    - **When** `fw_update`, `wifi_file_server`, `kermit`, `draftbox`, `draftling_logo`, `CONFIG_LV_USE_QRCODE`, `CONFIG_TINYUSB_CDC_ENABLED`, `CONFIG_LV_USE_LODEPNG`, and their dead UI/menu/task code are removed
    - **Then** none of those components compile or link into `pocketscribe.bin`, `editor.cpp` has `0` changes, and pressing `N` in the file browser creates a Markdown file directly without the OOB `newfmt` picker.

### `US-065` — Prune Multi-Script Fonts, `harfbuzz`, `ime`, and Unused `libfonts.a` / LVGL Bloat
- **Initiative:** `RD-023` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As a maintainer of an Xteink X4 v2 Latin/Markdown writerdeck, I want unused multi-script font binaries (`beng`, `deva`, `tamil`, `telu`, `cjk`), `harfbuzz`, `ime` dictionaries, unused `libfonts.a` Hack sizes, unused Montserrat sizes (`16`/`36`), and unused LVGL widgets pruned while keeping `web_client` and `linux` building cleanly with Latin-only fonts, so that tracked repo size drops by ~19 MB and `pocketscribe.bin` shrinks by ~500+ KB.
- **Acceptance Criteria:**
  - **Scenario 1: Latin-Only Fonts & Lean LVGL Config**
    - **Given** `firmware/`, `web_client/client.mk`, and `linux/Makefile` / `linux/draftling.mk`
    - **When** unused multi-script fonts, `harfbuzz/`, `ime/`, unused Hack/Montserrat sizes, and unused LVGL widgets are pruned and `web_client`/`linux` switch to the Latin-only `default` pack
    - **Then** all PocketScribe screens render identically on X4 and WASM with Lexend Deca & Montserrat fonts and significantly reduced flash/repo footprint.

### `US-066` — Prune Non-X4 Hardware Boards, Display Drivers & Unused Hardware Components
- **Initiative:** `RD-023` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As an Xteink X4 v2 firmware maintainer, I want unused upstream hardware boards (~25 non-X4 board configs, presets, partitions, display drivers, `fastepd`, `epdiy`, `m5stack_tab5`, `esp_hosted`, `io_expander`, `power`, `touchscreen`, `usb_kbd`, `tab5_kbd`, `matrix_kbd`, and ~3,500 LOC of unrelated board bring-up in `main.cpp`) pruned cleanly, so that PocketScribe's hardware layer is focused, readable, and fast to build.
- **Acceptance Criteria:**
  - **Scenario 1: Lean Xteink X4 Classic + Web + Linux Targets**
    - **Given** `firmware/main/`, `firmware/components/display/`, `firmware/CMakePresets.json`, and `firmware/sdkconfig.defaults*`
    - **When** non-X4 boards, display drivers, and unused hardware components are removed
    - **Then** `xteink_x4_classic` builds cleanly without downloading `vroland/epdiy`, `m5stack_tab5`, or `esp_hosted`, and `web_client` / `linux` continue building cleanly.

### `US-067` — Record Pruned Upstream Provenance in SSOT Documentation
- **Initiative:** `RD-023` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As a project owner open-sourcing PocketScribe, I want every pruned upstream Draftling component, asset, and board documented in SSOT (`docs/ARCHITECTURE.md`, `Documentation/roadmap.md`, `Documentation/releases.md`, `Documentation/pm-data.json`), so that there is a permanent record of their prior existence and upstream origin.
- **Acceptance Criteria:**
  - **Scenario 1: Complete Provenance Ledger**
    - **Given** all components/assets pruned in `US-064`–`US-066`
    - **When** `docs/ARCHITECTURE.md` and `Documentation/` SSOT files are updated
    - **Then** every removed upstream component, font pack, and board family is cataloged with its upstream Draftling origin and reason for removal.

### `US-068` — Zero `editor.cpp` Diff & Full Host/WASM/ESP-IDF Verification Gate
- **Initiative:** `RD-023` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As a maintainer, I want `RD-023` verified with zero changes to `editor.cpp`, all host ASan/UBSan test suites passing, clean `web_client` WASM build, clean `linux` config/check, and clean ESP-IDF `xteink_x4_classic` build showing measurable flash reduction.
- **Acceptance Criteria:**
  - **Scenario 1: Full Verification Gate**
    - **Given** the pruned PocketScribe codebase
    - **When** `git diff firmware/components/editor/editor.cpp`, host ASan/UBSan suites (`frontmatter`, `ws_structure`, `git_sync`, `phase2`, `phase3_test`, `phase4_test`, `phase5_test`), `web_client` WASM, and ESP-IDF `xteink_x4_classic` run
    - **Then** `editor.cpp` has `0` changes, every test and build passes cleanly, and `pocketscribe.bin` is measurably smaller than `0x3bf200` bytes.

---

## ✅ Completed User Stories (`DONE` — `RD-006`)

### `US-060` — Action-Dispatch Keymap Table & `.pocketscribe/keymap.json` Persistence
- **Initiative:** `RD-006` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a keyboard-first writer, I want PocketScribe's global, navigation, inspector, and editor actions backed by an action-dispatch keymap table loaded from `.pocketscribe/keymap.json` with safe defaults, malformed-JSON fallback, and conflict detection, so that I can customize shortcuts without risking locked-out navigation or breaking typing latency.
- **Acceptance Criteria:**
  - **Scenario 1: Load & Persist `.pocketscribe/keymap.json` with Safe Defaults**
    - **Given** a device with or without `/sdcard/.pocketscribe/keymap.json`
    - **When** the keymap module initializes on boot (or reloads after saving)
    - **Then** missing files/keys fall back to current default bindings (`Ctrl+M` Menu, `Ctrl+G` Sync, `Ctrl+P` Sleep, `Ctrl+/` Help, `Ctrl+H` Focus, `Alt+B` Binder, `Alt+O` Outliner, `Alt+P` QuickPicker, `Ctrl+Tab` Switch Pane, etc.), malformed entries are ignored safely, and saving writes `.pocketscribe/keymap.json` atomically.
  - **Scenario 2: Conflict Detection & Reserved-Key Guard**
    - **Given** two actions in the same context mapped to the same key combination (or an attempt to unbind core navigation like `Esc`/`Enter`/arrows)
    - **When** the keymap is validated
    - **Then** the conflict is detected and surfaced cleanly without silently breaking navigation, and `editor.cpp` remains untouched.

### `US-061` — Action-Dispatch Routing Across `editor_ui`, `pocketscribe_nav` & `inspector_ui`
- **Initiative:** `RD-006` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer using a non-US keyboard or custom muscle memory, I want `editor_ui.cpp`, `pocketscribe_nav.cpp`, and `inspector_ui.cpp` to resolve customizable shortcuts via the action-dispatch keymap table, so that remapped shortcuts work consistently across Editor, Homescreen, Binder, Outliner, and Inspector.
- **Acceptance Criteria:**
  - **Scenario 1: Remapped Shortcuts Dispatch Across All Screens**
    - **Given** custom bindings configured in `.pocketscribe/keymap.json`
    - **When** the user presses the remapped key combination in Editor, Homescreen, Binder, Outliner, or Split-Pane Inspector
    - **Then** the corresponding action fires identically to the default shortcut, `editor.cpp`'s keystroke path has `0` changes, and unmodified default bindings preserve 100% existing behavior.

### `US-062` — Dynamic Footer Bars, Menu Labels, `Help (Ctrl+/)` & `Settings -> Keyboard` Rebind Flow
- **Initiative:** `RD-006` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer customizing shortcuts on my X4, I want bottom helper bars (`Action: [Key]`), `Ctrl+M` Menu shortcut labels, and the `Help` screen to render active key bindings dynamically—and to rebind or reset shortcuts directly in `Settings -> Keyboard`—so that on-screen hints always match my active keymap.
- **Acceptance Criteria:**
  - **Scenario 1: Dynamic Footer, Menu & Help Text**
    - **Given** active custom or default keybindings in the keymap table
    - **When** Homescreen, Binder, Outliner, Inspector, `Ctrl+M` Menu, or the `Help` screen renders
    - **Then** displayed key labels (`Action: [Key]`, `Synchronize (...)`, `Help (...)`, etc.) reflect the active bindings dynamically with zero stale hardcoded key strings for remappable actions.
  - **Scenario 2: In-App `Settings -> Keyboard` Rebind & Reset**
    - **Given** `Menu -> Settings -> Device -> Keyboard...` (or `Settings -> Keyboard...`)
    - **When** the user selects an action, presses a new key combo (or chooses `Reset to defaults`), and confirms
    - **Then** conflicts are warned before overwriting, `.pocketscribe/keymap.json` updates atomically, and active footers/menus/help reflect the new binding immediately.

### `US-063` — Zero `editor.cpp` Changes & Host/WASM/ESP-IDF Verification Gate
- **Initiative:** `RD-006` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a maintainer, I want `RD-006` verified with zero changes to `editor.cpp`, host ASan/UBSan unit tests covering `keymap.json` parsing/defaults/conflicts/dispatch, and clean WASM + ESP-IDF `xteink_x4_classic` builds.
- **Acceptance Criteria:**
  - **Scenario 1: Full Verification Gate**
    - **Given** the completed `RD-006` implementation
    - **When** host ASan/UBSan suites (`phase2`–`phase5` + keymap tests), `web_client` WASM, and ESP-IDF `xteink_x4_classic` run
    - **Then** `editor.cpp` has `0` changes and all tests and builds pass cleanly under the `6.25 MB` OTA slot budget.

---

## ✅ Completed User Stories (`DONE` — `RD-016`)

### `US-057` — Wrap-Around Navigation in Homescreen, Binder, Outliner & Move Picker
- **Initiative:** `RD-016` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a single-handed X4 writer, I want pressing `Up` on the first item or `Down` on the last item in Homescreen (including `+ New project`), Binder, Outliner (including `+ New scene`), and the Move destination picker to wrap around cleanly, so that I can reach bottom/top items in one click.
- **Acceptance Criteria:**
  - **Scenario 1: Boundary Wrap-Around in Nav Models & `NavController`**
    - **Given** a non-empty Homescreen, Binder, Outliner, or Move destination list
    - **When** the user presses `Up` at index `0` or `Down` at the last item
    - **Then** the cursor wraps to the last item (including `+ New project` / `+ New scene` where present) or back to index `0`, while `PageUp`/`PageDown` (`abs(delta) > 1`) still clamp cleanly to bounds.

### `US-058` — Wrap-Around Navigation in `F1` Menus, Settings, Pickers & Inspector/QuickPicker
- **Initiative:** `RD-016` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a keyboard-first writer, I want `Up`/`Down` wrap-around in `F1` Menu, Settings, sub-pickers (Theme, Layouts, Firmware Update, Wi-Fi Scan, Format, USB MSC, File Browser), Linked Inspector, and `Alt+P` QuickPicker, so that cursor behavior is 100% consistent across every menu and list.
- **Acceptance Criteria:**
  - **Scenario 1: Consistent Wrap-Around Across `editor_ui.cpp` & `inspector_ui.cpp`**
    - **Given** any open `F1` Menu, Settings page, picker list, Inspector, or QuickPicker
    - **When** the user presses `Up` at index `0` or `Down` at `count - 1`
    - **Then** selection wraps to `count - 1` or `0` respectively without extra full-screen E-Ink flashes.

### `US-059` — Zero `editor.cpp` Changes & Host/WASM/ESP-IDF Verification Gate
- **Initiative:** `RD-016` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a maintainer, I want `RD-016` verified with zero changes to `editor.cpp`, all host ASan/UBSan test suites passing, and clean WASM + ESP-IDF `xteink_x4_classic` builds.
- **Acceptance Criteria:**
  - **Scenario 1: Full Verification Gate**
    - **Given** the completed `RD-016` implementation
    - **When** host ASan/UBSan suites, `web_client` WASM, and ESP-IDF `xteink_x4_classic` run
    - **Then** `editor.cpp` has `0` changes and all tests and builds pass cleanly.

---

## ✅ Completed User Stories (`DONE` — `RD-014`)

### `US-054` — Word-Smith `ws-history.md` Parser, Atomic Updater & Graceful Fallback
- **Initiative:** `RD-014` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As an Obsidian + Word-Smith writer, I want PocketScribe's `sleep_stats.cpp` to locate and parse `ws-history.md` (`<project>/ws-history.md`, `<project>/Word-Smith/ws-history.md`, or `<sd_root>/Word-Smith/ws-history.md`) and atomically update today's row when the clock is valid—while gracefully skipping when `ws-history.md` is absent—so that my writing streak and daily counts stay in sync across desktop and X4 without breaking pure `.md` vaults.
- **Acceptance Criteria:**
  - **Scenario 1: Parse Daily Counts & Streak from `ws-history.md`**
    - **Given** an existing `Word-Smith/ws-history.md` with `<!-- wordsmith:history:start/end -->` markers, daily rows, and a `### By note` table
    - **When** `sleep_stats_collect()` reads `ws-history.md`
    - **Then** it extracts today's net/added words, active days count, and current consecutive-day streak (falling back to the latest active day when the offline RTC clock is unset) without modifying `### By note` or outside-marker text.
  - **Scenario 2: Atomic Pre-Sleep Update & Pure `.md` Fallback**
    - **Given** a drafting session delta on a project with `ws-history.md` and a valid system date (`year >= 2020`), or a pure `.md` project without `ws-history.md`
    - **When** `sleep_stats_commit_session()` runs before sleep
    - **Then** `ws-history.md` is updated atomically when present (never creating a new `ws-history.md` when absent, and never writing `1970-01-01` when offline without SNTP).

### `US-055` — Session Word Delta Tracking & Extended Sleep Stats Rendering
- **Initiative:** `RD-014` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As a pocket writer putting my X4 to sleep, I want the zero-power Sleep Stats screen to display my session word delta, today's word count, and writing streak cleanly in both `800×480` landscape and `480×800` portrait without clipping the footer or losing the >90% white E-Ink aesthetic.
- **Acceptance Criteria:**
  - **Scenario 1: Session Delta & Extended Stats Display**
    - **Given** a project with updated `.pocketscribe/index.json` and optional `ws-history.md` telemetry
    - **When** `sleep_stats_render()` renders on `800×480` (0/90/180/270 deg) and `480×800`
    - **Then** daily/session/streak metrics render legibly above the bottom rule, `>90%` white background is preserved, zero out-of-bounds pixels occur, and Git sync refreshes the baseline so pulled words don't inflate session delta.

### `US-056` — Zero `editor.cpp` Changes & Host/WASM/ESP-IDF Verification Gate
- **Initiative:** `RD-014` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As a maintainer, I want `RD-014` verified with zero changes to `editor.cpp`, all host ASan/UBSan test suites passing (including new `ws-history.md` & extended Sleep Stats tests in `phase4_test`), and clean WASM + ESP-IDF `xteink_x4_classic` builds.
- **Acceptance Criteria:**
  - **Scenario 1: Full Verification Gate**
    - **Given** the completed `RD-014` implementation
    - **When** host ASan/UBSan suites, `web_client` WASM, and ESP-IDF `xteink_x4_classic` run
    - **Then** `editor.cpp` has `0` changes and all tests and builds pass cleanly.

---

## ✅ Completed User Stories (`DONE` — `RD-015`)

### `US-049` — Minimalist `F1` Menu Top-Level & Sublevels (XType-Inspired)
- **Initiative:** `RD-015` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As an Xteink X4 writer, I want the `F1` Menu to be minimal at the top level with logical sublevels (`Device`, `Sync`, `Storage`, `Help`, `Sleep`), so that I can find settings quickly without scrolling through a cluttered list.
- **Acceptance Criteria:**
  - **Scenario 1: Clean Top-Level & Sublevel Navigation**
    - **Given** the user presses `F1` (or `Ctrl+M`)
    - **When** the top-level menu renders
    - **Then** top-level items stay minimal (`Device`, `Sync`, `Storage`, `Help`, `Sleep`, etc.), with Connectivity/System/Display/Keyboard settings grouped cleanly under `Device` and folder/setup options grouped under `Sync`.

### `US-050` — Remove "Sync via Browser" and Wi-Fi Web File Server
- **Initiative:** `RD-015` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a PocketScribe user syncing via GitHub, I want "Sync via Browser" and the Wi-Fi Web File Server removed from `F1` menus and firmware, so that the UI is cleaner and flash/RAM is reclaimed.
- **Acceptance Criteria:**
  - **Scenario 1: Web Server Menu Entries & Start Hooks Removed**
    - **Given** the `F1 -> Sync` and `F1 -> Device` menus
    - **When** the user navigates all menu pages
    - **Then** "Sync via Browser" / Web File Server entries are completely absent and `wifi_file_server` is no longer started or linked.

### `US-051` — Display Keyboard Shortcuts Beside Menu & Setting Items
- **Initiative:** `RD-015` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a keyboard-first writer, I want each `F1` menu and setting item to display its keyboard shortcut beside its label (e.g. `Synchronize (Ctrl+G)`), so that I can learn shortcuts naturally.
- **Acceptance Criteria:**
  - **Scenario 1: Inline Shortcut Labels**
    - **Given** `F1` Menu and sublevel pages
    - **When** items with keyboard shortcuts render
    - **Then** their shortcut appears cleanly beside the label (e.g. `(Ctrl+G)`, `(Ctrl+P)`, `(Ctrl+/)`, `(Ctrl+E)`, `(Ctrl+U)`, `(Ctrl+B)`).

### `US-052` — Reduce Non-Editor E-Ink Full-Screen Flashing
- **Initiative:** `RD-015` | **Target KR:** `OKR-01.1` | **Status:** `Done`
- **Narrative:** As a writer navigating Homescreen, Binder, Outliner, and `F1` Menus on E-Ink glass, I want screen transitions and prompt typing to use fast partial refreshes instead of unconditional full-screen black/white flashes, so that navigation feels calm.
- **Acceptance Criteria:**
  - **Scenario 1: Partial Refreshes on Nav & Menu Transitions**
    - **Given** transitions between Homescreen, Binder, Outliner, and `F1` Menu/Settings
    - **When** opening, navigating, or typing in prompts
    - **Then** unconditional `display_request_full_refresh()` flashes are removed in favor of fast partial refreshes (leaving `Ctrl+R` for manual full clear).

### `US-053` — Zero `editor.cpp` Changes & Host/WASM/ESP-IDF Verification Gate
- **Initiative:** `RD-015` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a maintainer, I want `RD-015` verified with zero changes to `editor.cpp`, all host ASan/UBSan test suites passing, and clean WASM + ESP-IDF `xteink_x4_classic` builds.
- **Acceptance Criteria:**
  - **Scenario 1: Full Verification Gate**
    - **Given** the completed `RD-015` implementation
    - **When** host ASan/UBSan suites, `web_client` WASM, and ESP-IDF `xteink_x4_classic` run
    - **Then** `editor.cpp` has `0` changes and all tests and builds pass cleanly.

---

## ✅ Completed User Stories (`DONE` — `RD-013`)

### `US-044` — `PageUp` and `PageDown` Navigation Shortcuts
- **Initiative:** `RD-013` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer navigating long Markdown drafts and project lists on a BLE keyboard, I want `PageUp` and `PageDown` shortcuts to scroll by a full page in the Prose Editor and navigation lists (Homescreen, Binder, Outliner), so that I can move through long documents quickly.
- **Acceptance Criteria:**
  - **Scenario 1: `PageUp`/`PageDown` in Prose Editor & Nav Lists**
    - **Given** a multi-page document in `editor_ui.cpp` or multi-page list in `pocketscribe_nav.cpp`
    - **When** the user presses `PageUp` or `PageDown`
    - **Then** the cursor/viewport advances or rewinds by one page cleanly without touching `editor.cpp`.

### `US-045` — Automatic Markdown Bullet Continuation on `Enter`
- **Initiative:** `RD-013` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer outlining or drafting lists in Markdown, I want pressing `Enter` on a bulleted line (`- `, `* `, `+ `) to automatically insert the next bullet (and clear an empty bullet on `Enter`), so that list-making feels effortless.
- **Acceptance Criteria:**
  - **Scenario 1: Auto-Continue & Empty-Bullet Exit**
    - **Given** the cursor is on a line starting with optional indentation + `- `, `* `, or `+ `
    - **When** the user presses `Enter` on a non-empty bullet line, or presses `Enter` on an empty bullet line
    - **Then** a non-empty bullet inserts `\n<indent><bullet> `, an empty bullet clears the bullet prefix, and `editor.cpp` remains untouched.

### `US-046` — Display `.md` Filenames Instead of YAML `title` in Binder & Outliner
- **Initiative:** `RD-013` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As an Obsidian user, I want Binder and Outliner rows to display each file's `.md` filename (without `.md`) rather than its YAML `title` frontmatter key, so that file names match my Obsidian vault 1:1.
- **Acceptance Criteria:**
  - **Scenario 1: Filename-First Display in Binder & Outliner**
    - **Given** a `.md` scene with a YAML `title:` key that differs from its filename
    - **When** `BinderModel` (`binder_ui.cpp`) and `OutlinerModel` (`outliner_ui.cpp`) load the project
    - **Then** both views display the `.md` filename stem rather than the YAML `title`.

### `US-047` — Cross-Folder & Cross-Project Note Pinning (`Alt+P`)
- **Initiative:** `RD-013` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer referencing worldbuilding or research notes across folders and projects, I want the `Alt+P` quick picker to list `.md` notes across all folders and projects on the SD card, so that I can pin any note into the secondary pane.
- **Acceptance Criteria:**
  - **Scenario 1: Pin Any Vault `.md` File Across Projects**
    - **Given** multiple projects on `/sdcard/` with nested `.md` files
    - **When** the user opens `Alt+P` and selects a note from another folder or project
    - **Then** `s_panes[1]` opens that note, persists the pinned path in `.pocketscribe/config.json`, and restores it across scene switches.

### `US-048` — Onboard File Deletion in Binder & Outliner
- **Initiative:** `RD-013` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer managing drafts directly on my X4, I want an onboard delete action (`X` / `Del`) in Binder and Outliner with a confirmation prompt, so that I can remove unwanted `.md` files cleanly without a computer.
- **Acceptance Criteria:**
  - **Scenario 1: Confirmed Deletion & Metadata Cleanup**
    - **Given** a `.md` file selected in Binder or Outliner
    - **When** the user triggers delete and confirms (`Y`/`Enter`)
    - **Then** the file is removed from disk, `.pocketscribe/index.json` and `ws-structure.md` are updated atomically, and the UI refreshes cleanly.

---

## ✅ Completed User Stories (`DONE` — `RD-012`)

### `US-040` — X4 Top/Vertical Display Margins & Bezel Clearance
- **Initiative:** `RD-012` | **Target KR:** `OKR-01.1` | **Status:** `Done`
- **Narrative:** As a writer drafting on the Xteink X4 v2, I want sufficient default top (and vertical) display margins on `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC`, so that the very top line in the Prose Editor is never clipped by the physical bezel.
- **Acceptance Criteria:**
  - **Scenario 1: Top Line Clears Physical Bezel**
    - **Given** unset NVS margin keys on `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC` (`display_margins.cpp`)
    - **When** the Prose Editor renders line 1 at scroll offset 0
    - **Then** the entire first line of text clears the physical X4 top bezel with zero clipping.

### `US-041` — Remove Secondary Pane Right-Rail Button Icons
- **Initiative:** `RD-012` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As an Xteink X4 writer using Split-Pane mode, I want the legacy `24 px` right-hand button icon rail (`LV_SYMBOL_UP`/`DOWN`/`OK`/`LEFT`) removed from `inspector_ui.cpp` just like Homescreen/Binder/Outliner/Menu, so that the secondary pane has clean full-width layout without stray icons.
- **Acceptance Criteria:**
  - **Scenario 1: Clean Secondary Pane Without Right-Rail Icons**
    - **Given** Split-Pane mode (`s_panes[1]`) is open with the Linked Inspector or a pinned note
    - **When** `inspector_ui.cpp` renders the secondary pane
    - **Then** no right-hand `▲ ▼ ✓ ↩` button rail is drawn and the content spans the full pane width.

### `US-042` — Minimize E-Ink Screen Blinking on Tag Edits & Split-Pane
- **Initiative:** `RD-012` | **Target KR:** `OKR-01.1` | **Status:** `Done`
- **Narrative:** As a writer on E-Ink glass, I want editing tags and keeping two panes open to avoid unnecessary full-screen flashes/blinking, so that tagging scenes and referencing notes feels calm and responsive.
- **Acceptance Criteria:**
  - **Scenario 1: Minimal-Flicker Tag Edits & 2-Pane Updates**
    - **Given** the Outliner/Inspector tag editor or Split-Pane mode (`s_panes[0]` + `s_panes[1]`)
    - **When** the user edits tags or types/navigates with two panes open
    - **Then** updates coalesce into targeted partial refreshes without repeated full-screen black flashes, and `editor.cpp` remains untouched.

### `US-043` — Lexend Deca 14pt Anti-Aliased Editor Font
- **Initiative:** `RD-012` | **Target KR:** `OKR-01.1` | **Status:** `Done`
- **Narrative:** As a writer who prefers my X3's typography, I want PocketScribe's editor font switched to **Lexend Deca 14pt** with text anti-aliasing, so that long drafting sessions feel crisp, legible, and familiar.
- **Acceptance Criteria:**
  - **Scenario 1: Anti-Aliased Lexend Deca 14pt Rendering**
    - **Given** the Lexend Deca 14pt anti-aliased LVGL font asset enabled in firmware & simulator builds
    - **When** the Prose Editor renders Markdown prose
    - **Then** body text renders in anti-aliased Lexend Deca 14pt cleanly within the `6.25 MB` OTA slot budget, with all host ASan/UBSan + WASM + ESP-IDF builds passing.

---

## ✅ Completed User Stories (`DONE` — `RD-011`)

### `US-038` — Automatic Sibling `Word-Smith/` Companion Git Sync
- **Initiative:** `RD-011` | **Target KR:** `OKR-02.1` | **Status:** `Done`
- **Narrative:** As an Obsidian + Word-Smith user with multiple projects on my Xteink X4, I want running **Menu > Sync > Synchronize** in any project to automatically sync `/sdcard/Word-Smith/` (when `/sdcard/Word-Smith/git.cfg` exists) and refresh my active project's outline and stats, so that `ws-structure.md`, `ws-history.md`, and `ws-settings.md` stay in sync with zero extra effort and without polluting my writing folders.
- **Acceptance Criteria:**
  - **Scenario 1: Companion Sync Runs When `Word-Smith/git.cfg` Exists**
    - **Given** an active project (`Sample Novel` or `My Drafts`) finishes syncing with `GIT_SYNC_SUCCESS` and `<sd_root>/Word-Smith/git.cfg` is configured
    - **When** `git_sync_cb()` completes the project's document reload and modal refresh
    - **Then** PocketScribe automatically starts a follow-up `git_sync` pass on `<sd_root>/Word-Smith`, refreshes the active project's `pocketscribe_modal_on_project_synced()` and Linked Inspector when `Word-Smith` finishes, and displays a clear combined status summary.
  - **Scenario 2: Zero Lock-In When `Word-Smith/git.cfg` Is Absent**
    - **Given** a user without `/sdcard/Word-Smith/git.cfg`
    - **When** any project finishes syncing
    - **Then** no companion sync runs and the project sync completes normally with pure `.md` files.

### `US-039` — Zero `editor.cpp` Changes & Host/WASM Verification Gate
- **Initiative:** `RD-011` | **Target KR:** `OKR-02.1` | **Status:** `Done`
- **Narrative:** As a maintainer, I want `RD-011` verified with zero changes to `editor.cpp`, host ASan/UBSan test suites passing, and a clean LVGL 9.6 WASM build, so that typing latency and firmware stability remain uncompromised.
- **Acceptance Criteria:**
  - **Scenario 1: Full Verification Gate**
    - **Given** the completed `RD-011` implementation
    - **When** host ASan/UBSan test suites (`git_sync`, `phase5_test`) and `web_client` WASM build run
    - **Then** `editor.cpp` has `0` changes, `git_sync` host tests (`all checks passed`), `phase5_test` (`123 checks`), and `web_client` WASM (`5138b1778719`) pass cleanly.

---

## ✅ Completed User Stories (`DONE` — `RD-009`)

### `US-035` — Minimal 1-Bit Typewriter & Travel Emblem + `PocketScribe` Wordmark
- **Initiative:** `RD-009` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer powering on my Xteink X4 v2, I want a minimal 1-bit emblem that evokes a portable typewriter and travel alongside a crisp `PocketScribe` wordmark on the boot screen, so that the device feels purposefully crafted rather than a generic firmware clone.
- **Acceptance Criteria:**
  - **Scenario 1: Minimal 1-Bit Emblem & Wordmark Render Cleanly**
    - **Given** `s_scr_ble_prompt` renders on `800×480` (X4 Classic) or `480×800` (portrait / Web)
    - **When** the boot screen is displayed
    - **Then** a crisp `LV_COLOR_FORMAT_I1` 1-bit portable-typewriter + travel emblem, bold `PocketScribe` wordmark, and subtle version badge render centered with clean 1-bit contrast and zero anti-aliasing mud.

### `US-036` — Brief Cold-Boot Splash Transition & Responsive 1-Bit Status Layout
- **Initiative:** `RD-009` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As an Xteink X4 v2 user, I want cold boot to display the PocketScribe splash briefly before opening the Project Homescreen (while BLE connects in the background), and to show clean status, battery, and touch controls when waiting for a keyboard, so that the boot experience feels intentional without delaying me.
- **Acceptance Criteria:**
  - **Scenario 1: Brief Cold-Boot Splash on X4 Before Homescreen**
    - **Given** a cold boot on `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC`
    - **When** `app_main()` initializes SD and BLE
    - **Then** the PocketScribe boot splash remains visible briefly (~`1.5 s` via non-blocking LVGL timer) before transitioning to the Project Homescreen, and `CW2017` battery + status text align cleanly on both `800×480` and `480×800`.

### `US-037` — Zero `editor.cpp` Changes, Build/Test Parity & Adversarial Audit
- **Initiative:** `RD-009` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a maintainer, I want `RD-009` verified with zero changes to `editor.cpp`, all 9 host ASan/UBSan test suites, LVGL 9.6 WASM build, ESP-IDF `xteink_x4_classic` build (`< 6.25 MB`), and a Context-Free Adversarial Subagent Audit (`PASS`), so that typing latency and firmware stability remain uncompromised.
- **Acceptance Criteria:**
  - **Scenario 1: Full Verification Gate**
    - **Given** the completed `RD-009` implementation
    - **When** all host tests, WASM, ESP-IDF `xteink_x4_classic`, and the Adversarial Subagent Audit run
    - **Then** `editor.cpp` has `0` changes, all 9 host suites pass, WASM & ESP-IDF builds succeed (`< 6.25 MB`), and the Adversarial Audit returns `PASS`.

---

## ✅ Completed User Stories (`DONE` — `RD-010`)

### `US-031` — X4-Native Typography Scale & High-Contrast 1-Bit Font Sizing
- **Initiative:** `RD-010` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer reading PocketScribe on the Xteink X4 v2's `4.26"` `800×480` (`~220 DPI`) E-Ink screen, I want Homescreen, Binder, Outliner, and `F1` Menu/Settings titles and metadata to use larger, bolder 1-bit-legible font sizes (`18–20 px` titles, `16 px` metadata) instead of the `14 px` `Montserrat 14` default, so that every screen is effortlessly readable at arm's length.
- **Acceptance Criteria:**
  - **Scenario 1: Larger, Higher-Contrast Typography Across Navigation & Menus**
    - **Given** Homescreen, Binder, Outliner, or `F1` Menu/Settings renders on `800×480` or `480×800`
    - **When** card titles, metadata, headers, and footers are laid out
    - **Then** primary titles render at `18–20 px`, metadata/body at `16 px` (with no text clipping or overflow), and all host ASan/UBSan + WASM + ESP-IDF builds pass cleanly.

### `US-032` — Crisp 1-Bit Iconography (Project, Folder, Scene, Sync, Battery, Keyboard)
- **Initiative:** `RD-010` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer navigating my vaults on the X4 v2, I want crisp 1-bit icons for projects, open/closed folders, Markdown scenes, GitHub sync status, battery, and BLE keyboard state, so that the interface is visually inviting and scannable at a glance.
- **Acceptance Criteria:**
  - **Scenario 1: 1-Bit Icons Render Cleanly Without Anti-Aliasing Mud**
    - **Given** Homescreen, Binder, Outliner, and header status indicators
    - **When** project cards, folder/scene rows, sync badges, and hardware status render
    - **Then** crisp 1-bit icons appear cleanly aligned beside labels with sharp pixel edges at `800×480` and `480×800`.

### `US-033` — Generous Card Breathing Room & `F1` Menu/Settings Hierarchy
- **Initiative:** `RD-010` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer using PocketScribe on physical glass, I want `56–64 px` Homescreen/Outliner cards and `30–34 px` Binder rows with balanced internal padding and clear visual hierarchy across `F1` Menu/Settings, so that cards don't feel cramped.
- **Acceptance Criteria:**
  - **Scenario 1: Updated Card & Row Geometry with Fast Selection Redraw**
    - **Given** the updated card/row heights and pagination math
    - **When** navigating `Up`/`Down` in Homescreen, Binder, and Outliner
    - **Then** cards/rows paginate cleanly without clipping, `try_fast_selection_update()` continues to avoid full-screen black flashes, and `phase5_test` assertions are updated and passing.

### `US-034` — Option A Editor Polish (Focus Mode `Ctrl+H`, Crisp Editor Font & Tighter Flush Loop)
- **Initiative:** `RD-010` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a pocket writer drafting in Markdown, I want an XType-style distraction-free Focus Mode (`Ctrl+H` hiding top/bottom chrome), a crisper/larger default editor font option, and tighter keystroke-to-flush responsiveness—without touching `editor.cpp`—so that drafting feels as satisfying as XType while keeping Split-Pane Inspector and Word-Smith `.md` intact.
- **Acceptance Criteria:**
  - **Scenario 1: Distraction-Free Focus Mode & Tighter Flush Path with Zero `editor.cpp` Changes**
    - **Given** an active Markdown document in `editor_ui.cpp`
    - **When** the user toggles Focus Mode (`Ctrl+H`) or types continuously on BLE keyboard
    - **Then** chrome bars hide/restore cleanly, typing updates flush promptly with crisp contrast, `firmware/components/editor/editor.cpp` remains completely untouched, and the Adversarial Subagent Audit returns `PASS`.

---

## ✅ Completed User Stories (`DONE` — `RD-007`)

### `US-027` — ESP-IDF Build (`xteink_x4_classic`) & `< 6.25 MB` OTA Slot Budget Verification
- **Initiative:** `RD-007` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As a firmware engineer preparing PocketScribe for the Xteink X4 v2, I want `idf.py --preset xteink_x4_classic build` to compile cleanly and `idf.py --preset xteink_x4_classic size` to confirm `pocketscribe.bin` fits safely under the `6.25 MB` (`0x640000` = `6,553,600` bytes) `ota_0`/`ota_1` slot budget, so that PocketScribe can coexist with CrossPoint/CrossInk on 16 MB flash.
- **Acceptance Criteria:**
  - **Scenario 1: Clean ESP-IDF Build & Binary Size Under 6.25 MB**
    - **Given** ESP-IDF v5.x/v6.x is installed and `firmware/sdkconfig.defaults.xteink_x4_classic` targets `esp32s3` with `partitions_xteink_x4_classic.csv`
    - **When** `idf.py --preset xteink_x4_classic build` and `idf.py --preset xteink_x4_classic size` run inside `firmware/`
    - **Then** the build succeeds with zero errors, `pocketscribe.bin` is strictly `< 6,553,600` bytes (`6.25 MB`), and `firmware/components/editor/editor.cpp` remains untouched.

### `US-028` — Physical X4 v2 Flash & Bidirectional CrossPoint Dual-Boot Verification
- **Initiative:** `RD-007` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As an Xteink X4 v2 owner running both PocketScribe and CrossPoint/CrossInk, I want to flash PocketScribe (`ota_0`) alongside CrossPoint (`ota_1`) per `docs/xteink-x4-v2-bringup.md` and switch back and forth via `F1 -> System & Storage -> Switch to <CrossPoint>`, so that dual-booting between writing and reading works without rollback loops or NVS corruption.
- **Acceptance Criteria:**
  - **Scenario 1: Bidirectional `otadata` Slot Switching Without Rollback Loops**
    - **Given** a physical Xteink X4 v2 flashed with `bootloader.bin` (`0x0`), `partition-table.bin` (`0x8000`), PocketScribe (`0x10000` `ota_0`), and CrossPoint (`0x650000` `ota_1`) with blanked `otadata` (`0xE000..0xFFFF`)
    - **When** the user triggers `F1 -> System & Storage -> Switch to <CrossPoint>` from PocketScribe and then switches back from CrossPoint to PocketScribe
    - **Then** each reboot lands cleanly in the target firmware slot with zero ESP-IDF rollback loops and preserved shared NVS settings.

### `US-029` — Physical Keystroke-to-Glass Latency Bench (`≤ 100 ms`) & SPI Clock Tuning
- **Initiative:** `RD-007` | **Target KR:** `OKR-01.1` | **Status:** `Done`
- **Narrative:** As a pocket writer on the Xteink X4 v2, I want physical keystroke-to-glass E-Ink latency bench-timed at `≤ 100 ms` across `CONFIG_DRAFTLING_XTEINK_SPI_CLOCK_MHZ` (`5–20 MHz`) with `SSD1677`/`UC8179` Quick LUTs and zero background work on the keystroke path, so that typing feels instantaneous on real E-Ink glass.
- **Acceptance Criteria:**
  - **Scenario 1: Sub-100 ms Keystroke-to-Glass Latency & Clean Full-Frame Refresh**
    - **Given** PocketScribe running on physical Xteink X4 v2 with a paired keyboard and Quick LUTs enabled
    - **When** keystroke-to-glass latency is bench-measured at `5 MHz` and `20 MHz` (`CONFIG_DRAFTLING_XTEINK_SPI_CLOCK_MHZ`)
    - **Then** windowed typing updates achieve `≤ 100 ms` latency without lower-panel fading or ghosting artifacts, and `editor.cpp` remains completely untouched.

### `US-030` — Physical X4 v2 Peripherals & Zero-Power Sleep Stats Burn-In
- **Initiative:** `RD-007` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As a writer using PocketScribe daily on physical Xteink X4 v2 hardware, I want the CW2017 battery gauge, 1-bit SDMMC card, 7 active-low RTC buttons, BLE keyboard pairing, Wi-Fi GitHub sync, and the zero-power white-background Sleep Stats Screen verified on real silicon, so that the device is reliable for everyday drafting.
- **Acceptance Criteria:**
  - **Scenario 1: Peripherals & Sleep Stats Screen on Physical E-Ink Glass**
    - **Given** PocketScribe booted on physical Xteink X4 v2 with a MicroSD card containing a Word-Smith project and `.pocketscribe/index.json`
    - **When** the user navigates via the 7 RTC buttons, pairs a BLE keyboard, checks battery percentage (`CW2017` `0x63`), syncs over Wi-Fi, and enters deep sleep
    - **Then** all peripherals operate reliably and `sleep_stats.cpp` renders a crisp white-background Sleep Stats Screen on physical E-Ink glass with accurate word/scene/battery metrics.

---

## ✅ Completed User Stories (`DONE` — `RD-008`)

### `US-023` — Real GitHub HTTPS Repo & Fine-Grained PAT Sync Validation
- **Initiative:** `RD-008` | **Target KR:** `OKR-02.1` | **Status:** `Done`
- **Narrative:** As a writer syncing my PocketScribe project with a private GitHub repository, I want `git.cfg` (`repo_url`, `branch=main`, `username=x-access-token`, fine-grained PAT `token`) to authenticate and complete HTTPS clone/pull/push cleanly against GitHub's Smart HTTP endpoints, so that real-world remote sync works reliably outside local test servers.
- **Acceptance Criteria:**
  - **Scenario 1: Private GitHub HTTPS Pull & Push with Fine-Grained PAT**
    - **Given** a project containing `git.cfg` with a private GitHub `repo_url`, `branch=main`, `username=x-access-token`, and a fine-grained PAT (`Contents: Read & Write`)
    - **When** the user triggers sync (`F1 -> Synchronize` / `Cmd+G`)
    - **Then** PocketScribe negotiates GitHub Smart HTTP/TLS, pulls remote commits, and pushes local commits without HTTP 401/403/400 or packfile framing errors.
  - **Scenario 2: Auth & Network Error Surface**
    - **Given** an invalid PAT, missing `repo_url`, or unreachable remote
    - **When** sync runs
    - **Then** `git_sync` returns a clear human-readable status message without corrupting local `.git` objects or `ws-structure.md`.

### `US-024` — Obsidian + Word-Smith 1:1 Round-Trip & `.pocketscribe/` Exclusion
- **Initiative:** `RD-008` | **Target KR:** `OKR-02.1` | **Status:** `Done`
- **Narrative:** As an Obsidian + Word-Smith user, I want nested folders, spaces in filenames, strict `---` YAML frontmatter, `ws-structure.md` order/goals, and `.pocketscribe/` exclusion to stay 100% lossless across a GitHub round-trip, so that neither PocketScribe nor Word-Smith corrupts the other's vault metadata.
- **Acceptance Criteria:**
  - **Scenario 1: Lossless Nested Vault Round-Trip**
    - **Given** a vault with nested folders, filenames containing spaces, YAML `---` frontmatter, `ws-structure.md`, and `.pocketscribe/index.json` / `.pocketscribe/config.json`
    - **When** PocketScribe edits, reorders, and pushes to GitHub, and desktop Obsidian + Word-Smith pulls and edits back
    - **Then** all folder hierarchy, spaces in paths, `---` fences, and `ws-structure.md` goals/order remain intact and `.pocketscribe/` files are never committed or pushed.

### `US-025` — Two-Device Concurrent Edit, 3-Way Merge & Index Cache Refresh
- **Initiative:** `RD-008` | **Target KR:** `OKR-02.1` | **Status:** `Done`
- **Narrative:** As a writer editing on both desktop Obsidian and PocketScribe between syncs, I want concurrent edits to scenes and `ws-structure.md` to perform a clean 3-way merge and refresh `.pocketscribe/index.json` automatically after pull, so that word counts, Binder, Outliner, and Sleep Stats stay accurate without manual cache rebuilds.
- **Acceptance Criteria:**
  - **Scenario 1: Concurrent Scene & `ws-structure.md` 3-Way Merge + Cache Refresh**
    - **Given** local uncommitted/committed edits on PocketScribe and diverging remote commits on GitHub
    - **When** sync pulls and merges the remote branch
    - **Then** non-overlapping edits merge cleanly, true conflicts are surfaced safely without silent data loss, and `.pocketscribe/index.json` refreshes from the merged workspace.

### `US-026` — Sync UX Polish, `[SYNC: ON/OFF]` Homescreen State & `git.cfg` Onboarding
- **Initiative:** `RD-008` | **Target KR:** `OKR-02.1` | **Status:** `Done`
- **Narrative:** As a writer using PocketScribe's Homescreen and `F1` Menu, I want `[SYNC: ON]`/`[SYNC: OFF]` badges, sync progress/error messages, and `Menu > Sync > Connect to a GitHub repo...` onboarding to reflect real `git.cfg` + `config.json` state accurately with zero changes to `editor.cpp`, so that configuring and monitoring GitHub sync is effortless.
- **Acceptance Criteria:**
  - **Scenario 1: Accurate `[SYNC: ON/OFF]` & `git.cfg` Onboarding Flow**
    - **Given** projects with and without `git.cfg` / `sync_enabled`
    - **When** the user views the Homescreen, toggles selective sync, or opens `Menu > Sync > Connect to a GitHub repo...`
    - **Then** `[SYNC: ON]`/`[SYNC: OFF]` reflects effective sync state, `git.cfg` setup is clear and atomic, all host ASan/UBSan suites + WASM build pass, `editor.cpp` has zero changes, and the Context-Free Adversarial Subagent Audit returns `PASS`.

---

## ✅ Completed User Stories (`DONE` — `RD-005`)

### `US-017` — Default Cold-Boot Project Homescreen & `Esc` Routing
- **Initiative:** `RD-005` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer powering on my Xteink X4 from a cold boot, I want PocketScribe to land directly on the Project Homescreen (`pocketscribe_nav.cpp`) instead of Draftling's legacy flat file browser, open the Folder Binder on `Enter`, and return to the Homescreen on `Esc` from Binder (while wake-from-sleep still resumes straight into the Prose Editor), so that I never see a confusing raw directory list.
- **Acceptance Criteria:**
  - **Scenario 1: Cold Boot Lands on Project Homescreen**
    - **Given** a cold boot (no active sleep session being restored)
    - **When** the firmware initializes the UI
    - **Then** PocketScribe opens directly on the Project Homescreen (`pocketscribe_nav`) rather than Draftling's legacy file browser.
  - **Scenario 2: `Enter` Opens Folder Binder & `Esc` Returns to Homescreen**
    - **Given** the Project Homescreen is open with a project card selected
    - **When** the user presses `Enter` on the project card, and later presses `Esc` in the Folder Binder
    - **Then** `Enter` opens the Folder Binder scoped to that project, `Esc` from Binder returns to the Project Homescreen, and waking from sleep still resumes directly into the Prose Editor.
  - **Scenario 3: `+ New project` Action Row**
    - **Given** the Project Homescreen is open
    - **When** the user selects the `+ New project` action row and confirms
    - **Then** a new project folder is created cleanly and appears in the Homescreen project list.

### `US-018` — Tight Zero-Gap XType-Inspired Card Grammar (Homescreen & Outliner)
- **Initiative:** `RD-005` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As an Xteink X4 writer reading a 4.3" 1-bit E-Ink screen, I want Project Homescreen and Scene Outliner (`Alt+O`) cards to stack tightly with shared 1 px borders (`0 px` vertical gap, zero blank rows between cards), a thick left-edge selection bar, and concise word/target/sync metadata, so that more projects and scenes fit cleanly on screen with crisp XType-style contrast.
- **Acceptance Criteria:**
  - **Scenario 1: Shared-Border Zero-Gap Cards & Left Selection Bar**
    - **Given** multiple projects on the Homescreen or multiple scenes in the Outliner (`Alt+O`)
    - **When** the card list renders
    - **Then** cards stack with `0 px` vertical gap (shared 1 px horizontal borders, zero blank spacer rows), the selected card shows a thick left-edge selection bar, and `+ New project` / `+ New scene` renders as a tight action row.
  - **Scenario 2: Concise Card Metadata**
    - **Given** a project card or Outliner scene card
    - **When** the card renders
    - **Then** Homescreen cards show project title, word count / doc count, and `[SYNC: ON]`/`[SYNC: OFF]` status cleanly without text clipping or overflow at `800×480` and `480×800`.

### `US-019` — Distinct Folder Binder (1-Line Vault Tree) vs. Scene Outliner (2-Line Story Cards)
- **Initiative:** `RD-005` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer navigating both my whole Obsidian vault and individual chapter scenes, I want Folder Binder (`Alt+B`) to render compact 1-line tree rows (`▾`/`▸`, indent, flag, rolled-up word counts) while Scene Outliner (`Alt+O`) renders 2-line story cards (title, `[DRAFT]`/`[REVISE]`/`[DONE]` badge, `words/target`, synopsis quote) with a clear `Tab` cue in both headers, so that each view has an unmistakable visual role.
- **Acceptance Criteria:**
  - **Scenario 1: Compact 1-Line Binder Tree Rows**
    - **Given** a project with nested folders (`Manuscript/`, `Research/`) and `.md` scenes
    - **When** the Folder Binder (`Alt+B`) renders
    - **Then** each item renders as a compact 1-line tree row showing `▾`/`▸` folder chevrons, indentation, flag/status badge, and rolled-up word count, with a `Tab` cue (`[Tab: Outliner]`) in the header.
  - **Scenario 2: 2-Line Outliner Story Cards & `Tab` Flip**
    - **Given** a folder of scenes in the Scene Outliner (`Alt+O`)
    - **When** the Outliner renders and the user presses `Tab`
    - **Then** each scene renders as a 2-line story card (line 1: title, `[DRAFT]`/`[REVISE]`/`[DONE]` badge, `words/target`; line 2: synopsis quote), the header shows `[Tab: Binder]`, and `Tab` flips cleanly between Binder and Outliner preserving selection context.

### `US-020` — X4 Button Rail, Consistent Headers/Footers & Zero Keystroke-Path Overhead
- **Initiative:** `RD-005` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer using PocketScribe on either the physical X4 Classic or the WebAssembly simulator, I want a right-hand `▲ ▼ ✓ ↩` physical button rail, consistent top breadcrumbs/battery, and bottom shortcut hint bars across Homescreen, Binder, Outliner, and Split-Pane Inspector (`Ctrl+2`/`Ctrl+3`) with zero changes to `editor.cpp`, so that every flow is self-explanatory and typing latency remains untouched.
- **Acceptance Criteria:**
  - **Scenario 1: X4 Button Rail & Unified Chrome**
    - **Given** `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC` or `CONFIG_DRAFTLING_MODEL_WEB`
    - **When** Homescreen, Binder, Outliner, or Split-Pane Inspector (`Ctrl+2`/`Ctrl+3`) renders
    - **Then** the right-hand `▲ ▼ ✓ ↩` button rail is visible and aligned, top headers display breadcrumbs and battery indicator, and bottom bars display accurate shortcut hints for the active view.
  - **Scenario 2: Zero `editor.cpp` Changes, Full Host ASan/UBSan, WASM & Audit Verification**
    - **Given** all Phase 5 UI and routing changes
    - **When** `git diff` is inspected, all ASan/UBSan host test suites (including new Phase 5 tests) run, `EM_CACHE=/tmp/em_cache gmake -C web_client -j8` builds, and the simulator is inspected visually in the browser
    - **Then** `editor.cpp` has zero modifications, all 9+ host ASan/UBSan suites pass, the WebAssembly simulator renders cleanly with zero console errors, and an independent Context-Free Adversarial Subagent Audit returns `PASS`.

### `US-021` — Binder In-Place File (`N`) & Folder (`F`) Creation
- **Initiative:** `RD-005` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer organizing my manuscript and research in the Folder Binder (`Alt+B`), I want `N` (New file) and `F` (New folder) shortcuts right inside the Binder, so that I can create nested folders and `.md` notes without leaving the vault tree.
- **Acceptance Criteria:**
  - **Scenario 1: Create `.md` File (`N`) and Folder (`F`) in Selected Binder Scope**
    - **Given** the Folder Binder is open on a project (with a folder, a file inside a folder, or an empty project)
    - **When** the user presses `N` (New file) or `F` (New folder), types a valid name, and presses `Enter`
    - **Then** `N` creates a `.md` file with strict `---` YAML frontmatter inside the target folder (or project root), `F` creates the subdirectory, the Binder reloads with the new item selected, and path-traversal names (`/`, `\`, `.`, `..`) are rejected safely.

### `US-022` — Binder Move File to Folder (`M`)
- **Initiative:** `RD-005` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer organizing scenes and notes in the Folder Binder (`Alt+B`), I want an `M` (Move file) shortcut that lets me pick any destination folder (including Project Root) and move the selected `.md` file atomically, so that I can reorganize my vault directly on the X4.
- **Acceptance Criteria:**
  - **Scenario 1: Move Selected `.md` File to Chosen Destination Folder**
    - **Given** a `.md` file is selected in the Folder Binder
    - **When** the user presses `M`, picks a destination folder (`(Project Root)` or any project subdirectory), and presses `Enter`
    - **Then** the file is moved via `rename()` without clobbering existing files, `.pocketscribe/index.json` updates its key atomically, and the Binder reloads with the moved file selected in its new folder.

---

## ✅ Completed User Stories (`DONE` — `RD-004`)

### `US-013` — Xteink X4 v2 Pin Map Audit & Configurable Windowed SPI Clock
- **Initiative:** `RD-004` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As a firmware engineer bringing up PocketScribe on the Xteink X4 v2 ("Classic"), I want `boards/xteink_x4_classic.h` cross-checked against XType's verified `[env:x4c]` / FreeInk SDK pin map and `display_xteink_epd.cpp`'s SPI clock exposed via Kconfig (`5 MHz` safe default, up to `20 MHz` for windowed quick-update benchmarking), so that X4 v2 hardware bring-up and latency tuning require zero code edits.
- **Acceptance Criteria:**
  - **Scenario 1: Verified X4 v2 Pin Map & Quick-Refresh Defaults**
    - **Given** `firmware/main/boards/xteink_x4_classic.h`, `firmware/components/display/display_xteink_epd.cpp`, and `firmware/sdkconfig.defaults.xteink_x4_classic`
    - **When** the X4 v2 pin assignments (power latch, SPI, I2C/CW2017, SDMMC 1-bit + power-en, 7 active-low RTC buttons) are cross-checked against FreeInk/XType `[env:x4c]`
    - **Then** every GPIO matches the verified X4 Classic wiring, `CONFIG_DRAFTLING_EPD_SSD1677_QUICK` and `CONFIG_DRAFTLING_EPD_UC8179_QUICK` remain enabled by default, and `CONFIG_DRAFTLING_XTEINK_SPI_CLOCK_MHZ` allows selecting `5` (safe OEM default) through `20` MHz cleanly via Kconfig.

### `US-014` — CrossPoint-Aligned Dual-Boot Partition Table (`BL-004`) & Direct `BootRecord` Switcher
- **Initiative:** `RD-004` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As an Xteink X4 v2 owner running PocketScribe alongside CrossPoint/CrossInk, I want `firmware/partitions_xteink_x4_classic.csv` aligned to CrossPoint/XType's exact dual-boot offsets (`otadata` at `0xE000`, 6.25 MB `ota_0` at `0x10000` and `ota_1` at `0x650000`) and a safe direct `BootRecord` `otadata` slot switcher accessible from the System menu, so that switching firmwares never triggers ESP-IDF rollback loops or corrupts shared NVS.
- **Acceptance Criteria:**
  - **Scenario 1: Exact CrossPoint/XType Dual-Boot Partition Layout**
    - **Given** `firmware/partitions_xteink_x4_classic.csv` and `firmware/partitions_dual.csv`
    - **When** the partition offsets and sizes are inspected
    - **Then** `nvs` is at `0x9000` (`0x5000`), `otadata` is at `0xE000` (`0x2000`), `ota_0` is at `0x10000` (`0x640000` = 6.25 MB), `ota_1` is at `0x650000` (`0x640000` = 6.25 MB), `spiffs` is at `0xC90000` (`0x360000`), and `coredump` is at `0xFF0000` (`0x10000`).
  - **Scenario 2: Safe Direct `BootRecord` `otadata` Slot Switching Without Rollback Loops**
    - **Given** two 4 KB `otadata` sectors and a valid ESP32 app image (`0xE9` magic + `0xABCD5432` app descriptor magic at offset 32) in the alternate OTA slot
    - **When** `dual_boot` computes the next boot record and writes it to the inactive `otadata` sector
    - **Then** `sizeof(BootRecord) == 32`, `sequence` is the smallest integer `> active_sequence` satisfying `(sequence - 1) % 2 == dest_slot`, `state` is `0xFFFFFFFFu` (`ESP_OTA_IMG_UNDEFINED`), `label[20]` is `0xFF`, `crc` matches `esp_rom_crc32_le(UINT32_MAX, &sequence, 4)`, the write targets the inactive sector so power loss preserves the current slot, and invalid/empty alternate slots are rejected cleanly.

### `US-015` — Minimalist Zero-Power White-Background Sleep Stats Screen
- **Initiative:** `RD-004` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As a writer putting my Xteink X4 v2 to sleep between drafting sessions, I want `pre_sleep_autosave()` to render a minimalist, zero-power white-background Sleep Stats Screen pulling active project word count, target progress, scene count, active scene, and battery percentage from `.pocketscribe/index.json` instead of wiping blank white, so that my E-Ink display shows motivating writing progress at 0 mA.
- **Acceptance Criteria:**
  - **Scenario 1: White-Background Stats Rendering from `.pocketscribe/index.json`**
    - **Given** an active project with `.pocketscribe/config.json`, `.pocketscribe/index.json`, and an active scene
    - **When** `pre_sleep_autosave()` invokes the isolated `sleep_stats` renderer before `display_full_refresh()`
    - **Then** the framebuffer clears to pure white (`0xFF`), draws crisp black-ink (`0x00`) typography showing the project label, total words, target progress bar (when target > 0), scene count/status summary, active scene title, and battery percentage (when available) cleanly in both `800×480` landscape and `480×800` portrait orientations with > 90% white background coverage.
  - **Scenario 2: Graceful Fallback on Missing/Corrupt Index or Unmounted SD**
    - **Given** no active project, an empty/corrupt `.pocketscribe/index.json`, or an unavailable SD card
    - **When** the Sleep Stats Screen renders
    - **Then** it renders a clean minimalist `POCKETSCRIBE` sleep screen without crashing or out-of-bounds pixel writes.

### `US-016` — Isolated Phase 4 Modules, Zero Keystroke-Path Overhead & Full Verification
- **Initiative:** `RD-004` | **Target KR:** `OKR-03.1` | **Status:** `Done`
- **Narrative:** As a firmware engineer protecting XType-class typing speed and dual-boot reliability, I want all Phase 4 dual-boot and sleep-stats logic isolated in `dual_boot.cpp` and `sleep_stats.cpp` with zero changes to `editor.cpp`, full ASan/UBSan host tests, a clean LVGL 9.6 WebAssembly build, and an independent adversarial audit, so that Phase 4 ships with zero regressions.
- **Acceptance Criteria:**
  - **Scenario 1: Zero `editor.cpp` Changes, Full Host ASan/UBSan & WASM Verification**
    - **Given** `dual_boot.cpp` and `sleep_stats.cpp` registered in `firmware/components/editor/CMakeLists.txt` (auto-picked up by `linux/draftling.mk` and `web_client/client.mk`)
    - **When** all host ASan/UBSan test suites (including the new Phase 4 `dual_boot` + `sleep_stats` suite) and `EM_CACHE=/tmp/em_cache gmake -C web_client -j8` run
    - **Then** `git diff` shows zero modifications to `editor.cpp`, all 8 host ASan/UBSan test suites pass with zero sanitizer errors, the LVGL 9.6 WebAssembly build links cleanly, exact ESP-IDF build/flash/size commands are documented, and an independent Context-Free Adversarial Subagent Audit returns `PASS`.

---

## ✅ Completed User Stories (`DONE` — `RD-003`)

### `US-009` — Linked Frontmatter Inspector Mode (Secondary Pane Default)
- **Initiative:** `RD-003` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a novel writer drafting a scene in Pane 0, I want the secondary split pane (`s_panes[1]`) to default to a Linked Frontmatter Inspector that automatically follows the active scene's YAML properties (`title`, `synopsis`, `tags`, Word-Smith flag/target, custom keys) and allows inline editing when focused via `Ctrl+Tab`, so that I can keep scene beats in view without breaking my prose flow.
- **Acceptance Criteria:**
  - **Scenario 1: Auto-Following Active Scene Metadata**
    - **Given** split mode is active (`Ctrl+2` or `Ctrl+3`) in Linked Frontmatter Inspector mode
    - **When** the user switches the active document in Pane 0 to a different `.md` scene
    - **Then** the Inspector automatically reloads and renders that scene's YAML frontmatter and Word-Smith goal/flag metadata cleanly for both `800×480` landscape and `480×800` portrait layouts without touching `editor.cpp`'s keystroke path.
  - **Scenario 2: Inline Frontmatter Editing & Strict `---` Write-Back**
    - **Given** the user switches focus to the Linked Frontmatter Inspector via `Ctrl+Tab`
    - **When** the user selects a property (e.g., `synopsis` or `status`) and saves an inline edit
    - **Then** the scene file's YAML frontmatter is updated atomically with strict `---` fences preserving unknown keys and prose verbatim, and `.pocketscribe/index.json` is updated incrementally.

### `US-010` — Keyboard-Only Pinned Research Reference & `Alt+P` Fuzzy Quick Picker
- **Initiative:** `RD-003` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer consulting character sheets or world-building notes while drafting, I want a keyboard-only `Alt+P` fuzzy quick picker (ranking recently pinned files first) that pins any project `.md` file into `s_panes[1]` using Draftling's `EDITOR_MAX_DOCS=2` pool and lets me switch focus with `Ctrl+Tab` or unpin back to the Linked Inspector, so that I can reference or jot notes in research files without leaving the keyboard.
- **Acceptance Criteria:**
  - **Scenario 1: Fuzzy Quick Picker with Recents-First Ranking & Pinning**
    - **Given** a project containing nested manuscript and research `.md` files and a recent-pins history
    - **When** the user presses `Alt+P`, types a fuzzy/substring query, and presses `Enter` on a match
    - **Then** recently pinned files rank first when the query is empty, fuzzy matches rank deterministically by match quality, and `Enter` opens the selected file into `s_panes[1]` via Draftling's 2-doc pool.
  - **Scenario 2: Unpin to Linked Inspector & `Ctrl+Tab` Pane Switching**
    - **Given** a research note is pinned in `s_panes[1]`
    - **When** the user presses `Ctrl+Tab` to switch panes or triggers unpin (e.g., `Alt+P` -> `[Inspector: Active Scene]` or unpin action)
    - **Then** `Ctrl+Tab` switches keyboard focus cleanly between Pane 0 and Pane 1, unpinning switches Pane 1 back to Linked Frontmatter Inspector mode for the active scene, and `Esc` inside the picker cancels without changing Pane 1.

### `US-011` — Per-Project Split Ratio & Pinned Reference Persistence
- **Initiative:** `RD-003` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer working across multiple projects on my X4, I want my chosen split ratio (`50/50` via `Ctrl+2`, `2/3` or `1/3` via `Ctrl+3`) and `last_pinned_file` to persist atomically per project in `.pocketscribe/config.json`, so that each book remembers its preferred reference layout and gracefully falls back if a pinned file was deleted or renamed.
- **Acceptance Criteria:**
  - **Scenario 1: Atomic Config Persistence of `split_ratio` & `last_pinned_file`**
    - **Given** an active project with `.pocketscribe/config.json`
    - **When** the user changes the split ratio (`Ctrl+2` / `Ctrl+3`) or pins/unpins a research note via `Alt+P`
    - **Then** `split_ratio` (`"50/50"`, `"2/3"`, `"1/3"`) and `last_pinned_file` (project-relative path or `""`) are saved atomically via `project_config_save()` without clobbering `sync_enabled`, `label`, or `manuscript_folder`.
  - **Scenario 2: Safe Project Restore & Missing-File Fallback**
    - **Given** a project whose `.pocketscribe/config.json` specifies a `split_ratio` and a `last_pinned_file` that no longer exists on disk (or traverses outside the project)
    - **When** the project's inspector state is restored
    - **Then** the saved `split_ratio` is restored safely (defaulting to `"2/3"` on invalid values) and missing or unsafe `last_pinned_file` paths fall back cleanly to Linked Frontmatter Inspector mode without crashing.

### `US-012` — Isolated `inspector_ui` Module, Zero Keystroke-Path Overhead & Full Verification
- **Initiative:** `RD-003` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a firmware engineer protecting XType-class E-Ink typing speed, I want all Phase 3 split-pane inspector and quick-picker logic isolated in `inspector_ui.cpp` / `private_include/inspector_ui.h` with minimal hooks in `editor_ui.cpp` and zero changes to `editor.cpp`, so that typing latency stays strictly unchanged (0 ms overhead) and all host and WebAssembly builds remain clean.
- **Acceptance Criteria:**
  - **Scenario 1: Zero `editor.cpp` Keystroke-Path Changes & Full Test/WASM Verification**
    - **Given** `inspector_ui.cpp` registered in `firmware/components/editor/CMakeLists.txt` (and auto-picked up by `linux/draftling.mk` and `web_client/client.mk`)
    - **When** all host ASan/UBSan test suites (`editor/test/*/run.sh` + `git_sync/test/host/run.sh`) and the LVGL 9.6 WebAssembly build (`EM_CACHE=/tmp/em_cache gmake -C web_client -j8`) run
    - **Then** `git diff` shows zero modifications to `editor.cpp`, every host ASan/UBSan test passes with zero memory/sanitizer issues, the WebAssembly build links cleanly, and an independent adversarial subagent audit approves all acceptance criteria.

---

## ✅ Completed User Stories (`DONE` — `RD-002`)

### `US-005` — Project Homescreen & Selective Sync Toggle
- **Initiative:** `RD-002` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As an Obsidian writer with multiple book projects on my Xteink X4, I want a minimalist Project Homescreen listing labeled projects with recursive document/word counts and a per-project selective sync toggle persisted in `.pocketscribe/config.json`, so that I can pick which project to draft and control which projects sync over Git without syncing archived drafts.
- **Acceptance Criteria:**
  - **Scenario 1: Labeled Project Listing & Selective Sync Persistence**
    - **Given** an SD card with multiple Obsidian project folders containing nested `.md` files and `.pocketscribe/index.json`
    - **When** the Project Homescreen loads and the user toggles selective sync (`Space` / `S`) on a project
    - **Then** each project row displays its label, recursive `.md` count, cached word count, and `[SYNC: ON]`/`[SYNC: OFF]` indicator, and toggling persists `sync_enabled` atomically to `.pocketscribe/config.json`.
  - **Scenario 2: Missing/Corrupt Config Fallback & Nested Project Paths**
    - **Given** a project folder with no `.pocketscribe/config.json` (or malformed JSON) and nested scene paths such as `Manuscript/01_Act_One/The_Letter.md`
    - **When** project config is loaded and `project_of_path()` / `project_get_last_file()` are queried
    - **Then** config defaults safely to `sync_enabled = true` and `manuscript_folder = ""` without crashing, and nested relative paths resolve cleanly inside the project.

### `US-006` — Modal Folder & File Binder (`Alt+B`)
- **Initiative:** `RD-002` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer organizing chapters and research in user-defined Obsidian folders, I want a keyboard-driven Modal Binder (`Alt+B`) mirroring arbitrary-depth folders in Word-Smith order with rolled-up folder word counts from `.pocketscribe/index.json`, so that I can navigate any vault layout instantly on a 4.3" E-Ink screen without scanning every file on open.
- **Acceptance Criteria:**
  - **Scenario 1: Arbitrary-Depth Tree, Word-Smith Order & File Open**
    - **Given** a project with nested folders (`Manuscript/01_Act_One/`, `Research/Characters/`), `ws-structure.md`, and `.pocketscribe/index.json`
    - **When** the user opens the Binder (`Alt+B`), expands/collapses folders (`Left`/`Right`/`Enter`), and presses `Enter` on a `.md` file
    - **Then** folders and files render in `ws-structure.md` order (alphabetical fallback for unlisted items) with aggregated folder word counts and status badges, and `Enter` opens the selected file in the Prose Editor.
  - **Scenario 2: Unlisted Folders, Spaces in Filenames & Escape Cancel**
    - **Given** deeply nested folders with spaces in names (e.g., `Sample Novel/Manuscript/Test 2.md`) and items absent from `ws-structure.md`
    - **When** the Binder renders and the user presses `Esc`
    - **Then** unlisted items sort case-insensitively alphabetically after ordered items without crashing, and `Esc` closes the Binder leaving the active editor document unchanged.

### `US-007` — Scene Outliner & Atomic Word-Smith Reordering (`Alt+O`)
- **Initiative:** `RD-002` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a novel writer structuring scenes in Word-Smith, I want a keyboard-driven Scene Outliner (`Alt+O`) displaying Word-Smith order, frontmatter synopses, flags, and `words/target` progress with `Alt+Up`/`Alt+Down` reordering and inline synopsis (`E`) / flag (`S`) editing, so that I can reshape chapters on the X4 with atomic write-back to `ws-structure.md` and YAML frontmatter.
- **Acceptance Criteria:**
  - **Scenario 1: Outliner Cards & Atomic `Alt+Up`/`Alt+Down` Reordering**
    - **Given** a manuscript folder with scenes ordered in `ws-structure.md` and cached in `.pocketscribe/index.json`
    - **When** the user opens the Outliner (`Alt+O`), presses `Alt+Up` or `Alt+Down` on a scene, and closes the Outliner
    - **Then** the scene moves in the list and `ws-structure.md` is written atomically preserving `<!-- wordsmith:structure:start/end -->` markers and all untouched sections verbatim.
  - **Scenario 2: Boundary Bounds, Inline Synopsis/Flag Edits & Responsive Layout**
    - **Given** the Outliner is open at either `800×480` landscape or `480×800` portrait resolution
    - **When** the user presses `Alt+Up` on the first scene, `Alt+Down` on the last scene, or edits a synopsis (`E`) / flag (`S`)
    - **Then** out-of-bounds moves are safe no-ops, synopsis edits write back YAML frontmatter with strict `---` fences and update `.pocketscribe/index.json` incrementally, flag edits update `ws-structure.md` goals atomically, and card rows adapt cleanly to both orientations.

### `US-008` — Instant `Tab` / `Alt+B` / `Alt+O` Modal Navigation & Build Integration
- **Initiative:** `RD-002` | **Target KR:** `OKR-01.2` | **Status:** `Done`
- **Narrative:** As a writer switching fluidly between folder navigation, scene outlining, and prose drafting, I want instant `Tab` flipping between Binder and Outliner preserving the highlighted folder/scene context and global `Alt+B`/`Alt+O` shortcuts from the Editor, so that moving between macro structure and micro drafting feels effortless with zero added keystroke latency.
- **Acceptance Criteria:**
  - **Scenario 1: Context-Preserving `Tab` / `Alt+B` / `Alt+O` Transitions**
    - **Given** the Editor is open on a scene inside a project folder
    - **When** the user presses `Alt+B` to open Binder, `Tab` (or `Alt+O`) to flip to Outliner, and `Tab` (or `Alt+B`) to flip back to Binder
    - **Then** the Outliner opens scoped to the Binder's highlighted folder/scene, flipping back selects the same scene in the Binder, and `Enter` opens the scene in the Editor.
  - **Scenario 2: Zero Keystroke-Path Overhead & Clean Build Integration**
    - **Given** the isolated Phase 2 modules (`project_config.cpp`, `binder_ui.cpp`, `outliner_ui.cpp`, `pocketscribe_nav.cpp`) registered in `CMakeLists.txt` and `linux/draftling.mk`
    - **When** all host ASan/UBSan test suites and `editor.cpp` typing tests run
    - **Then** `editor.cpp`'s keystroke insertion path remains completely untouched, and all Phase 1 and Phase 2 host test suites pass with zero memory or sanitizer errors.

---

## ✅ Completed User Stories (`DONE` — `RD-001`)

### `US-001` — Markdown-Only Firmware Base & Legacy Format Removal
- **Initiative:** `RD-001` | **Target KR:** `OKR-02.1` | **Status:** `Done`
- **Narrative:** As a writer using Obsidian exclusively, I want PocketScribe to fork Draftling with `.fountain`, `.txt`, and the built-in EPUB reader cleanly removed, so that the firmware binary stays lean for the 6.25 MB dual-boot slot and the UI stays minimalist.
- **Acceptance Criteria:**
  - **Scenario: Clean Markdown-Only Build**
    - **Given** the forked Draftling firmware workspace
    - **When** `.fountain`, `.txt`, `epub.cpp`, `book_image.cpp`, and `book_jpeg.c` are removed from `components/editor` and `git_sync`'s `is_doc()`
    - **Then** the Linux simulator and host unit tests compile with zero errors and only `.md` files are listed or synced.

### `US-002` — YAML Frontmatter Splitter & Word-Smith Safe Writer
- **Initiative:** `RD-001` | **Target KR:** `OKR-02.1` | **Status:** `Done`
- **Narrative:** As a writer outlining in Word-Smith, I want PocketScribe to parse and update YAML frontmatter (`synopsis`, `tags`, custom properties) while hiding the frontmatter block in the Prose Editor, so that I draft clean prose without ever breaking Word-Smith's word counts.
- **Acceptance Criteria:**
  - **Scenario: Prose Offset Hiding & Strict `---` Fence**
    - **Given** a Markdown scene starting with `---` YAML frontmatter on line 1
    - **When** `frontmatter.cpp` parses and writes back an edited `synopsis` property
    - **Then** the Prose Editor starts at `body_offset` below the closing `---`, preserves unknown keys verbatim, deletes cleared keys instead of writing empty strings, and always closes with `---` (never `...`).

### `US-003` — Word-Smith Structure Parser & Instant Index Cache
- **Initiative:** `RD-001` | **Target KR:** `OKR-02.1` | **Status:** `Done`
- **Narrative:** As a writer organizing chapters in Word-Smith, I want PocketScribe to parse `ws-structure.md` (order, targets, flags, custom columns) and maintain `.pocketscribe/index.json`, so that opening the Binder or Outliner is instant without freezing the ESP32.
- **Acceptance Criteria:**
  - **Scenario: Real-World `Sample Novel` Fixture Round-Trip**
    - **Given** the real `Sample Novel` `ws-structure.md` fixture containing spaces in paths, nested paths under `### order: Sample Novel`, `### columns: user`, and `### goals: notes`
    - **When** `ws_structure.cpp` parses, reorders a scene, and writes back atomically
    - **Then** both `<!-- wordsmith:structure:start/end -->` markers and all untouched sections are preserved verbatim, no empty sections are emitted, and `.pocketscribe/index.json` updates only modified entries (verified under ASan host tests).

### `US-004` — Recursive Nested-Folder Git Sync & 3-Way Merge
- **Initiative:** `RD-001` | **Target KR:** `OKR-02.1` | **Status:** `Done`
- **Narrative:** As a writer with nested Obsidian folders (`Manuscript/`, `Research/Characters/`, `Research/Places/`), I want PocketScribe's `git_sync` engine to recursively scan, commit, pull, and 3-way merge subdirectories, so that my X4 syncs 1:1 with Obsidian Git / GitHub.
- **Acceptance Criteria:**
  - **Scenario: Two-Device Nested Folder 3-Way Merge**
    - **Given** two simulated devices sharing a bare Git repo with nested folders and spaces in filenames (e.g., `Sample Novel/Manuscript/Test 2.md`)
    - **When** Device A edits `Test 2.md` and Device B edits `Research/Timeline.md` and both sync via `git_sync`
    - **Then** the ASan host test (`firmware/components/git_sync/test/host/run.sh`) passes with both changes cleanly merged and `.pocketscribe/` ignored.

---

## 📌 Operational Backlog Items (`BL-XXX`)

| ID | Title | Category | Severity | Status | Linked RD | Target KR | Impact & Evidence |
| :--- | :--- | :--- | :---: | :---: | :---: | :---: | :--- |
| **BL-001** | Upstream `git_sync` skips nested subdirectories | Sync Architecture | Critical | Done | `RD-001` | `OKR-02.1` | `git_sync.cpp:254-330` and `git_merge.c:626-747` only track flat files; blocks 1:1 Obsidian folder syncing. |
| **BL-002** | YAML `...` closer breaks Word-Smith word counts | Data Integrity | High | Done | `RD-001` | `OKR-02.1` | `word-smith/src/core/text-engine.ts:1506-1507` only closes frontmatter on `---`; writing `...` causes the entire scene to count as 0 words. |
| **BL-003** | Vault-wide `ws-structure.md` has spaces & nested `order:` paths | Data Integrity | High | Done | `RD-001` | `OKR-02.1` | Real `Sample Novel` fixture showed spaces in filenames and subfolder paths directly under `### order: Sample Novel`; parser must match full vault-relative paths. |
| **BL-004** | Draftling partition table mismatches CrossPoint dual-boot offsets | Hardware / Dual-Boot | Critical | Done | `RD-004` | `OKR-03.1` | Aligned `partitions_xteink_x4_classic.csv` & `partitions_dual.csv` to CrossPoint/XType exact offsets (`otadata` @ `0xE000`, 6.25 MiB `ota_0`/`ota_1` @ `0x10000`/`0x650000`) and implemented direct `BootRecord` switcher (`dual_boot.cpp`, `US-014`). |
| **BL-005** | `inspector_ui.cpp` and `sleep_stats.cpp` miss `Word-Smith/ws-structure.md` | Data Integrity | High | Done | `RD-007` | `OKR-02.1` | Word-Smith's default `structurePath` is `Word-Smith/ws-structure.md` (`preamble.ts:4799`), but `inspector_ui.cpp:195` & `sleep_stats.cpp:187` only checked `<project>/ws-structure.md`. Extracted shared `ws_find_structure_file()` in `ws_structure.cpp` for Binder, Outliner, Inspector, and Sleep Stats. |
| **BL-006** | `Word-Smith/` internal plugin folder still appears in X4 Binder | UX / Cleanliness | Medium | Done | `RD-007` | `OKR-02.1` | `binder_ui.cpp` (`scan_dirs()`, `collect_dirs_rec()`), `project_config.cpp` (`count_md_recursive()`, `HomeScreenModel::refresh()`), and `projects.cpp` (`project_list()`, `project_stats_walk()`) now skip `Word-Smith` directories and `ws-settings.md` alongside `ws-structure.md`, while `ws_find_structure_file()` continues reading/writing `Word-Smith/ws-structure.md` behind the scenes (`v0.8.3`, verified by `test_bl006_hide_word_smith_folder` in `phase5_test`). |
| **BL-007** | Top line in Prose Editor is clipped by physical X4 bezel | Hardware / Display UX | High | Done | `RD-012` | `OKR-01.1` | `display_margins.cpp:21` sets `DEFAULT_MARGIN_H = 12` on `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC` while leaving `s_top = 0, s_bottom = 0`; added `DEFAULT_MARGIN_V = 12` (`US-040`, `v0.11.0`). |
| **BL-008** | Secondary pane still displays right-hand button icons | Pocket Writing UX | Medium | Done | `RD-012` | `OKR-01.2` | Removed the `24 px` right-hand rail (`LV_SYMBOL_UP`/`DOWN`/`OK`/`LEFT`) from `paint_inspector_panel()` in `inspector_ui.cpp` (`US-041`, `v0.11.0`). |
| **BL-009** | Editing tags & 2-pane mode trigger excessive E-Ink blinking | E-Ink Performance | High | Done | `RD-012` | `OKR-01.1` | Added `try_fast_prompt_update()` in `pocketscribe_nav.cpp` and state caching in `paint_inspector_panel()` (`inspector_ui.cpp`) to avoid full-screen E-Ink flashes (`US-042`, `v0.11.0`). |
| **BL-010** | Switch editor font to Lexend Deca 14pt with text anti-aliasing | Typography / UX | Medium | Done | `RD-012` | `OKR-01.1` | Generated 4-bit anti-aliased LVGL Lexend Deca fonts (`ps_font_lexend_16/20/22`) and wired them into `body_font()` in `editor_ui.cpp` (`US-043`, `v0.11.0`). |
| **BL-011** | Missing `PageUp` and `PageDown` keyboard shortcuts | Pocket Writing UX | Medium | Done | `RD-013` | `OKR-01.2` | Added `PageUp`/`PageDown` (and `Ctrl+Up`/`Ctrl+Down`) page jumping across Homescreen, Binder, Outliner (`pocketscribe_nav.cpp`), and `Alt+P` QuickPicker (`inspector_ui.cpp`) (`US-044`, `v0.12.0`). |
| **BL-012** | Pressing `Enter` does not auto-continue Markdown bullets | Pocket Writing UX | Medium | Done | `RD-013` | `OKR-01.2` | Implemented `md_enter(bool shift)` in `md_editor.cpp` for automatic `- ` / `* ` / `+ ` bullet continuation and empty-bullet exit (`US-045`, `v0.12.0`). |
| **BL-013** | Note pinning (`Alt+P`) cannot cross folders or projects | Pocket Writing UX | Medium | Done | `RD-013` | `OKR-01.2` | Extended `QuickPinPickerModel` and `resolve_pin_abs_path()` (`inspector_ui.cpp`) for cross-folder and cross-project note pinning (`@Project/path/file.md`) (`US-047`, `v0.12.0`). |
| **BL-014** | Sleep Stats screen needs additional stats & `ws-history.md` support | Hardware / Telemetry | Medium | Done | `RD-014` | `OKR-03.1` | Implemented `sleep_stats_find_history_file()`, `ws-history.md` parser/atomic updater, `.pocketscribe/sleep_state.json` session delta baseline (with Git-sync reset in `pocketscribe_nav.cpp`), and extended Sleep Stats rendering in `sleep_stats.cpp` with graceful fallback when `Word-Smith/` is absent or clock is unset (`phase4_test` `194 checks`, `phase5_test` `123 checks`, `phase3_test` `81 checks`, `phase2`, WASM, ESP-IDF `xteink_x4_classic`). |
| **BL-015** | Binder and Outliner display YAML `title` key instead of `.md` filename | Pocket Writing UX | Medium | Done | `RD-013` | `OKR-01.2` | Updated `binder_ui.cpp` and `outliner_ui.cpp` to display `.md` filename stems instead of YAML `title` (`US-046`, `v0.12.0`). |
| **BL-016** | Writing new file/project/scene names flashes excessively | E-Ink Performance | High | Done | `RD-015` | `OKR-01.1` | Fixed `s_lbl_prompt_val` live in-place updates in `pocketscribe_nav.cpp` (`US-052`, `v0.13.0`). |
| **BL-017** | Excessive E-Ink flashing when navigating non-editor screens | E-Ink Performance | High | Done | `RD-015` | `OKR-01.1` | Skipped `huge` full-refresh promotion on `UC8279` (`display_xteink_epd.cpp`) and removed unconditional `display_request_full_refresh()` / `display_clear(0xFF)` calls in `pocketscribe_nav.cpp`, `editor_ui.cpp`, and `inspector_ui.cpp` (`US-052`, `v0.13.0`). |
| **BL-018** | No onboard way to delete files in Binder/Outliner | Pocket Writing UX | Medium | Done | `RD-013` | `OKR-01.2` | Added `[X] Del` onboard file deletion with confirmation prompt and `.pocketscribe/index.json` cleanup in `binder_ui.cpp`, `outliner_ui.cpp`, and `pocketscribe_nav.cpp` (`US-048`, `v0.12.0`). |
| **BL-019** | Reorganize `F1` Menu & Settings into minimal top-level + clean sublevels | Pocket Writing UX | Medium | Done | `RD-015` | `OKR-01.2` | Reorganized `F1` Menu to `Settings...` (`Device`, `Connectivity`, merged `System` with `Version` screen), `Sync...` (all Git-configured projects), `Storage...`, `Help (Ctrl+/)`, `Sleep now (Ctrl+P)` (`US-049`, `v0.13.0`). |
| **BL-020** | Remove "Sync via Browser" and Wi-Fi Web File Server | UX / Cleanliness | Medium | Done | `RD-015` | `OKR-01.2` | Removed `Sync via browser...` and `Web file server...` from `F1` menus in `editor_ui.cpp` (`US-050`, `v0.13.0`). |
| **BL-021** | Display keyboard shortcut beside each `F1` Menu / Setting item | Pocket Writing UX | Low | Done | `RD-015` | `OKR-01.2` | Added inline shortcut labels `(Ctrl+G)`, `(Ctrl+W)`, `(Ctrl+/)`, `(Ctrl+P)` to `F1` Menu items (`US-051`, `v0.13.0`). |
| **BL-022** | Wrap-around cursor navigation on all menus and lists | Pocket Writing UX | Low | Done | `RD-016` | `OKR-01.2` | Implemented modulo/boundary wrap-around for `Up`/`Down` across `project_config.cpp` (`HomeScreenModel`), `binder_ui.cpp` (`BinderModel`), `outliner_ui.cpp` (`OutlinerModel`), `inspector_ui.cpp` (`FrontmatterInspectorModel`, `QuickPinPickerModel`), `pocketscribe_nav.cpp` (`+ New project`, `+ New scene`, Move Picker), and `editor_ui.cpp` (`F1` Menu, Settings, Theme/Layouts/FWU/Wi-Fi Scan/RootDocs/Format/USB MSC/File Browser), while preserving `PageUp`/`PageDown` clamping (`phase5_test` `142 checks`, `phase4_test` `194 checks`, `phase3_test` `81 checks`, `phase2`, WASM, ESP-IDF `xteink_x4_classic`). |
| **BL-023** | Add Typewriter (centered active line) and Pagination (page-flip) writing modes alongside Scroll & Focus | Pocket Writing UX | Medium | Open | `RD-022` | `OKR-01.2` | PocketScribe currently supports Scroll (default) and Focus (`Ctrl+H`) modes. Adding MicroSlate-style **Typewriter** (single active line centered vertically for distraction-free flow) and **Pagination** (full-page flips eliminating per-line scroll E-Ink refreshes) would give long-form drafters more focused E-Ink writing modes with zero keystroke-path overhead. |
| **BL-024** | Fast BLE keyboard wake-to-type via cached GATT handles (avoid reconnect discovery delay) | Hardware / BLE | Medium | Done | `RD-019` | `OKR-04.2` | Resolved in `US-086`: enabled `CONFIG_BT_GATTC_CACHE_NVS_FLASH=y` in `sdkconfig.defaults.xteink_x4_classic`, added `esp_ble_gattc_cache_clean()` invalidation on `ble_keyboard_forget_all()` (immediate + `s_forget_stack_pending`) and on failed `esp_hidh_dev_open()` after `s_link_up` for clean full-discovery fallback. |
| **BL-025** | Automatic SD-card backup & restore of device preferences, Wi-Fi & paired keyboard metadata | Hardware / Reliability | Medium | Open | `RD-020` | `OKR-03.1` | Currently device prefs, Wi-Fi credentials, and paired keyboard lists live solely in internal NVS flash and are lost on full flash erases or hardware swaps. Mirror non-sensitive prefs/config into `.pocketscribe/device_backup.json` (`sd_backup.h` pattern) and auto-restore on boot when NVS is empty. |
| **BL-026** | Debug-only key-to-ink latency profiler (`BLE arrival -> draw -> SPI push -> EPD BUSY`) | E-Ink Performance | Low | Done | `RD-021` | `OKR-01.1` | Added compile-gated `key_latency.h` (`CONFIG_DRAFTLING_KEY_LATENCY_PROFILER`, `default n`) with shared `g_ps_key_lat_slots[3]` external linkage, zero-cost inline no-ops when disabled, and `display_xteink_epd.cpp` / `editor_ui.cpp` instrumentation (`US-103`, Auditor `APPROVED`). |
| **BL-027** | Explicit `Ctrl+E` Clean vs. Fast E-Ink refresh mode toggle | E-Ink Performance | Low | Done | `RD-021` | `OKR-01.1` | Implemented live Clean/Fast toggle (`Ctrl+Shift+R`, avoiding collision with `Ctrl+E` Folder Binder) with NVS persistence (`epdrefresh`/`clean`), `KeyAction::EditorToggleRefreshMode`, and Beta timing presets `Balanced` / `Fast 1–3` (`US-101`, `US-102`, Auditor `APPROVED`). |
| **BL-028** | Active battery optimization audit: Tickless Idle, BLE Modem Sleep & configurable BLE TX power | Hardware / Power | High | Done | `RD-019` | `OKR-04.2` | Resolved in `US-084` & `US-085`: enabled `CONFIG_PM_ENABLE`, `CONFIG_FREERTOS_USE_TICKLESS_IDLE`, `CONFIG_BT_CTRL_MODEM_SLEEP` (`MAIN_XTAL`), `light_sleep_enable=true`, and `usb_msc` `ESP_PM_NO_LIGHT_SLEEP` lock; added `ble_tx_power_t` (`-9 dBm` default via `CONFIG_BT_CTRL_DFT_TX_POWER_LEVEL_N9` + `esp_ble_tx_power_set()`) with NVS persistence and `Connectivity` UI selector. |
| **BL-029** | Prune dormant upstream components, dead `editor_ui.cpp` features, multi-script bloat & non-X4 boards (`F-01`, `F-07`, `F-17`, `F-26`, §5A–5C) | Firmware & Codebase Hygiene | Critical | Done | `RD-023` | `OKR-04.1` | Removed `fw_update` (`F-01`, `F-07`, FWU UI bugs), `wifi_file_server`/`kermit` (`F-17`), `draftbox`, `usb_kbd` (Med race), dead EPUB/Fountain/`newfmt` (`F-26`), multi-script fonts/`harfbuzz`/`ime`/LVGL widgets, and ~25 non-X4 boards (`v0.17.0`, `-18.80 MB` repo, `~760 KB` flash, provenance logged in `docs/ARCHITECTURE.md` §10). |
| **BL-030** | Missing SIL OFL 1.1 notices (Lexend Deca / Montserrat) & incomplete third-party attribution (`P-01`, `P-02`) | Open-Source Licensing | Critical | Done | `RD-024` | `OKR-04.1` | Added root `THIRD_PARTY_LICENSES.md` (verbatim SIL OFL 1.1 for Lexend Deca, Montserrat, Noto Sans Mono; Bitstream Vera + MIT for Hack; MIT/ISC/Apache-2.0 for all retained libs) and `NOTICE` (linked from `LICENSE` & `README.md`), updated `linux/packaging/deb/copyright` to post-`RD-023` paths, and added XType MIT attribution header to `dual_boot.cpp` (`US-069`, Auditor `APPROVED`). |
| **BL-031** | Private repo/project name leaks, `.gitignore` credential guards, internal studio hooks & public `README.md` (`P-03`, `P-07`, `P-11`, `P-14`, `P-15`) | Public Release Hygiene | High | Done | `RD-024` | `OKR-04.1` | Scrubbed all private repo/project names across 10 tracked docs, comments, and test files; hardened `.gitignore` (`git.cfg`, `wifi.cfg`, `settings.nvs`, `.env`, `.pm-backup/`, `*.dSYM/`, `__pycache__/`, `compile_commands.json`); added `CONTRIBUTING.md` and replaced internal studio boilerplate in `AGENTS.md`, `Documentation/governance.md`, `docs/ARCHITECTURE.md`, and code comments; removed duplicate `scripts/verify-story.{js,cjs}` and `.githooks/commit-msg`; rebranded `web_client` & `linux` packaging metadata and expanded `README.md` (`US-070`, Auditor `APPROVED`). |
| **BL-032** | `web_client` security hardening (`OP_READ` `git.cfg`, `?keylog`, CSP/`innerHTML`, `serve.py`, `http_client_web.c`) (`P-04`, `P-05`, `P-08`, `P-12`) | Web Security | High | Done | `RD-024` | `OKR-04.1` | Blocked `op_read()` on `git.cfg` in `files_web.c` (`allow_git_cfg` flag; `op_write()` still accepts uploads); removed `?keylog` `localStorage` persistence in `client.js`; added strict CSP, moved build/version metadata to `data-*` attrs (no inline `<script>`), and replaced `innerHTML` in `showMessage()` with `textContent` DOM nodes; bound `serve.py` to `127.0.0.1` with `nosniff`/`no-referrer`; enforced `https://` and rejected control/newline/`':'` headers in `http_client_web.c` (`US-071`, Auditor `APPROVED`). |
| **BL-033** | `linux/` & build supply-chain security (`wifi_linux.c`, `http_client_linux.c`, `nvs_linux.cpp`, Makefile pinning) (`P-06`, `P-09`, `P-10`, `P-13`) | Linux & Build Security | High | Done | `RD-024` | `OKR-04.1` | Removed plaintext password from `nmcli` `argv` (always using `0600` `passwd-file` + `zeroize()`) and guarded SSID args in `wifi_linux.c`; rejected CRLF/control chars/`':'` keys & negative `Content-Length` and added `pthread_once` TLS init in `http_client_linux.c`; created `settings.nvs.tmp` with `0600` + `fchmod` in `nvs_linux.cpp`; pinned commit SHAs (`lvgl`, `wayland`, `wayland-protocols`) & SHA-256 digests (`kconfiglib`, `miniz`) with `shasum -a 256` fallback in `web_client/Makefile`, `linux/Makefile`, `linux/wayland.mk`, and `git_sync/test/host/run.sh` (`US-072`, Auditor `APPROVED`). |
| **BL-034** | `git_sync` untrusted input, overflow, HTTPS & edge-case hardening (`F-02`–`F-06`, `F-13`–`F-16`, `F-27` + Med/Low) | Sync Security | High | Done | `RD-025` | `OKR-04.1` | Validated OIDs & symref targets (`F-02`); fixed `git_buf`/`git_odb` overflows & `strtoul("-1")` (`F-03`), `run_sync()`/`git_http_push()` `snprintf` bounds (`F-04`, `F-14`), `GIT_MAX_TREE_DEPTH` recursion caps (`F-05`), `https://` enforcement + userinfo rejection/redaction + `mbedtls_platform_zeroize()` (`F-06`, `F-13`), `pack[320]`/`resp_path[336]` truncation checks (`F-15`), `git_pack.c` v2/`OFS_DELTA`/size/SHA-1/body-bounds hardening (`F-16`), and zero-OID equality + `git_merge.c` NULL guards (`F-27`) (`US-074`, Auditor `APPROVED`). |
| **BL-035** | BLE unauthenticated keystroke injection & pairing PIN log leak (`F-08`, `F-18`) | Hardware / BLE Security | High | Done | `RD-025` | `OKR-04.1` | Restricted auto-reconnect to `is_bonded_addr()`; required explicit Pairing Mode (`s_pairing_mode`, cleared on completion/auth/disable/recovery); kept `ESP_LE_AUTH_REQ_SC_MITM_BOND` with `ESP_BLE_ONLY_ACCEPT_SPECIFIED_AUTH_DISABLE` after X4 v2 hardware testing revealed Bluedroid `smp_act.c:687` rejects `NoInputNoOutput` HID keyboards (`reason: 0x50` loop); wired physical Confirm/Back Numeric Comparison confirmation (`ble_keyboard_nc_pending()`/`ble_keyboard_nc_reply()` in `main.cpp`); disconnected immediately and cleared `s_link_authenticated` on auth failure/close/disable/recovery; gated HID input & `bonded_add()` on `s_link_authenticated`; removed BLE PINs from `ESP_LOGI` (`US-075`, Auditor `APPROVED`). |
| **BL-036** | Plaintext `wifi.cfg`/`git.cfg` surviving forget & Factory Reset, WPA2/PMF, secret zeroization & release log level (`F-09`, `F-12`, `F-13`, `F-18`) | Device Security | High | Done | `RD-025` | `OKR-04.1` | Removed `/sdcard/wifi.cfg` in `wifi_manager_forget()` and `factory_reset_now()` (updated `wifi_manager.h`); skipped `editor_ui_save_all_docs()` & `save_before()` on Factory Reset and updated confirmation prompt to warn that SD drafts & `git.cfg` remain; enforced `WIFI_AUTH_WPA2_PSK` + `pmf_cfg.capable = true` for passworded APs; replaced remaining secret-buffer `memset()` calls with `mbedtls_platform_zeroize()` across `wifi_manager.cpp`, `editor_ui.cpp`, and `git_sync.cpp` (`mbedtls` added to `PRIV_REQUIRES`); set `CONFIG_LOG_DEFAULT_LEVEL_WARN=y` (`~38 KB` flash saved); documented dual-boot Secure Boot/Flash Encryption trade-offs in `docs/ARCHITECTURE.md` §11 (`US-076`, Auditor `APPROVED`). |
| **BL-037** | Path traversal & credential file exposure via `@` pin, modal `last_rel` & `Save As` (`F-10`, `F-11`) | Editor Security | High | Done | `RD-025` | `OKR-04.1` | Added shared header `firmware/components/editor/private_include/ps_path.h` (`ps_is_safe_md_rel_path`, `ps_is_safe_cross_project_md_rel_path`, `ps_join_safe_path`, `ps_join_safe_cross_project_path`) blocking `.`/`..`/leading-dot/`\`/control chars/non-`.md`/`wifi.cfg`/`git.cfg`/`.project.meta` and `Word-Smith/`/root `@` pins; wired into `inspector_ui.cpp` (`inspector_is_safe_rel_path`, `resolve_pin_abs_path`) and `editor_ui.cpp` (`save_prompt_confirm`, `on_proj` `last_rel`); added `phase3_test` regressions (`96/96` passing) (`US-077`, Auditor `APPROVED`). |
| **BL-038** | Shallow `dual_boot.cpp` image verification & unsafe caller teardown (`F-25`) | Hardware / Dual-Boot | High | Done | `RD-025` | `OKR-04.1` | Added `verify_app_partition_full()` calling `esp_image_verify(ESP_IMAGE_VERIFY, ...)` + `meta.image.chip_id == CONFIG_IDF_FIRMWARE_CHIP_ID` before reading/erasing/writing `otadata`; added `esp_ota_get_app_partition_count()` check (`app_count >= 2u`, `dest_slot < app_count`); checked `editor_ui_save_all_docs() != 0` to abort switch cleanly and stopped `usb_msc` + `ble_keyboard_shutdown()` before `sd_card_deinit()` / `esp_restart()` (`US-078`, Auditor `APPROVED`). |
| **BL-039** | Six non-crash-safe `write_file_atomic()` copies, unbounded SD/JSON recursion & duplicated FS/JSON helpers (`F-19`, `F-05`, §5C-4) | Data Integrity | High | Done | `RD-025` | `OKR-04.1` | Added shared `ps_fs.h` (`write_atomic` via `.dtmp` + `fflush`/`fsync` + `sd_card_replace_with()` on ESP32 / `.bak` rollback on host, `read_file` with size cap + `ferror()`/short-read checks, `kMaxTreeDepth = 16`) and `ps_json.h` (`kMaxDepth = 32`, UTF-16 surrogate pair decoding, clamped `parse_uint32`); routed all 6 modules (`ws_structure`, `project_config`, `inspector_ui`, `outliner_ui`, `keymap`, `sleep_stats`) + `binder_ui` `collect_dirs_rec` through them (`~7.5 KB` flash saved, `US-079`, Auditor `APPROVED`). |
| **BL-040** | Editor module correctness & data-integrity bugs (`F-28`–`F-32` + Editor Med/Low) | Pocket Writing UX | High | Done | `RD-025` | `OKR-04.1` | Fixed `pocketscribe_nav` (`confirming_delete_`/`moving_binder_file_` cleared across transitions, `step.ctrl`/`step.alt` cleared in `PageUp`/`PageDown`, `on_card_click` delete guard, `LV_EVENT_DELETE` + `active_scr` NULL check); `inspector_ui` (rebound `NavCycleFlag` `before_write` flush); `keymap` (bare `Space`/`Tab` reserved in Global/Editor, staged + fixed-point swap load in `KeymapTable::load()`); `md_editor` (`md_enter()` prefix copied before mutation + clamped indent, static `md_line_info_t`); and `sleep_stats` (`HISTORY_MARK_END` searched after start marker, `INT64_MIN`-safe `format_signed_words()`, `ps_fs::read_file()`) (`US-080`, Auditor `APPROVED`). |
| **BL-041** | Deep-sleep `esp_timer` stack overflow/re-entrancy, USB MSC FAT32 corruption & unlocked split-lock teardown (`F-20`, `F-21`, `F-22`) | Hardware / Reliability | High | Done | `RD-026` | `OKR-04.1` | Added atomic once-guard (`__atomic_exchange_n`) to `standby_enter_sleep()`; added `standby_set_sleep_request_cb()` and deferred inactivity/no-KB sleep (`editor_ui_request_idle_sleep()`) and `ble_keyboard_forget_all()` (`editor_ui_request_forget_ble()`) onto LVGL task with atomic flags; inhibited idle sleep during USB MSC (guarded `ptimer_stop()`), skipped FatFs writes (`editor_ui_save_all_docs()` & `editor_ui_render_sleep_stats()`) in `pre_sleep_autosave()` if MSC was active, and spinlock-guarded `usb_msc` `s_lock` init with acquire/release atomics; held single continuous recursive LVGL lock through `pre_sleep_xteink_x4_classic_deinit()` (`US-081`, Auditor `APPROVED`). |
| **BL-042** | Cross-task UI & driver concurrency races (`F-23`, `F-24` + Driver/UI Med/Low) | Firmware Concurrency | High | Done | `RD-026` | `OKR-04.1` | Resolved in `US-082`: spinlock-guarded `s_repeat_*` (`F-23`), lock-free spinlock FIFO for `wifi_state_cb()` (`F-24`) & `git_sync_cb()` drained in `key_drain_cb()`, `fmt_task()` `lv_async_call` marshaling, `wifi_manager_disconnect()` mutex, `ble_keyboard` `s_hidh_lock` + full stack bond removal + `REPORT_FMT_BOOT_EXT` offset fix, `display_xteink_epd.cpp` `on_color_trans_done` SPI-DMA semaphore, `battery.cpp` spinlock `s_adc_lock` init, `lvgl_port.cpp` alloc-before-free & NULL mutex guards, and `sd_card.cpp` `snprintf`/`LONG_MAX`/truncation guards. |
| **BL-043** | `editor_ui.cpp` / `main.cpp` modularization, runtime/RAM efficiency & Option B1 git history scrub (§5C-2/3, §5D, `P-03` Option B1) | Architecture & Efficiency | Medium | Done | `RD-026` | `OKR-04.1` | Resolved in `US-083`: extracted `power_sleep.{h,cpp}` (`307a6f8`), `text_counts.{h,cpp}`, and `editor_ui_fmt.{h,cpp}` (`98544bc`); added `git_pack.c` binary-search `off_map_get()`, `git_odb.c` FNV-1a open-addressing `git_oidset_has()` (with OOM linear-scan fallback), `git_merge.c` PSRAM `heap_caps_calloc`, `display_xteink_epd.cpp` controller-specific PSRAM buffers (~120 KB SSD1677 / ~48 KB UC8179/UC8279 saved), and allocation-free `QuickPinPickerModel::fuzzy_score()`; executed Option B1 (`git-filter-repo`) history scrub removing historical internal governance/hook files and replacing private repo/project names across all `102` commits (`v0.20.2`, `0` remaining hits, identical `HEAD^{tree}`). |
| **BL-044** | *(Opt-In / Deferred)* `editor.cpp` non-keystroke save/frontmatter/reload hygiene (`F-33` + low `editor.cpp` edge cases) | Core Editor (Opt-In) | Medium | Open | `Deferred` | `OKR-01.1` | Strictly opt-in to preserve `0` diff in `editor.cpp` unless explicitly approved: zero-copy 3-part `editor_save_file()`, `editor_set_frontmatter()` OOM safety, trailing `invalidate_caches()` cleanup, `meta_path_for(NULL)` guard, `size_t` capacity subtraction, `undo_growth` peak check, and `save_file_as()` rollback (all off the keystroke path). |
| **BL-045** | Bullet `Tab` / `Shift+Tab` indentation | Pocket Writing UX | Medium | Open | `RD-029` | `OKR-01.2` | `md_editor.cpp` auto-continues bullets on `Enter` (`BL-012`), but writers cannot press `Tab`/`Shift+Tab` to indent/outdent nested Markdown list items. |
| **BL-046** | Editor Scroll-mode jumps a whole page at the bottom fold | E-Ink Performance | High | Open | `RD-028` | `OKR-01.1` | Moving past the bottom visible line in default Scroll mode jumps an entire screen page instead of scrolling smoothly by line/small margin; full-page flips belong in `RD-022` Pagination mode. |
| **BL-047** | `Ctrl+H` Focus Mode hides file titles in 2-pane split view | Pocket Writing UX | Medium | Open | `RD-028` | `OKR-01.2` | Toggling `Ctrl+H` Focus Mode calls `bars_set_hidden(true)`, hiding filenames in both panes so writers cannot tell which document is open in each pane. |
| **BL-048** | Move "Switch to CrossPoint" to top-level `F1` (`Ctrl+M`) menu | Dual-Boot UX | Medium | Open | `RD-028` | `OKR-03.1` | `MENU_ITEM_DUAL_BOOT_SWITCH` is currently nested inside a submenu instead of the top-level `F1` (`Ctrl+M`) menu. |
| **BL-049** | Booting from deep sleep opens Homescreen instead of last viewed document | Pocket Writing UX | High | Open | `RD-028` | `OKR-01.2` | Waking from deep sleep drops the writer on Homescreen/file lists instead of reopening the last viewed/edited document. |
| **BL-050** | Pane viewer / split-view shortcuts appear broken | Pocket Writing UX | High | Open | `RD-028` | `OKR-01.2` | Split-pane and reference-pane keyboard shortcuts (`Ctrl+1..4`, `Ctrl+Tab`, `Alt+P`, `Ctrl+K`) in `editor_ui.cpp` / `keymap.cpp` / `inspector_ui.cpp` need audit and repair. |
| **BL-051** | Physical Xteink X4 hardware buttons do not respond reliably | Hardware / Input | Critical | Open | `RD-028` | `OKR-03.1` | `main.cpp:59-64` requires `5 × 30 ms = 150 ms` debounce per click and `RD-019` enabled tickless idle/light sleep, causing normal button taps on physical X4 v2 hardware to appear unresponsive. |
| **BL-052** | Creating a new note returns to file list instead of opening it directly | Pocket Writing UX | Medium | Open | `RD-028` | `OKR-01.2` | After creating a new `.md` file, UI returns to the Binder/Outliner file list instead of opening the new note directly in the editor. |
| **BL-053** | Add Markdown to-do checklists (`- [ ]` / `- [x]`) with toggle shortcut | Pocket Writing UX | Medium | Open | `RD-029` | `OKR-01.2` | Support `- [ ] ` task-list continuation on `Enter` in `md_editor.cpp` and a keyboard shortcut to toggle `[ ]` ↔ `[x]`. |
| **BL-054** | Default file sorting should place most recently modified notes at the top | Pocket Writing UX | Medium | Open | `RD-028` | `OKR-01.2` | Binder/file lists should sort by last-modified descending by default so active drafts appear at the top. |
| **BL-055** | Move a note across folders and projects (changing its Git repository) | Obsidian Sync & UX | Medium | Open | `RD-030` | `OKR-02.1` | Allow moving a note from one folder/project (and its Git repo) to another on-device with atomic `ws-structure.md` and `.pocketscribe/index.json` updates. |
