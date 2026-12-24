# 🚀 PocketScribe — Release Ledger

> Immutable chronological ledger of shipped SemVer builds (`vMAJOR.MINOR.PATCH`). Pre-commercial builds remain on `v0.x.x`.

## Release Tagging & Automated Publishing
- Tag release commits with `vMAJOR.MINOR.PATCH` (e.g., `git tag v0.22.1 && git push origin v0.22.1`).
- Pushing a `v*` tag triggers [`.github/workflows/release.yml`](../.github/workflows/release.yml), which builds `xteink_x4_classic` on ESP-IDF v6.1, enforces the `0x640000` (`6.25 MB`) `ota_0`/`ota_1` budget, merges the full-flash image (`0x0` bootloader, `0x8000` partition table, `0xE000` otadata, `0x10000` app), generates `SHA256SUMS.txt`, publishes a GitHub Release using only the built-in `GITHUB_TOKEN`, and deploys the **ESP Web Tools** browser flasher (`web_flasher/`) to GitHub Pages with same-origin `./firmware/*.bin` assets.
- **Choosing a binary:** Use `pocketscribe-<tag>-xteink_x4_classic-app.bin` (`0x10000`) to update an existing **CrossPoint / CrossInk dual-boot** device without touching NVS or the other OTA slot; use `pocketscribe-<tag>-xteink_x4_classic-full.bin` (`0x0`) for a fresh 16 MB flash install.
- **Checksum verification:** Run `shasum -a 256 -c SHA256SUMS.txt` (macOS) or `sha256sum -c SHA256SUMS.txt` (Linux) after downloading.
- **One-time repo setting:** In GitHub *Settings → Pages*, set **Source** to **GitHub Actions** so `deploy-pages` publishes automatically on tagged releases.

---

## `v0.22.0` — Zero-Friction GitHub QR Sign-In (`RD-018`)
- **Date:** 2026-12-22
- **Commit:** `1d8147d` *(RD-018 commits: `5fb4afc`, `c62ca1a`, `e85b1ea`, `1d8147d`)*
- **Initiative:** `RD-018` (`OKR-04.3`, `OKR-02.1`) — **graduated to `DONE`** (`Score: 1.00`)
- **Stories:** `US-087` (`Done`), `US-088` (`Done`), `US-089` (`Done`)
- **Highlights:**
  - **Native RFC 8628 GitHub OAuth Device Flow (`US-087`, `5fb4afc`, `1d8147d`):** Added `github_oauth.{h,cpp}` and `CONFIG_POCKETSCRIBE_GITHUB_OAUTH_CLIENT_ID="Ov23liveSPUcmKB6mRk3"` (zero `client_secret`, zero relay server), bounded JSON parsing, `slow_down`/`authorization_pending`/`expired_token`/`access_denied` handling, `mbedtls_platform_zeroize()` secret cleanup, and atomic `git.cfg` persistence preserving manual PAT compatibility.
  - **LVGL QR Code Sign-In Modal (`US-088`, `c62ca1a`):** Enabled `CONFIG_LV_USE_QRCODE=y` (`CONFIG_LV_USE_CANVAS=y`) across ESP-IDF and Linux/WASM, and added `Menu -> Sync... -> GitHub Sign-In (QR)...` with Wi-Fi auto-connect/settle, high-contrast E-Ink `lv_qrcode` + `user_code` + countdown modal, `lv_async_call()` marshaling, and `Esc` cancel.
  - **On-Device Repo, Project & `Word-Smith/` Picker (`US-089`, `e85b1ea`):** Added `GET /user/repos` (`github_oauth_list_repos_async()`), wrap-around keyboard picker for repository -> local project / `+ New project` / `Word-Smith` companion vault -> optional subfolder `path=`, and immediate initial `git_sync_start()`.
  - **Verification:** `0` changes to `editor.cpp`; 9/9 host ASan/UBSan suites, `web_client` WASM, `linux/tools/gen_sdkconfig.py`, ESP-IDF `xteink_x4_classic` build (`52%` free), and live end-to-end Xteink X4 v2 hardware sign-in + sync pass; every story independently audited `APPROVED`.

## `v0.21.1` — Move BLE TX Power Setting Under `Bluetooth...` Submenu (`RD-019` / `US-085`)
- **Date:** 2026-12-22
- **Commit:** `09324e7` *(v0.21.0 base; UI move in `editor_ui.cpp` + `PROJECT_VER` `0.21.1`)*
- **Initiative:** `RD-019` (`OKR-04.2`)
- **Stories:** `US-085` (`Done`)
- **Highlights:**
  - Moved `MENU_ITEM_BLE_TX_PWR` (`BLE TX power: Desk (-9 dBm) / Medium (-3 dBm) / Max (+3 dBm)`) from `MENU_LVL_CONN` into `MENU_LVL_BLE` (`Menu -> Device... -> Connectivity -> Bluetooth...`).
  - Bumped `PROJECT_VER` to `0.21.1` (`firmware/CMakeLists.txt`).

## `v0.21.0` — Extended Active Battery Life & Instant BLE Keyboard Wake (`RD-019`)
- **Date:** 2026-12-22
- **Commit:** `f93df4d` *(RD-019 commits: `4f42288`, `4359e41`, `f93df4d`)*
- **Initiative:** `RD-019` (`OKR-04.2`) — **graduated to `DONE`** (`Score: 1.00`)
- **Stories:** `US-084` (`Done`), `US-085` (`Done`), `US-086` (`Done`) | **Backlog:** `BL-024` (`Done`), `BL-028` (`Done`)
- **Highlights:**
  - **Active Power Management & USB MSC Guard (`US-084`, `BL-028`, `4f42288`):** Enabled `CONFIG_PM_ENABLE=y`, `CONFIG_FREERTOS_USE_TICKLESS_IDLE=y`, and `CONFIG_BT_CTRL_MODEM_SLEEP=y` (`MAIN_XTAL` LP clock + `BT_CTRL_MAIN_XTAL_PU_DURING_LIGHT_SLEEP=y`) in `sdkconfig.defaults.xteink_x4_classic`, enabled `light_sleep_enable=true` in `esp_pm_configure()` (`80`–`160 MHz` DFS), and added an `ESP_PM_NO_LIGHT_SLEEP` PM lock in `usb_msc.cpp`.
  - **Configurable Desk-Range BLE TX Power (`US-085`, `BL-028`, `4359e41`):** Set `CONFIG_BT_CTRL_DFT_TX_POWER_LEVEL_N9=y`, added `ble_tx_power_t` (`Desk -9 dBm` default / `Medium -3 dBm` / `Max +3 dBm`) with NVS persistence in `ble_kb` and `esp_ble_tx_power_set()`, and added a live selector in `Device... -> Connectivity`.
  - **Instant Cached-GATT Wake-to-Type (`US-086`, `BL-024`, `f93df4d`):** Enabled `CONFIG_BT_GATTC_CACHE_NVS_FLASH=y` and added `esp_ble_gattc_cache_clean()` invalidation on `ble_keyboard_forget_all()` (immediate + deferred) and failed `esp_hidh_dev_open()` after `s_link_up`.
  - **Verification:** `0` changes to `editor.cpp`; 9/9 host ASan/UBSan suites, `web_client` WASM, `linux/tools/gen_sdkconfig.py`, and ESP-IDF `xteink_x4_classic` (`0x2fdb20` bytes, `52%` free) pass cleanly; every story independently audited `APPROVED`.

## `v0.20.2` — Option B1 (`git-filter-repo`) History Scrub & Graduate `RD-026`
- **Date:** 2026-12-21
- **Commit:** `2c752cf` *(rewritten base HEAD prior to `v0.20.2` SSOT/version stamp; `RD-026` commits: `9ab2a5c`..`2c752cf`)*
- **Initiative:** `RD-026` (`OKR-04.1`) — **graduated to `DONE`** (`15 of 15` `OKR-04.1` items resolved)
- **Stories:** `US-083` (`Done`), `BL-043` (`Done`)
- **Highlights:**
  - Created full local mirror backup before rewriting history (`PocketScribe-backup-20261221.git`).
  - Executed Option B1 (`git-filter-repo` 2.47.0) across all `102` commits:
    - Removed historical internal governance and hook files from git history (`--invert-paths`), preserving local gitignored copies on disk.
    - Replaced all historical private repo/project names with sanitized placeholders (`owner/sample-novel`, `SampleNovelFolder`, `Sample Novel`, `SAMPLE_NOVEL`, `sample_novel`).
  - **Verification:** Scanned all `1,032` unique paths, `1,533` unique text blobs, and all commit messages — `0` remaining private-name, internal-path, local-user-path, or token hits; `HEAD^{tree}` matches the pre-scrub backup byte-for-byte (`cd459be2bd5be481f746a38c68ca5f8f1d63c452`); `.git` reduced `17M` → `14M`; `0` changes to `editor.cpp`.
  - Bumped `PROJECT_VER` to `0.20.2` (`firmware/CMakeLists.txt`). Local only — held for user inspection prior to force-pushing `origin/main`.

## `v0.20.1` — Extract `text_counts` & `editor_ui_fmt` Modules from `editor_ui.cpp` (`RD-026` / `US-083`)
- **Date:** 2026-12-21
- **Commit:** `98544bc` *(US-083 modularization slice: extract `text_counts.{h,cpp}` and `editor_ui_fmt.{h,cpp}`, bump `PROJECT_VER` to `0.20.1`)*
- **Initiative:** `RD-026` (`OKR-04.1`) — *remains **NOW** for the Option B1 (`git-filter-repo`) history scrub patch.*
- **Stories:** `US-083` (`In Progress` — Option B1 history scrub remaining)
- **Highlights:**
  - Extracted `firmware/components/editor/text_counts.cpp` + `private_include/text_counts.h` (streaming `text_counts_t` word/paragraph/line/character counter shared by `Alt+I` File Info and `Ctrl+T` Word Goal).
  - Extracted `firmware/components/editor/editor_ui_fmt.cpp` + `private_include/editor_ui_fmt.h` (`ps_format_size`, `ps_format_mem`, `ps_format_mac`, `ps_help_heading`, `ps_help_row`, keeping the `mac_key_names` wrapper for `CONFIG_DRAFTLING_WEB_PAGE`).
  - Registered both new `.cpp` files in `firmware/components/editor/CMakeLists.txt` (auto-picked up by `web_client` WASM and `linux/`).
  - **Measured Impact:** `0` changes to `editor.cpp`; 9/9 host ASan/UBSan suites, `web_client` WASM, and ESP-IDF `xteink_x4_classic` (`0x2f90c0` bytes, `52%` free) pass cleanly; independent read-only auditor verdict: **`APPROVED`**.

## `v0.20.0` — Sleep/Driver Concurrency Fixes, PSRAM/Search Efficiency Wins & `power_sleep` Split (`RD-026`)
- **Date:** 2026-12-21
- **Commit:** `307a6f8` *(US-081 `9ab2a5c`, US-082 `b1051ff`, US-083 efficiency/`power_sleep` batch `307a6f8`)*
- **Initiative:** `RD-026` (`OKR-04.1`) — *remains **NOW** for follow-up patch releases covering `editor_ui.cpp` modularization and Option B1 (`git-filter-repo`) history scrub.*
- **Stories:** `US-081` (`Done`), `US-082` (`Done`), `US-083` (`In Progress` — efficiency wins & `power_sleep` split shipped; `editor_ui.cpp` split and Option B1 scrub queued as patches)
- **Highlights:**
  - **Sleep, `esp_timer` Offload & USB MSC Guard (`US-081`, `BL-041`, `9ab2a5c`):** Atomic once-guard in `standby_enter_sleep()`, deferred sleep & `ble_keyboard_forget_all()` out of `esp_timer` onto LVGL task, USB MSC idle-inhibit + FatFs write skip + spinlock-protected `s_lock` init, and single continuous LVGL lock through deep-sleep teardown (`F-20`–`F-22`).
  - **Cross-Task UI & Driver Concurrency Fixes (`US-082`, `BL-042`, `b1051ff`):** Spinlock-guarded `s_repeat_*` (`F-23`), lock-free spinlock FIFO for `wifi_state_cb()` (`F-24`) & `git_sync_cb()` drained in `key_drain_cb()`, `fmt_task()` `lv_async_call` marshaling, `wifi_manager_disconnect()` mutex, `ble_keyboard` `s_hidh_lock` + full stack bond removal + `REPORT_FMT_BOOT_EXT` offset fix, `display_xteink_epd.cpp` `on_color_trans_done` SPI-DMA semaphore, `battery.cpp` spinlock `s_adc_lock` init, `lvgl_port.cpp` alloc-before-free & NULL mutex guards, and `sd_card.cpp` `snprintf`/`LONG_MAX`/truncation guards.
  - **Efficiency Wins & `power_sleep` Extraction (`US-083` batch 1, `307a6f8`):** Extracted `firmware/main/power_sleep.{h,cpp}` from `main.cpp`; added binary-search `off_map_get()` (`git_pack.c`), FNV-1a open-addressing `git_oidset_has()` with OOM linear-scan fallback (`git_core.h`, `git_odb.c`), PSRAM `heap_caps_calloc` in `git_merge.c`, controller-specific EPD scratch buffer allocation (~120 KB saved on SSD1677, ~48 KB on UC8179/UC8279 in `display_xteink_epd.cpp`), and allocation-free `QuickPinPickerModel::fuzzy_score()` (`inspector_ui.cpp`).
  - **Measured Impact:** `0` changes to `editor.cpp`; 9/9 host ASan/UBSan suites, `web_client` WASM, and ESP-IDF `xteink_x4_classic` pass cleanly; `pocketscribe.bin` `52%` free in `6.25 MB` `ota_0`.

## `v0.19.2` — Normalize `releases[].commitSha` Schema
- **Date:** 2026-12-21
- **Commit:** `f9def82` *(normalize legacy `releases[].commit` keys to canonical `commitSha` in `Documentation/pm-data.json`)*
- **Highlights:**
  - Migrated all `41` legacy `releases[]` entries in `Documentation/pm-data.json` from `commit` → `commitSha`.
  - Removed `3` redundant `commit` keys (`v0.19.1`, `v0.19.0`, `v0.18.0`) where `commitSha` already matched identically (`0` mismatches).
  - Kept all other fields, stories, backlog items, and firmware sources untouched.

## `v0.19.1` — PM Dashboard Canonical Schema Migration
- **Date:** 2026-12-21
- **Commit:** `aec14b9` *(PM Dashboard canonical schema cleanup in `Documentation/pm-data.json`)*
- **Highlights:**
  - Migrated all `26` `roadmap[]` entries in `Documentation/pm-data.json` to carry only `"horizon": "now" | "next" | "later" | "done"` (removing `26` redundant `column` keys and `17` redundant `status` keys).
  - Kept top-level `version` omitted (derived from the newest SemVer entry in `releases`).
  - Preserved all `stories[]`, `backlog[]`, and `releases[]` fields verbatim.
  - **`US-081` (`BL-041` / `9ab2a5c`)** remains unshipped in **`RD-026`** (**🔥 NOW**) and will be included in the next minor release (`v0.20.0`).

## `v0.19.0` — Firmware Security, Crash-Safe Storage & Editor Data-Integrity Hardening (`RD-025`)
- **Date:** 2026-12-21
- **Commit:** `c6fe7a9` *(RD-025 firmware security, crash-safe ps_fs/ps_json, dual-boot verification & editor module correctness fixes + X4 v2 BLE compatibility fix)*
- **Initiative:** `RD-025` (`OKR-04.1`)
- **Stories:** `US-074`–`US-080`
- **Highlights:**
  - **`git_sync` Hardening (`US-074`, `BL-034`):** OID/symref validation, `SIZE_MAX` buffer/object guards, `strtoul` hardening, `run_sync()`/`git_http_push()` bounds, `GIT_MAX_TREE_DEPTH = 16`, `https://` + redacted URLs + `mbedtls_platform_zeroize()`, `pack[320]`/`resp_path[336]` truncation checks, pack v2/`OFS_DELTA`/SHA-1/body-bounds checks, zero-OID equality & `git_merge.c` NULL guards.
  - **BLE Pairing & Reconnect (`US-075`, `BL-035`, `c6fe7a9`):** Bond-only auto-reconnect, explicit Pairing Mode (`s_pairing_mode`), physical Confirm/Back Numeric Comparison confirmation, immediate disconnect & `s_link_authenticated` gating, PINs removed from `ESP_LOGI`, and `ESP_BLE_ONLY_ACCEPT_SPECIFIED_AUTH_DISABLE` after X4 v2 hardware testing verified compatibility with `NoInputNoOutput` HID keyboards.
  - **Wi-Fi / Reset / Logs (`US-076`, `BL-036`):** Wiped `/sdcard/wifi.cfg` on forget & Factory Reset, skipped `editor_ui_save_all_docs()`/`save_before()` on reset with explicit SD/`git.cfg` warning, enforced `WIFI_AUTH_WPA2_PSK` + PMF, zeroized remaining secret RAM buffers via `mbedtls_platform_zeroize()`, switched release default log level to `WARN` (~38 KB flash saved), and documented dual-boot Secure Boot/Flash Encryption trade-offs in `docs/ARCHITECTURE.md` §11.
  - **Path Containment & Dual-Boot Verification (`US-077`–`US-078`, `BL-037`–`BL-038`):** Added shared `ps_path.h` `.md`-only containment on `@` pins, `last_rel`, and `Save As`; added full `esp_image_verify(ESP_IMAGE_VERIFY, ...)` + `chip_id`, `esp_ota_get_app_partition_count()`, save-error abort, and `usb_msc`/`ble_keyboard_shutdown()` teardown to dual-boot switching.
  - **Crash-Safe Storage & Editor Bug Fixes (`US-079`–`US-080`, `BL-039`–`BL-040`):** Consolidated 6 atomic writers, file readers, and JSON parsers into `ps_fs.h`/`ps_json.h` (`.dtmp`/`fsync`/`sd_card_replace_with()`/`.bak` rollback, `kMaxTreeDepth = 16`, `kMaxDepth = 32`, UTF-16 surrogate pairs, clamped `parse_uint32()`); fixed `F-28`–`F-32` across `pocketscribe_nav`, `inspector_ui`, `keymap` (staged + fixed-point swap load & bare `Space`/`Tab`), `md_editor` (`md_enter()` UAI + static `md_line_info_t`), and `sleep_stats` (`HISTORY_MARK_END`, `INT64_MIN` UB).
  - **Measured Impact:** `pocketscribe.bin` shrank `0x3012d0` → `0x2f85e0` (`0x347a20` / **`52%` free** in `6.25 MB` `ota_0`, ~36 KB saved); `editor.cpp` has `0` changes; all 6 host ASan/UBSan suites, `web_client` WASM, `linux` Kconfig, and ESP-IDF `xteink_x4_classic` pass; verified on physical Xteink X4 v2.

## `v0.18.0` — Public Open-Source Release Gate (`RD-024`)
- **Date:** 2026-12-20
- **Commit:** `5c9971b` *(RD-024 public-release gate: licensing, privacy scrub, web_client & linux/ hardening, and pinned downloads)*
- **Initiative:** `RD-024` (`OKR-04.1`)
- **Stories:** `US-069`–`US-073`
- **Highlights:**
  - **Licensing & Attribution (`US-069`, `BL-030`):** Added root `THIRD_PARTY_LICENSES.md` (verbatim SIL OFL 1.1 for Lexend Deca, Montserrat, Noto Sans Mono; Bitstream Vera + MIT for Hack; MIT/ISC/Apache-2.0 for all retained libs) and `NOTICE` (linked from `LICENSE` & `README.md`), updated `linux/packaging/deb/copyright` to post-`RD-023` paths, and added XType MIT attribution header to `dual_boot.cpp`.
  - **Privacy & Repo Hygiene (`US-070`, `BL-031`):** Scrubbed private repo/project names across 10 tracked docs, comments, and test files; hardened `.gitignore` (`git.cfg`, `wifi.cfg`, `settings.nvs`, `.env`, `.pm-backup/`, `*.dSYM/`, `__pycache__/`, `compile_commands.json`, `AGENTS.md`, `Documentation/governance.md`); added `CONTRIBUTING.md`; removed duplicate `scripts/verify-story.{js,cjs}` and `.githooks/commit-msg`; expanded `README.md` with build/flash/test instructions and MicroSlate inspiration credit.
  - **`web_client` Hardening (`US-071`, `BL-032`):** Blocked `op_read()` on `git.cfg` (`op_write()` retained), removed `?keylog` `localStorage` persistence, added strict CSP with `data-*` metadata (no inline `<script>`), replaced `innerHTML` in `showMessage()`, bound `serve.py` to `127.0.0.1` (`nosniff`/`no-referrer`), and enforced `https://` + CRLF/control header guards in `http_client_web.c`.
  - **`linux/` & Build Supply Chain (`US-072`, `BL-033`):** Eliminated plaintext passwords from `nmcli` `argv` (always using `0600` `passwd-file` + `zeroize()`) and guarded SSID args in `wifi_linux.c`; rejected CRLF/control chars/`':'` keys & negative `Content-Length` with `pthread_once` TLS init in `http_client_linux.c`; locked `settings.nvs.tmp` to `0600` + `fchmod` in `nvs_linux.cpp`; pinned commit SHAs (`lvgl`, `wayland`, `wayland-protocols`) and SHA-256 digests (`kconfiglib`, `miniz`) with `shasum -a 256` fallback across Makefiles and `git_sync/test/host/run.sh`.
  - **Measured Impact (`US-073`):** `0` lines diff on `editor.cpp`; 7/7 host ASan/UBSan suites, `linux/tools/gen_sdkconfig.py`, `web_client` WASM, and ESP-IDF `xteink_x4_classic` (`0x3012d0`, `52%` free) pass cleanly.

## `v0.17.0` — Lean X4 Codebase Pruning & Upstream Provenance Ledger (`RD-023`)
- **Date:** 2026-12-20
- **Commit:** `79d97e3` *(RD-023: prune unused upstream Draftling components, multi-script fonts/HarfBuzz/IME, ~25 non-X4 boards/drivers, unused LVGL widgets, and dead editor_ui features; document provenance in SSOT)*
- **Initiative:** `RD-023` (`OKR-03.1`, `OKR-01.2`)
- **Stories:** `US-064`, `US-065`, `US-066`, `US-067`, `US-068`
- **Highlights:**
  - Removed unreachable/dormant upstream components (`fw_update`, `wifi_file_server`, `kermit`, `draftbox`, `draftling_logo`, `CONFIG_TINYUSB_CDC_ENABLED`, `CONFIG_LV_USE_QRCODE`, `CONFIG_LV_USE_LODEPNG`) and ~3,230 LOC of dead UI in `editor_ui.cpp` (EPUB reader, Draftbox, Kermit, Wi-Fi File Server, FW Update, Fountain autocomplete, and OOB 1-option `newfmt` picker — closing `F-01`, `F-07`, `F-17`, `F-26`) (`US-064`).
  - Pruned multi-script fonts (`beng`, `cjk`, `deva`, `tamil`, `telu`), `harfbuzz/`, `ime/`, `lowres*`, unused Hack sizes (`9/22/26/30/34/38`), unused Montserrat sizes (`16/36`), and 27 unused LVGL widgets + examples/demos, switching `web_client` and `linux` to the Latin-only `default` pack (`US-065`).
  - Pruned non-X4 hardware components (`fastepd`, `io_expander`, `power`, `touchscreen`, `usb_kbd`, `tab5_kbd`, `matrix_kbd`), managed deps (`vroland/epdiy`, `espressif/m5stack_tab5`, `espressif/mdns`), 15 non-X4 display drivers, ~25 non-X4 board configs/presets/partitions, and ~4,125 LOC of non-X4 bring-up in `main.cpp` (`4,492` → `367` lines) (`US-066`).
  - Recorded complete pruned upstream `clackups/draftling` provenance in `docs/ARCHITECTURE.md` (§10) and `Documentation/` SSOT (`US-067`).
  - **Measured Impact (`US-068`):** Tracked repo dropped `24.02 MB → 5.22 MB` (`-78.3%`, 691 files / -296,537 net LOC); `pocketscribe.bin` shrank `0x3bf200` (`40%` free) → `0x3012d0` (`52%` free, `~760 KB` / `-19.8%` saved); `editor.cpp` has `0` changes; all host ASan/UBSan suites, `web_client` WASM, `linux` Kconfig, and ESP-IDF `xteink_x4_classic` build pass cleanly.

## `v0.16.1` — Move `Shortcuts...` Under `Device...` & Consolidate `Cycle Flag` (`RD-006`)
- **Date:** 2026-12-18
- **Commit:** `4a7fa3c` *(Hotfix patch on v0.16.0: move Shortcuts... under Settings -> Device..., consolidate duplicate Cycle Flag [S] binding, and graduate RD-006 to DONE)*
- **Initiative:** `RD-006` (`OKR-01.2`)
- **Highlights:**
  - Moved `Shortcuts...` from `Settings` (`MENU_LVL_DEVICE`) into `Settings -> Device...` (`SET_ITEM_SHORTCUTS` -> `MENU_LVL_SHORTCUTS`) with `Back (Esc)` returning directly to `Device...` (`editor_ui.cpp`).
  - Consolidated `InspectorCycleFlag` into `NavCycleFlag` (`Cycle Flag: [S]`) across `keymap.h`, `keymap.cpp`, and `inspector_ui.cpp` so only one `Cycle Flag` entry appears in `Shortcuts...`.
  - Bumped `PROJECT_VER` to `0.16.1` (`firmware/CMakeLists.txt`), graduated `RD-006` to `DONE`, and flashed `v0.16.1` to physical X4 v2.

## `v0.16.0` — User-Customizable Keyboard Shortcuts (`RD-006`)
- **Date:** 2026-12-18
- **Commit:** `ac4f143` *(RD-006: action-dispatch keymap table, .pocketscribe/keymap.json persistence, dynamic footers/menus/Help, and Settings -> Shortcuts rebind flow)*
- **Initiative:** `RD-006` (`OKR-01.2`)
- **Stories:** `US-060`, `US-061`, `US-062`, `US-063`
- **Highlights:**
  - Added `keymap.h` / `keymap.cpp` (`KeyCombo`, `KeyContext`, 38 `KeyAction` entries, `KeymapTable`) with atomic `<sd_root>/.pocketscribe/keymap.json` persistence, reserved-key guards, conflict detection, and safe default fallbacks (`US-060`).
  - Routed `Global`, `Editor`, `Nav`, and `Inspector` shortcuts across `editor_ui.cpp`, `pocketscribe_nav.cpp`, and `inspector_ui.cpp` through `keymap_global()`, preserving `F1`/`F10` fallbacks and `0` changes to `editor.cpp` (`US-061`).
  - Updated Homescreen, Binder, Outliner, Inspector, and Editor footer/status bars, `Ctrl+M` Menu labels, and `Help` text to render active bindings dynamically, and added `Menu -> Settings -> Shortcuts...` (`MENU_LVL_SHORTCUTS`) for live rebind, conflict confirmation, and reset (`US-062`).
  - Verified zero `editor.cpp` changes, all host ASan/UBSan suites (`frontmatter`, `ws_structure`, `phase2`, `phase3_test` 81, `phase4_test` 194, `phase5_test` 225), LVGL 9.6 WASM, and ESP-IDF `xteink_x4_classic` build (`US-063`).

## `v0.15.2` — Persistent Git Sync Status Bar & `Ctrl+P` Modal Sleep Hotfix
- **Date:** 2026-12-17
- **Commit:** `44fb7a6` *(Hotfix patch on v0.15.1: keep Git sync status messages in the bottom bar without reverting to helper actions mid-sync, plus Ctrl+P sleep from Homescreen/Binder/Outliner and Menu)*
- **Initiative:** `RD-016` (`OKR-01.2`)
- **Highlights:**
  - Fixed `set_status_with_timeout()` (`editor_ui.cpp`) to update `pocketscribe_modal_set_status(msg)` even when `timeout_ms == 0`, switched all in-progress Wi-Fi connecting and Git sync queue status messages (`sync_queue_next_async()`, `sync_project()`, `start_project_sync()`) to persistent `timeout_ms == 0`, and guarded `restore_default_status()` while a sync is running so helper actions never flash back between sync states.
  - Wired `Ctrl+P` sleep (`editor_ui_request_sleep()`) inside `pocketscribe_modal_is_open()` and `handle_menu_key()` (`7738543`, `editor_ui.cpp`).
  - Bumped `PROJECT_VER` to `0.15.2` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, host ASan/UBSan suites (`phase5_test` 142, `phase4_test` 194, `phase3_test` 81, `phase2`), LVGL 9.6 WASM, and ESP-IDF `xteink_x4_classic` build & flash to physical X4 v2.

## `v0.15.1` — `Ctrl+M` Menu Shortcut, `Action: [Key]` Help Bars & `Ctrl+M -> Sync` Sublevel
- **Date:** 2026-12-17
- **Commit:** `6e8164d` *(Hotfix patch on v0.15.0: all-project Git sync, per-project Sync sublevel with toggle + latest commit, Ctrl+M menu shortcut, Action: [Key] bottom help bars, and Homescreen Sync footer cleanup)*
- **Initiative:** `RD-016` (`OKR-01.2`)
- **Highlights:**
  - Updated `Ctrl+G` and `Sync -> Synchronize all` to sync all enabled projects with `git.cfg` (`22ddbfc`).
  - Moved per-project `Sync: ON/OFF` toggle and latest commit SHA + date into `Menu -> Sync -> <Project>` (`MENU_LVL_SYNC_PROJ`) and removed the Homescreen sync toggle & `Sync: [Space/S]` footer/help row (`8d7a083`, `ead6a49`, `project_config.cpp`, `editor_ui.cpp`).
  - Assigned `Ctrl+M` as the Menu shortcut across all screens (`handle_menu_key`, `handle_inpane_browser_key`, and status/guidance strings in `editor_ui.cpp`) and reversed all bottom help/status bars to `Action: [Key]` across `project_config.cpp`, `binder_ui.cpp`, `outliner_ui.cpp`, `pocketscribe_nav.cpp`, `inspector_ui.cpp`, and `editor_ui.cpp`.
  - Bumped `PROJECT_VER` to `0.15.1` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, host ASan/UBSan suites (`phase5_test` 142, `phase4_test` 194, `phase3_test` 81, `phase2`), LVGL 9.6 WASM, and ESP-IDF `xteink_x4_classic` build & flash to physical X4 v2.

## `v0.15.0` — Wrap-Around Navigation, UI Visual Scale-Up & 6-Step Lexend Deca Editor Sizes (`RD-016`)
- **Date:** 2026-12-17
- **Commit:** `7619f0a` *(RD-016: wrap-around Up/Down navigation across all menus/lists, PocketScribe header cleanup, scaled-up Homescreen/Binder/Outliner/Menu/Settings visuals, and 6 distinct Lexend Deca editor font sizes)*
- **Initiative:** `RD-016` (`OKR-01.2`)
- **Stories:** `US-057`, `US-058`, `US-059`
- **Highlights:**
  - Implemented wrap-around `Up`/`Down` cursor navigation across `HomeScreenModel` (`+ New project`), `BinderModel`, `OutlinerModel` (`+ New beat`), `FrontmatterInspectorModel`, `QuickPinPickerModel`, Move Picker, and all `F1` Menu, Settings, and Picker lists in `editor_ui.cpp` (`US-057`, `US-058`, `BL-022`), while preserving `PageUp`/`PageDown` clamping.
  - Cleaned up top header bars (`PocketScribe > ...` without all-caps, removed version number from Menu header, removed project count from `PocketScribe > Projects`) and scaled up Homescreen (`24/18 pt`, `80 px` cards), Binder (`24/18 pt`, `47 px` rows), Outliner (`24/18 pt`, `78 px` cards), and `F1` Menu/Settings (`28/20 pt`, `64 px` rows).
  - Generated `ps_font_lexend_14.c`, `ps_font_lexend_26.c`, and `ps_font_lexend_30.c` and wired all 6 Settings font sizes (`9 / 11 / 14 / 16 / 20 / 26 px` → Lexend Deca `14 / 16 / 20 / 22 / 26 / 30 px`) in `body_font()` (`editor_ui.cpp`).
  - Bumped `PROJECT_VER` to `0.15.0` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, host ASan/UBSan suites (`phase5_test` 142, `phase4_test` 194, `phase3_test` 81, `phase2`), LVGL 9.6 WASM, and ESP-IDF `xteink_x4_classic` build & flash (`US-059`).

## `v0.14.0` — Extended Sleep Stats & `Word-Smith/ws-history.md` Session Telemetry (`RD-014`)
- **Date:** 2026-12-17
- **Commit:** `392bc17` *(RD-014: Word-Smith/ws-history.md parser & atomic updater, .pocketscribe/sleep_state.json session delta with Git-sync baseline reset, Today/Session/Streak Sleep Stats, and file/files wording)*
- **Initiative:** `RD-014` (`OKR-03.1`, `OKR-02.1`)
- **Stories:** `US-054`, `US-055`, `US-056`
- **Highlights:**
  - Added `sleep_stats_find_history_file()`, `ws-history.md` tolerant parser (`<!-- wordsmith:history:start/end -->`, preserving `### By note` and outside-marker text verbatim), civil-calendar consecutive-day streak logic (with offline latest-active fallback when SNTP clock is unset), and atomic pre-sleep updates (`sleep_stats_commit_session()`) with graceful fallback when `Word-Smith/` is absent (`US-054`, `BL-014`).
  - Added `.pocketscribe/sleep_state.json` session delta tracking (`session_delta`) with automatic baseline reset after Git sync (`refresh_project_index_after_sync()` in `pocketscribe_nav.cpp`) so pulled words do not inflate session totals (`US-055`).
  - Extended `sleep_stats_render()` (`sleep_stats.cpp`) with `Today`, `Session`, and `Streak` telemetry in the centered single-column layout (`800×480` & `480×800`) and switched `scene`/`scenes` to `file`/`files` (`US-055`).
  - Bumped `PROJECT_VER` to `0.14.0` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, host ASan/UBSan suites (`phase4_test` 194, `phase5_test` 123, `phase3_test` 81, `phase2`), LVGL 9.6 WASM, and ESP-IDF `xteink_x4_classic` build & flash (`US-056`).

## `v0.13.0` — Minimalist `F1` Menu Hierarchy, Non-Editor E-Ink Flicker Reduction & Web Server Removal (`RD-015`)
- **Date:** 2026-12-17
- **Commit:** `e562562` *(RD-015: streamlined F1 Menu sublevels, per-project Sync list, inline shortcuts, Web Server/Sync-via-browser removal, UC8279 partial-refresh nav, black-on-white Version screen, and 168x126 PocketScribe icon)*
- **Initiative:** `RD-015` (`OKR-01.1`, `OKR-01.2`)
- **Stories:** `US-049`, `US-050`, `US-051`, `US-052`, `US-053`
- **Highlights:**
  - Reorganized `F1` Menu (`editor_ui.cpp`) to a minimal top level (`Settings...`, `Sync...`, `Storage...`, `Help (Ctrl+/)`, `Sleep now (Ctrl+P)`) with `Settings...` -> `Device...` (`Editor`, `Display`, `Keyboard`), `Connectivity...` (`WiFi (Ctrl+W)`, `Bluetooth`), `System...` (`Hardware information`, `Version: v<ver>`, `Standby timeout`, firmware updates, `Switch to <CrossPoint>`, `Factory reset`), and per-project Git sync entries under `Sync...` (`US-049`, `US-051`, `BL-019`, `BL-021`).
  - Removed `Sync via browser...` (`MENU_ITEM_KERMIT`) and `Web file server...` (`MENU_ITEM_WIFI_FILE_SERVER`) from `F1` menus (`US-050`, `BL-020`).
  - Eliminated full-screen E-Ink flashes on Homescreen/Binder/Outliner/`F1` Menu/QuickPicker transitions by skipping `huge` full-refresh promotion on `UC8279` (`display_xteink_epd.cpp`) and removing unconditional `display_request_full_refresh()` / `display_clear(0xFF)` calls (`pocketscribe_nav.cpp`, `editor_ui.cpp`, `inspector_ui.cpp`) (`US-052`, `BL-016`, `BL-017`).
  - Added black-on-white Sleep-style Version screen (`show_version_info()`) and upscaled `PS_MOTIF` / `ps_emblem_boot` by `75%` (`96×72` → `168×126`) across Sleep Stats (`sleep_stats.cpp`) and Version/Boot screens while keeping `ps_wordmark_boot` (`392×47`) unchanged.
  - Bumped `PROJECT_VER` to `0.13.0` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, host ASan/UBSan suites (`phase5_test` 123, `phase4_test` 151, `phase3_test` 81), LVGL 9.6 WASM, and ESP-IDF `xteink_x4_classic` flashed to physical X4 v2.

## `v0.12.0` — Markdown Drafting Ergonomics (`RD-013`)
- **Date:** 2026-12-17
- **Commit:** `3c7e7a7` *(RD-013: PgUp/PgDn nav shortcuts, auto-bullets on Enter, .md filenames in Binder/Outliner, cross-project Alt+P pinning, onboard [X] Del, and in-place prompt typing)*
- **Initiative:** `RD-013` (`OKR-01.2`)
- **Stories:** `US-044`, `US-045`, `US-046`, `US-047`, `US-048`
- **Highlights:**
  - Added `PageUp`/`PageDown` (and `Ctrl+Up`/`Ctrl+Down`) page jumping across Homescreen, Binder, Outliner (`pocketscribe_nav.cpp`), and `Alt+P` QuickPicker (`inspector_ui.cpp`) (`US-044`, `BL-011`).
  - Implemented `md_enter(bool shift)` in `md_editor.cpp` for automatic `- ` / `* ` / `+ ` bullet continuation on `Enter` and empty-bullet list exit (`US-045`, `BL-012`).
  - Switched `BinderModel` (`binder_ui.cpp`) and `OutlinerModel` (`outliner_ui.cpp`) to display `.md` filenames instead of YAML `title` keys (`US-046`, `BL-015`).
  - Extended `QuickPinPickerModel` and `resolve_pin_abs_path()` (`inspector_ui.cpp`) to support cross-folder and cross-project note pinning (`@Project/path/file.md`) (`US-047`, `BL-013`).
  - Added onboard `[X] Del` file deletion with confirmation prompt (`[Y/Ent] Yes  [N/Esc] Cancel`) and footer hints in `binder_ui.cpp`, `outliner_ui.cpp`, and `pocketscribe_nav.cpp`, plus `s_lbl_prompt_val` live prompt updates (`US-048`, `BL-018`).
  - Bumped `PROJECT_VER` to `0.12.0` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, host ASan/UBSan suites (`phase5_test` 123, `phase3_test` 81, `phase2_test`), LVGL 9.6 WASM, and ESP-IDF `xteink_x4_classic` on physical X4 hardware.

## `v0.11.0` — X4 Bezel Margins, Lexend Deca 14pt Typography & E-Ink Flicker Reduction (`RD-012`)
- **Date:** 2026-12-17
- **Commit:** `9a89102` *(RD-012: 12px X4 vertical bezel margins, remove secondary-pane right rail, partial-refresh prompt & inspector caching, anti-aliased Lexend Deca 14pt editor font)*
- **Initiative:** `RD-012` (`OKR-01.1`, `OKR-01.2`)
- **Stories:** `US-040`, `US-041`, `US-042`, `US-043`
- **Highlights:**
  - Set `DEFAULT_MARGIN_V = 12` (`s_top`, `s_bottom`) on `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC` (`display_margins.cpp`) so the top editor line clears the physical X4 bezel (`US-040`, `BL-007`).
  - Removed the legacy `24 px` right-hand button icon rail from `paint_inspector_panel()` (`inspector_ui.cpp`), giving the secondary pane full width (`US-041`, `BL-008`).
  - Added `try_fast_prompt_update()` in `pocketscribe_nav.cpp` (updating `s_lbl_ftr` in place instead of `lv_obj_clean(s_overlay)`) and state caching in `paint_inspector_panel()` (`inspector_ui.cpp`) to prevent full-screen E-Ink flashes during tag edits and 2-pane drafting (`US-042`, `BL-009`).
  - Generated 4-bit anti-aliased LVGL Lexend Deca fonts (`ps_font_lexend_16`, `ps_font_lexend_20`, `ps_font_lexend_22`) and wired them into `body_font()` in `editor_ui.cpp` (`US-043`, `BL-010`).
  - Bumped `PROJECT_VER` to `0.11.0` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, host ASan/UBSan suites (`phase5_test` 123, `phase4_test` 151, `phase3_test` 77), LVGL 9.6 WASM, and ESP-IDF `xteink_x4_classic` build.

## `v0.10.0` — Optional Sibling `Word-Smith/` Companion Git Sync & PocketScribe Branding (`RD-011`)
- **Date:** 2026-12-17
- **Commit:** `d605b5a` *(RD-011: automatic sibling Word-Smith/ companion sync when Word-Smith/git.cfg is present, plus PocketScribe commit/UI/Wi-Fi server branding)*
- **Initiative:** `RD-011` (`OKR-02.1`)
- **Stories:** `US-038`, `US-039`
- **Highlights:**
  - Added optional sibling `Word-Smith/` companion Git sync in `editor_ui.cpp` (`git_sync_cb()`, `companion_ws_sync_async()`): when `<sd_root>/Word-Smith/git.cfg` is configured, syncing any project (`Sample Novel`, `My Drafts`, etc.) automatically runs a follow-up `git_sync` pass on `/sdcard/Word-Smith/` (`ws-structure.md`, `ws-history.md`, `ws-settings.md`), preserves Wi-Fi until both syncs finish, and refreshes the active project's Outliner/Binder/Inspector. Non-Word-Smith users remain 100% unaffected with pure `.md` sync.
  - Replaced remaining user-facing `"Draftling"` strings with `"PocketScribe"` across Git commit author/messages (`git_sync.cpp`), firmware update prompts/notices (`editor_ui.cpp`), and the Wi-Fi File Server AP SSID, web UI, and mDNS service (`wifi_file_server.h`, `index.html`, `wifi_file_server.cpp`).
  - Bumped `PROJECT_VER` to `0.10.0` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, `git_sync` host tests (`all checks passed`), `phase5_test` (`123 checks`), LVGL 9.6 WASM build (`Version 0.10.0`), and ESP-IDF `xteink_x4_classic` build.

## `v0.9.6` — Montserrat Editor, `12 px` X4 Margins, `Ctrl+G` Modal Sync & Outliner Polish (`RD-009`)
- **Date:** 2026-12-14
- **Commit:** `169c908` *(Editor & UX polish: Montserrat editor font scale, 12 px X4 default margins, Ctrl+G modal sync, 6x50 menu accent bar fix, Outliner [E] Tag / + New beat & top-cursor defaults)*
- **Initiative:** `RD-009` (`OKR-01.2`)
- **Stories:** `US-035`, `US-036`, `US-037`
- **Highlights:**
  - Switched the Markdown Editor body and heading scale (`body_font`, `h1_font`, `h2_font`, `h3_font` in `editor_ui.cpp`) to **Montserrat** (`16..32 px`, enabled in `firmware/sdkconfig.defaults` and `linux/shim/lv_conf.h`).
  - Set default `12 px` left/right display margins on `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC` (`display_margins.cpp`) when NVS keys are unset so editor/UI text clears the physical X4 bezel.
  - Routed `Ctrl+G` (`start_project_sync()`) inside `pocketscribe_modal_is_open()` (`editor_ui.cpp`) so syncing works directly from Homescreen, Binder, and Outliner.
  - Fixed the `F1` Menu/Settings left accent bar corner notches (`54 px` row height, `6×50` bar aligned `LV_ALIGN_LEFT_MID, -18, 0`) and updated `MENU_HDR_TEXT` to `"PocketScribe > Menu"`.
  - Removed `[Tab: Outliner]` / `[Tab: Binder]` from the Binder/Outliner top bar (`pocketscribe_nav.cpp`), renamed `[E] Syn` → `[E] Tag` (`outliner_ui.cpp`) and `+ New scene` → `+ New beat` (`pocketscribe_nav.cpp`), and defaulted Binder/Outliner cursors to top (`0`) on view open/flip while preserving `.meta` cursor resume in the Editor (`phase2/test.cpp` updated).
  - Bumped `PROJECT_VER` to `0.9.6` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, 9/9 host ASan/UBSan suites passing (`phase4_test`: `151` checks, `phase5_test`: `123` checks), LVGL 9.6 WASM (`Version 0.9.6, build id d411ab7d0826`), ESP-IDF `xteink_x4_classic` (`0x368310` bytes, `45%` free) flashed to X4 v2 `ota_0`, and Context-Free Adversarial Subagent Audit (`PASS`).

## `v0.9.5` — Full-Width UI, FATFS Atomic Overwrite Fix & Rolodex Settings (`RD-009`)
- **Date:** 2026-12-14
- **Commit:** `6e2e843` *(Phase 8 polish: remove right-hand touch rail to reclaim 28 px, fix ESP-IDF FATFS rename() overwrite in atomic writers, apply Rolodex styling to F1 Menu & Settings)*
- **Initiative:** `RD-009` (`OKR-01.2`)
- **Stories:** `US-035`, `US-036`, `US-037`
- **Highlights:**
  - Removed the `28 px` right-hand vertical touch rail (`▲ ▼ ✓ ↩`) from Homescreen/Binder/Outliner (`pocketscribe_nav.cpp`) and `F1` Menu/Settings/Help (`editor_ui.cpp`), reclaiming full screen width while keeping all physical X4 hardware buttons active (`main.cpp`).
  - Fixed ESP-IDF FATFS `rename(tmp, path)` failure when overwriting existing files (`project_config.cpp`, `ws_structure.cpp`, `outliner_ui.cpp`, `inspector_ui.cpp`), fixing Homescreen `[SYNC: ON/OFF]` (`S`/`Space`), Outliner `ws-structure.md` saves, and Inspector/Synopsis saves on physical X4 MicroSD.
  - Applied Rolodex selection styling (`2 px` box + `6 px` left accent bar on selected row, zero horizontal lines on unselected rows) to `F1` Menu & Settings (`editor_ui.cpp`).
  - Bumped `PROJECT_VER` to `0.9.5` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, 9/9 host ASan/UBSan suites passing (`phase4_test`: `151` checks, `phase5_test`: `123` checks), LVGL 9.6 WASM (`Version 0.9.5, build id 575447da5091`), ESP-IDF `xteink_x4_classic` (`0x3433d0` bytes, `48%` free) flashed to X4 v2 `ota_0`, and Context-Free Adversarial Subagent Audit (`PASS`).

## `v0.9.4` — Page-Chunked Pagination, 2× Boot/Sleep Brand & Montserrat Sleep Stats (`RD-009`)
- **Date:** 2026-12-14
- **Commit:** `72ad2fa` *(Phase 8 polish: page-chunked Homescreen/Binder/Outliner pagination, 96x72 motif + 392x47 Montserrat wordmark, Montserrat Sleep Stats, Outliner U/D immediate flush)*
- **Initiative:** `RD-009` (`OKR-01.2`)
- **Stories:** `US-035`, `US-036`, `US-037`
- **Highlights:**
  - Switched Homescreen, Binder, Move Picker, and Outliner (`pocketscribe_nav.cpp`) to **page-chunked pagination** (`(cursor / max) * max`), so scrolling within a page uses zero-flash `try_fast_selection_update()` and only page boundaries trigger a full-screen refresh (`+ New project` / `+ New scene` shown on the last page).
  - Upscaled the shared 1-bit motif to `96×72` and the Montserrat wordmark to `392×47` (`ps_motif_data.h`, `ps_icons.h`, `ps_icons.c`) across both Boot (`editor_ui.cpp`) and Sleep Stats (`sleep_stats.cpp`).
  - Replaced `kFont5x7` in `sleep_stats.cpp` with self-contained 1-bit Montserrat `16 / 22 / 32` glyph tables (`ps_sleep_font.h`), eliminating all bit-style text on the Sleep Stats screen.
  - Added immediate `outliner_.flush()` on Outliner `U`/`D` (plus `Ctrl+Up`/`Ctrl+Down` aliases) in `pocketscribe_nav.cpp`.
  - Bumped `PROJECT_VER` to `0.9.4` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, 9/9 host ASan/UBSan suites passing (`phase4_test`: `151` checks, `phase5_test`: `123` checks), LVGL 9.6 WASM (`Version 0.9.4, build id 2e2d5e5570e4`), ESP-IDF `xteink_x4_classic` (`0x3438c0` bytes, `48%` free) flashed to X4 v2 `ota_0`, and Context-Free Adversarial Subagent Audit (`PASS`).

## `v0.9.3` — Unified Montserrat Sans, Rolodex Cards & Refined Brand Lockup (`RD-009`)
- **Date:** 2026-12-14
- **Commit:** `91065a5` *(Phase 8 polish: Montserrat 16/22/36 UI typography, Rolodex Homescreen/Outliner cards, generous padding, and PocketScribe top bar)*
- **Initiative:** `RD-009` (`OKR-01.2`)
- **Stories:** `US-035`, `US-036`, `US-037`
- **Highlights:**
  - Enabled `LV_FONT_MONTSERRAT_16`, `22`, and `36` (`firmware/sdkconfig.defaults`, `linux/shim/lv_conf.h`) across Boot (`s_scr_ble_prompt`), Sleep Stats (`sleep_stats.cpp` `240×28` 1-bit Montserrat 36 wordmark in `ps_motif_data.h`), Homescreen/Binder/Outliner (`pocketscribe_nav.cpp` `22 px` titles / `16 px` metadata), and `F1` Menu/Settings/Help (`editor_ui.cpp` `PS_UI_TITLE_FONT`/`PS_UI_META_FONT`).
  - Refined the `48×36` sculpted keycap (`¶`) + ruled folded page motif (`ps_motif_data.h`, `ps_icons.c`).
  - Redesigned Homescreen and Outliner as a **Rolodex** list (`card_h = 72 px`, `6 px` gap, no horizontal borders on unselected rows, `2 px` box + `6 px` left accent bar on selected row with zero-flash `try_fast_selection_update()`), increased Binder/Move row height to `42 px` and chrome bars to `40 px`/`34 px`, and updated the Homescreen top bar to `"PocketScribe > Projects (%zu)"`.
  - Bumped `PROJECT_VER` to `0.9.3` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, 9/9 host ASan/UBSan suites passing (`phase4_test`: `151` checks, `phase5_test`: `123` checks), LVGL 9.6 WASM (`Version 0.9.3, build id dc61854c955f`), ESP-IDF `xteink_x4_classic` (`0x34d670` bytes, `47%` free) flashed to X4 v2 `ota_0`, and Context-Free Adversarial Subagent Audit (`PASS`).

## `v0.9.2` — Keycap (`¶`) & Folded Page Motif (`RD-009`)
- **Date:** 2026-12-14
- **Commit:** `22a10dc` *(Phase 8 polish: 48x36 keycap with minimal pilcrow + folded page motif across boot & Sleep Stats)*
- **Initiative:** `RD-009` (`OKR-01.2`)
- **Stories:** `US-035`, `US-036`, `US-037`
- **Highlights:**
  - Updated `ps_motif_data.h`, `ps_icons.h`, and `ps_icons.c` (`ps_emblem_boot`) to the `48×36` 1-bit **Single Keycap (`¶`) + Folded Page** motif, shared across both the cold-boot splash (`editor_ui.cpp`) and Sleep Stats (`sleep_stats.cpp`).
  - Bumped `PROJECT_VER` to `0.9.2` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, 9/9 host ASan/UBSan suites passing (`phase4_test`: `151` checks, `phase5_test`: `123` checks), LVGL 9.6 WASM (`Version 0.9.2, build id fb732ad0c0eb`), ESP-IDF `xteink_x4_classic` (`0x335450` bytes, `49%` free), and Context-Free Adversarial Subagent Audit (`PASS`).

## `v0.9.1` — Minimalist `48×36` Motif & `PocketScribe` Wordmark Across Boot & Sleep (`RD-009`)
- **Date:** 2026-12-14
- **Commit:** `2b21a2d` *(Phase 8 polish: simplified 48x36 portable-typewriter motif shared with Sleep Stats + PocketScribe wordmark)*
- **Initiative:** `RD-009` (`OKR-01.2`)
- **Stories:** `US-035`, `US-036`, `US-037`
- **Highlights:**
  - Simplified `ps_emblem_boot` to an ultra-minimalist `48×36` 1-bit portable-typewriter pictogram (`ps_motif_data.h` / `ps_icons.c`: clean paper sheet, platen bar, 4 key dashes, spacebar, and carry handle).
  - Added the shared `48×36` motif to `sleep_stats_render()` (`sleep_stats.cpp`) centered above the wordmark, and updated the Sleep Stats header from `"POCKETSCRIBE"` to `"PocketScribe"`.
  - Bumped `PROJECT_VER` to `0.9.1` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, 9/9 host ASan/UBSan suites passing (`phase4_test`: `151` checks, `phase5_test`: `123` checks), LVGL 9.6 WASM (`Version 0.9.1, build id f2809cef3599`), ESP-IDF `xteink_x4_classic` (`0x335450` bytes, `49%` free), and Context-Free Adversarial Subagent Audit (`PASS`).

## `v0.9.0` — Custom PocketScribe Boot Loading Screen & Brand Identity (`RD-009`)
- **Date:** 2026-12-14
- **Commit:** `da0139a` *(Phase 8 custom 1-bit boot emblem, PocketScribe wordmark & cold-boot splash release)*
- **Initiative:** `RD-009` (`OKR-01.2`)
- **Stories:** `US-035`, `US-036`, `US-037`
- **Highlights:**
  - Added a minimal `80×56` `LV_COLOR_FORMAT_I1` 1-bit portable-typewriter & travel emblem (`ps_emblem_boot` in `ps_icons.h` / `ps_icons.c`) depicting a paper sheet with typed lines, carriage return lever, platen with knobs, sloped keybed, front carry handle, and 4-point compass star (`US-035`).
  - Redesigned `s_scr_ble_prompt` (`editor_ui.cpp`) with the centered `ps_emblem_boot` emblem, `PocketScribe` (`FONT_30`) wordmark, `2 px` horizontal divider rule, `FONT_16` status label, `2 px` bottom status bar with `v<version>` (`esp_app_get_description()->version` / `DRAFTLING_VERSION`), and `CW2017` battery readout, cleanly framed for `800×480` and `480×800`.
  - Added `editor_ui_schedule_boot_splash()` (`editor_ui.h` / `editor_ui.cpp`) and wired `main.cpp` on `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC` cold boot (`ESP_SLEEP_WAKEUP_UNDEFINED`) to display the PocketScribe splash for `1500 ms` while BLE initializes in the background before transitioning to Project Homescreen, while keeping wake-from-sleep immediate (`US-036`).
  - Bumped `PROJECT_VER` to `0.9.0` (`firmware/CMakeLists.txt`). Verified zero changes to `editor.cpp`, 9/9 host ASan/UBSan suites passing (`phase5_test`: `123` checks), LVGL 9.6 WASM (`Version 0.9.0, build id aaee9ce44298`), ESP-IDF `xteink_x4_classic` (`0x335380` bytes = `3,363,712` bytes, `49%` free in `ota_0`), and Context-Free Adversarial Subagent Audit (`PASS`) (`US-037`).

## `v0.8.4` — X4 Power `2 s` Hold Sleep & `Up` `2 s` Hold Forget Keyboards (`RD-007`)
- **Date:** 2026-12-14
- **Commit:** `953f9e4` *(Hardware ergonomics: Power 2 s hold -> deep sleep via editor_ui_request_sleep(), Up 2 s hold -> forget BLE keyboards)*
- **Initiative:** `RD-007` (`OKR-03.1`)
- **Highlights:**
  - Updated `xteink_x4_classic_power_key_poll_cb()` (`firmware/main/main.cpp`) so holding the Power button (`GPIO3`) for `2 s` triggers `editor_ui_request_sleep()` (prompts to save/discard if unsaved changes exist, otherwise enters deep sleep with the Sleep Stats Screen).
  - Moved `ble_keyboard_forget_all()` to a `2 s` hold on the `Up` button (`BTN_LEFT_PIN` in `xteink_x4_classic_nav_poll_cb()`), matching `ONEPAGE_C61` ergonomics.
  - Bumped `PROJECT_VER` to `0.8.4` (`firmware/CMakeLists.txt`).

## `v0.8.3` — Hide `Word-Smith/` Internal Folder Across Binder & Homescreen (`BL-006`)
- **Date:** 2026-12-14
- **Commit:** `fb836f9` *(BL-006: skip Word-Smith/ and ws-settings.md in Binder, Move Picker, Homescreen, and project stats)*
- **Initiative:** `RD-007` (`OKR-02.1`)
- **Backlog Items:** `BL-006`
- **Highlights:**
  - Updated `binder_ui.cpp` (`scan_dirs()`, `collect_dirs_rec()`), `project_config.cpp` (`count_md_recursive()`, `HomeScreenModel::refresh()`), and `projects.cpp` (`project_list()`, `project_stats_walk()`) to skip `Word-Smith` directories and `ws-settings.md` alongside `ws-structure.md`, while `ws_find_structure_file()` continues reading/writing `Word-Smith/ws-structure.md` behind the scenes.
  - Added `test_bl006_hide_word_smith_folder()` to `phase5/test.cpp` (`phase5_test: PASS (123 checks)`).
  - Verified zero changes to `editor.cpp`, 9/9 host ASan/UBSan suites passing, LVGL 9.6 WASM (`v0.8.3`, `a7bd0489b702`), and ESP-IDF `xteink_x4_classic` (`0x334d20` bytes, `49%` free).

## `v0.8.2` — Word-Smith Default `Word-Smith/ws-structure.md` Resolution (`BL-005`)
- **Date:** 2026-12-14
- **Commit:** `9f34755` *(BL-005: unified Word-Smith/ws-structure.md lookup across Inspector, Sleep Stats & Binder)*
- **Initiative:** `RD-007` (`OKR-02.1`)
- **Backlog Items:** `BL-005`
- **Highlights:**
  - Extracted `ws_find_structure_file()` in `ws_structure.h` / `ws_structure.cpp` and wired `binder_ui.cpp`, `inspector_ui.cpp`, and `sleep_stats.cpp` to resolve `<project>/ws-structure.md`, `<project>/Word-Smith/ws-structure.md`, and sibling `<sd_root>/Word-Smith/ws-structure.md` (and excluded `Word-Smith/ws-structure.md` / `Word-Smith/ws-settings.md` from `Ctrl+K` pinned-reference results).
  - Verified zero changes to `editor.cpp`, 9/9 ASan/UBSan host suites passing, LVGL 9.6 WASM build, and ESP-IDF `xteink_x4_classic` build (`< 6.25 MB`).

## `v0.8.1` — Build Version Header & Direct Cold-Boot Homescreen (`RD-010`)
- **Date:** 2026-12-14
- **Commit:** `9f34755` *(Phase 7 patch: visible version badge & direct Homescreen cold boot; committed alongside v0.8.2)*
- **Initiative:** `RD-010` (`OKR-01.2`)
- **Stories:** `US-031`, `US-033`
- **Highlights:**
  - Updated `PROJECT_VER` to `0.8.1` (`firmware/CMakeLists.txt`) and surfaced `v<version>` in the Homescreen header (`POCKETSCRIBE v0.8.1 > Projects (N)`, `pocketscribe_nav.cpp`) and `F1` Menu header (`POCKETSCRIBE v0.8.1 > Menu`, `editor_ui.cpp`).
  - Routed X4 cold boot (`main.cpp`) directly to PocketScribe's Project Homescreen (`editor_ui_show_file_browser()`) while `ble_keyboard_init()` connects in the background, and kept Homescreen/Binder/Outliner open on BLE disconnect on X4 (`editor_ui.cpp`), refreshing the header keyboard icon on connect/disconnect.
  - Verified `phase5_test` (`117` checks `PASS`), LVGL 9.6 WASM (`effcb153da4e`), and ESP-IDF `xteink_x4_classic` (`0x334cb0` bytes, `49%` free).

## `v0.8.0` — X4-Native Typography, 1-Bit Iconography, Card Hierarchy & Editor Polish (`RD-010`)
- **Date:** 2026-12-14
- **Commit:** `7098cb7` *(Phase 7 X4-native typography, iconography, card spacing & Option A editor polish release)*
- **Initiative:** `RD-010` (`OKR-01.2`)
- **Stories:** `US-031`, `US-032`, `US-033`, `US-034`
- **Highlights:**
  - Upgraded Homescreen, Binder, Outliner (`pocketscribe_nav.cpp`), and `F1` Menu/Settings/Help (`editor_ui.cpp`) from `14 px` `Montserrat 14` to crisp 1-bit `19 px` (`hires_11`) titles and `16 px` (`hires_9`, guarded via `DRAFTLING_HIRES_SLOT_9`/`FONT_9` with `hires_11`/`FONT_11` fallback) metadata while keeping `LV_SYMBOL_*` on `LV_FONT_DEFAULT` in the X4 rail (`US-031`).
  - Added 8 hand-crafted `16×16` `LV_COLOR_FORMAT_I1` 1-bit icons (`ps_icons.h`, `ps_icons.c`: project, closed/open folder, scene, sync on/off, battery, BLE keyboard) wired into Homescreen, Binder, Outliner, and header status indicators (`US-032`).
  - Increased Homescreen/Outliner cards to `60 px` (`+ New` `38 px`), Binder/Move rows to `32 px`, header/footer to `34 px`/`28 px`, and `F1` Menu/Settings cards to `2 px` borders + `10 px` vertical padding + `6 px` selection bars while preserving zero-flash `try_fast_selection_update()` (`US-033`).
  - Implemented Option A editor polish (`US-034`): Focus Mode (`Ctrl+H` hiding/restoring chrome bars, `Ctrl+Shift+H` for Find & Replace), crisper default editor font (`s_font_size = 14`, `21 px` Hack on X4 HIDPI), and `LVGL_TASK_MIN_DELAY_MS = 5` on `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC` (`lvgl_port.cpp`) with zero changes to `editor.cpp`.
  - Verified 9/9 host ASan/UBSan suites (`phase5_test` 117 checks, `git_sync` all checks passed), LVGL 9.6 WASM (`c9f7bcf43bfc`), ESP-IDF `xteink_x4_classic` (`0x334c80` bytes, `49%` free), and Context-Free Adversarial Subagent Audit (`PASS`).

## `v0.7.0` — Physical Xteink X4 v2 Hardware Bring-Up, `UC8279` Tuning & Dual-Boot Verification (`RD-007`)
- **Date:** 2026-12-14
- **Commit:** `f0c018c` *(Phase 6 physical X4 v2 hardware bring-up release)*
- **Initiative:** `RD-007` (`OKR-01.1`, `OKR-03.1`)
- **Stories:** `US-027`, `US-028`, `US-029`, `US-030`
- **Highlights:**
  - Renamed ESP-IDF project to `pocketscribe` (`firmware/CMakeLists.txt`), fixed ESP32-S3 format/guard warnings (`editor_ui.cpp`, `project_config.cpp`, `pocketscribe_nav.cpp`), and compiled `pocketscribe.bin` (`0x3347c0` bytes = `3,360,704` bytes, `49%` free under the `6.25 MB` OTA slot budget).
  - Flashed `ota_0` on physical Xteink X4 v2 (`ESP32-S3 rev v0.2`, `8 MB` Octal PSRAM, `16 MB` flash) alongside `CrossPoint` (`ota_1`) and verified bidirectional `BootRecord` `otadata` slot switching (`US-028`).
  - Upgraded `uc8279_display_fast()` (`display_xteink_epd.cpp`) with byte-aligned dirty-box `0x90` `PARTIAL_WINDOW`, `600 ms` idle `Settle` pass, `1500 ms` `POWER_OFF`, and `CONFIG_DRAFTLING_XTEINK_SPI_CLOCK_MHZ=20` (`US-029`).
  - Eliminated full-screen black flash on Homescreen/Binder/Outliner `Up`/`Down` via `try_fast_selection_update()` (`pocketscribe_nav.cpp`), bumped 1-bit borders/rules to `2 px` + `6 px` selection bars, routed transient status messages to the modal footer (`pocketscribe_modal_set_status()`), and verified `CW2017`, `1-bit SDMMC`, `7` RTC buttons, `BLE` keyboard, `USB MSC` (`SD card via USB`), live Wi-Fi GitHub sync (`owner/sample-novel`), and `Sleep Stats` + `GPIO3` wake on physical hardware (`US-030`).
  - Hardened pre-sleep LVGL locking (`main.cpp`), bounded `epd_wait_busy_uc_idle_high()`, and fixed modal screen-parenting/`teardown_screens()` lifecycle (`pocketscribe_nav.cpp`, `editor_ui.cpp`), passing `editor.cpp` untouched (`0` changes), 9/9 host ASan/UBSan suites (`phase5_test` 117 checks), LVGL 9.6 WASM (`9bf6da8f9fb8`), and Context-Free Adversarial Subagent Audit (`PASS`).

## `v0.6.0` — Live GitHub + Obsidian Word-Smith Two-Way Vault Sync (`RD-008`)
- **Date:** 2026-12-13
- **Commit:** `9bfa9eb` *(RD-008 GitHub & Obsidian sync release)*
- **Initiative:** `RD-008` (`OKR-02.1`)
- **Stories:** `US-023`, `US-024`, `US-025`, `US-026`
- **Highlights:**
  - Validated live two-way sync against private GitHub repo `owner/sample-novel` via fine-grained PAT (`x-access-token`) in the LVGL 9.6 Web Simulator (`Git: Sync complete (committed, rebased, 2 file(s) updated, pushed)`).
  - Hardened `git_net.c` and `git_sync.cpp`: HTTP `401`/`403`/`404` status mapping across `find_ref`/`fetch_pack`/`push`, `NULL` push-report guard, and leading-whitespace/`#`-comment/quote stripping in `git.cfg`.
  - Added post-sync `.pocketscribe/index.json` refresh and safe modal/inspector reload (`NavController::on_project_synced()`, `pocketscribe_modal_on_project_synced()`), selective `sync_enabled` enforcement, `[SYNC: --]` badge when `git.cfg` is absent, and `context_project()` modal selection (`pocketscribe_modal_get_project()`).
  - Verified zero changes to `editor.cpp`, all 9 ASan/UBSan host suites (`phase5_test` `117` checks, `git_sync` all checks passed), and LVGL 9.6 WASM build (`9204090241bf`).

## `v0.5.9` — Letter & `Cmd`/`Ctrl` Shortcuts Replacing `Fx` & `Opt`/`Alt` (`RD-005`)
- **Date:** 2026-12-12
- **Commit:** `bfec614` *(Phase 5 shortcut ergonomics release)*
- **Initiative:** `RD-005` (`OKR-01.2`)
- **Stories:** `US-020`
- **Highlights:**
  - Replaced `Fx` and `Alt`/`Opt` shortcuts in Help, footers, and handlers with letter / `Cmd`/`Ctrl` bindings (while keeping legacy `Fx`/`Alt` aliases working):
    - Menu: `Ctrl+M` (works from modals too); Help: `Ctrl+/`; Binder: `Ctrl+E`; Outliner: `Ctrl+U`; Pin Note: `Ctrl+K`; Outliner reorder: `U` / `D`; Web Files: `Ctrl+D`; Full screen: `Ctrl+\`.
  - Updated `build_help_text()` (`editor_ui.cpp`) to display `Cmd+` on Mac / `Ctrl+` elsewhere with zero `Fx` or `Opt`/`Alt` entries.
  - Verified `phase5`, `phase3`, and `phase2` ASan/UBSan suites (`PASS`), LVGL 9.6 WASM build (`d1b6d4a35b27`), and `editor.cpp` untouched.

## `v0.5.8` — Help Page Action-First Format (`RD-005`)
- **Date:** 2026-12-12
- **Commit:** `0abe250` *(Phase 5 Help formatting release)*
- **Initiative:** `RD-005` (`OKR-01.2`)
- **Stories:** `US-020`
- **Highlights:**
  - Updated `build_help_text()` in `editor_ui.cpp` to list **Action → Key** (e.g., `Files (upload / download)    F9`) with one action per line instead of batched shortcuts. LVGL 9.6 WASM build `5393d9eb9034` passing.

## `v0.5.7` — PocketScribe-Native Help Page (`RD-005`)
- **Date:** 2026-12-12
- **Commit:** `d98c6ee` *(Phase 5 Help page release)*
- **Initiative:** `RD-005` (`OKR-01.2`)
- **Stories:** `US-020`
- **Highlights:**
  - Replaced 150+ lines of legacy Draftling EPUB Reader, Book Browser, Table of Contents, and flat file browser help text in `editor_ui.cpp` with a concise PocketScribe-native Help page covering Homescreen, Binder (`N`/`F`/`M`), Outliner (`Tab`/`E`/`S`), Split-Pane Inspector (`Ctrl+1/2/3`, `Ctrl+Tab`, `Alt+P`), and Web Simulator shortcuts.
  - Styled `s_scr_help` with PocketScribe's Phase 5 1-bit chrome (`POCKETSCRIBE > Help`, `LV_FONT_DEFAULT`, right-hand X4 button rail, and `[Up/Dn/PgUp/PgDn] Scroll  [Esc] Close` footer). LVGL 9.6 WASM build `2124a3545f78` passing.

## `v0.5.6` — Streamlined `F1` Menu & Settings (`RD-005`)
- **Date:** 2026-12-12
- **Commit:** `177b892` *(Phase 5 menu streamline release)*
- **Initiative:** `RD-005` (`OKR-01.2`)
- **Stories:** `US-020`
- **Highlights:**
  - Removed legacy Draftling menu/settings items (`Open a book...`, Fountain `Suggest character names` & `Capitalize scene headings`, `Files outside projects...`, and redundant `Close menu (Esc / F1)`).
  - Flattened `Synchronize: <project>` and `Connect to a GitHub repo...` directly onto the root `F1` menu (`editor_ui.cpp`), with `LV_FONT_DEFAULT` + `Quit PocketScribe` branding (`c3d8dd7`, `ce82a9c`, `b2ffeee`).

## `v0.5.5` — X4-Native 1-Bit Card Styling for `F1` Menu & Settings (`RD-005`)
- **Date:** 2026-12-12
- **Commit:** `272c2c5` *(Phase 5 Menu/Settings aesthetic release)*
- **Initiative:** `RD-005` (`OKR-01.2`)
- **Stories:** `US-020`
- **Highlights:**
  - Restyled `s_scr_menu` (`F1` Menu) and `s_scr_settings` (`Settings`) in `editor_ui.cpp` to match PocketScribe's Phase 5 XType-inspired 1-bit card aesthetic: `POCKETSCRIBE > Menu` / `POCKETSCRIBE > Settings` breadcrumb headers, zero-gap bordered rows with `5 px` solid black left selection bars (replacing full-row black inversion), right-hand clickable X4 button rail, and bottom shortcut footers.
  - Built LVGL 9.6 WASM (`build id 3ec49192370a`) and visually verified both screens in the browser simulator with zero console errors.

## `v0.5.4` — Editor `Esc` One-Level-Up Routing & Status Bar Visibility (`RD-005`)
- **Date:** 2026-12-12
- **Commit:** `5cd1338` *(Phase 5 Esc hierarchy release)*
- **Initiative:** `RD-005` (`OKR-01.2`)
- **Stories:** `US-017`, `US-020`
- **Highlights:**
  - Updated `editor_ui_show_file_browser()` (`editor_ui.cpp`) and `NavController::open_binder()` (`pocketscribe_nav.cpp`) so pressing `Esc` from an open project file goes **one level up** to that project's Folder Binder (with the file selected), and `Esc` from Binder goes one level up to the Project Homescreen (`sd_root_` auto-resolved).
  - Included `88ca986` status bar fallback (`F1:Menu` on narrow screens) and split-pane Inspector initialization guard. Expanded `phase5_test` to `77` checks (`PASS`).

## `v0.5.3` — Binder Move File to Folder (`RD-005`)
- **Date:** 2026-12-12
- **Commit:** `16fd592` *(Phase 5 Binder move release)*
- **Initiative:** `RD-005` (`OKR-01.2`)
- **Stories:** `US-022`
- **Highlights:**
  - Added `BinderModel::list_folders()` and `BinderModel::move_selected_file()` (`M` key) in `binder_ui.cpp` and `pocketscribe_nav.cpp` with a 1-bit destination folder picker (`(Project Root)` + all subdirectories), atomic `.pocketscribe/index.json` key migration, and no-clobber protection.
  - Expanded `phase5_test` to `71` checks (`PASS`) and rebuilt `web_client/dist/draftling.wasm`.

## `v0.5.2` — Binder In-Place File (`N`) & Folder (`F`) Creation (`RD-005`)
- **Date:** 2026-12-12
- **Commit:** `d28b930` *(Phase 5 Binder create release)*
- **Initiative:** `RD-005` (`OKR-01.2`)
- **Stories:** `US-021`
- **Highlights:**
  - Added `BinderModel::create_file()` (`N`) and `BinderModel::create_folder()` (`F`) in `binder_ui.cpp` and `pocketscribe_nav.cpp` with inline prompts, parent-folder scoping, strict `---` YAML frontmatter on new `.md` files, and path-traversal rejection.
  - Updated `BinderModel::format_footer()` with `[N] File  [F] Dir` hints, expanded `phase5_test` to `59` checks (`PASS`), and rebuilt `web_client/dist/draftling.wasm`.

## `v0.5.1` — Split-Pane File Browser Routed to PocketScribe Homescreen (`RD-005`)
- **Date:** 2026-12-12
- **Commit:** `b460ff4`
- **Initiative:** `RD-005` (`OKR-01.2`)
- **Stories:** `US-017`
- **Highlights:**
  - Replaced `show_inpane_browser()` inside `editor_ui_show_file_browser()`'s `s_pane_count > 1` branch (`firmware/components/editor/editor_ui.cpp`) with `ps_open_modal('h')` so split-pane mode (`Ctrl+2`/`Ctrl+3` or NVS-restored split) also lands on PocketScribe's Project Homescreen instead of Draftling's legacy `"Open into pane: projects"` list.

## `v0.5.0` — Phase 5: X4-Native E-Ink Homescreen, Card UI & Guided User Flows (`RD-005`)
- **Date:** 2026-12-12
- **Commit:** `9790f4f`
- **Initiative:** `RD-005` (`OKR-01.2`)
- **Stories Delivered:** `US-017`, `US-018`, `US-019`, `US-020`
- **Highlights:**
  - **Default Cold-Boot & `Esc` Routing (`US-017`):** Cold boot (when not restoring a sleep session) and single-pane `Esc` land directly on PocketScribe's Project Homescreen (`pocketscribe_nav.cpp` / `editor_ui.cpp`) instead of Draftling's legacy flat file browser; `Enter` on a project card opens the Folder Binder, `Esc` from Binder returns to Homescreen, and wake from sleep still resumes directly into the Prose Editor.
  - **Tight Zero-Gap XType-Inspired Card Grammar (`US-018`):** Project Homescreen and Scene Outliner (`Alt+O`) render as shared-border (`0 px` vertical gap) 1-bit cards with a `5 px` solid black left selection bar, `+ New project` / `+ New scene` action rows, and word/target/sync metadata.
  - **Distinct Binder vs. Outliner Visual Density (`US-019`):** Folder Binder (`Alt+B`) renders compact 1-line tree rows (`22 px` height, `▾`/`▸` chevrons, indent, flag, rolled-up word counts) vs. Scene Outliner's 2-line story cards (`46 px` height, title, `[DRAFT]`/`[REVISE]`/`[DONE]` badge, `words/target`, synopsis quote), with `[Tab: Outliner]` / `[Tab: Binder]` cues in both headers.
  - **X4 Button Rail & Unified Chrome (`US-020`):** Right-hand `▲ ▼ ✓ ↩` clickable button rail (`LV_SYMBOL_UP`/`DOWN`/`OK`/`LEFT`) rendered on `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC` and `CONFIG_DRAFTLING_MODEL_WEB` across Homescreen, Binder, Outliner, and Split-Pane Inspector (`inspector_ui.cpp`), with consistent top breadcrumb headers and bottom shortcut footers.
  - **Verification:** Zero changes to `editor.cpp` (0 ms typing overhead), all 9 ASan/UBSan host test suites passing (`phase5_test` 42 checks), LVGL 9.6 WebAssembly simulator (`web_client/dist/draftling.wasm`) built and visually verified in browser with zero console errors, and Context-Free Adversarial Subagent Audit `PASS`.

## `v0.4.1` — WebAssembly Simulator Black-on-White E-Ink Theme Default (`RD-004`)
- **Date:** 2026-12-12
- **Commit:** `8dc9473`
- **Initiative:** `RD-004` (`OKR-01.2`)
- **Highlights:**
  - Added `"Black on white"` (`0x000000` on `0xFFFFFF`) as the default color theme (`s_theme_idx = 0`) for `CONFIG_DRAFTLING_MODEL_WEB` in `firmware/components/editor/editor_ui.cpp`, unifying the WebAssembly simulator's Prose Editor and File Browser with PocketScribe's E-Ink overlays (`pocketscribe_nav.cpp`, `inspector_ui.cpp`).
  - Rebuilt and verified `web_client/dist/draftling.wasm` (`b9fb413723ae`) in the browser with zero console or runtime errors.

## `v0.4.0` — Phase 4: Xteink X4 v2 Hardware Bring-Up, CrossPoint Dual-Boot & Sleep Stats Screen (`RD-004`)
- **Date:** 2026-12-12
- **Commit:** `b78a520`
- **Initiative:** `RD-004` (`OKR-03.1`, `OKR-01.1`)
- **Stories Delivered:** `US-013`, `US-014`, `US-015`, `US-016`
- **Backlog Resolved:** `BL-004`
- **Highlights:**
  - Verified `firmware/main/boards/xteink_x4_classic.h` against XType `[env:x4c]` / FreeInk SDK pin assignments and exposed `CONFIG_DRAFTLING_XTEINK_SPI_CLOCK_MHZ` (`5..20` MHz, safe OEM default `5` MHz) in `Kconfig.projbuild` and `display_xteink_epd.cpp` (`US-013`).
  - Resolved `BL-004`: aligned `firmware/partitions_xteink_x4_classic.csv` (and added `firmware/partitions_dual.csv`) byte-for-byte with CrossPoint/XType's 16 MB dual-boot layout (`nvs` @ `0x9000/0x5000`, `otadata` @ `0xE000/0x2000`, 6.25 MB `ota_0`/`ota_1` @ `0x10000`/`0x650000`, `spiffs` @ `0xC90000`, `coredump` @ `0xFF0000`) and implemented safe direct `BootRecord` `otadata` slot switching (`dual_boot.cpp`) hooked into F1 -> System & Storage (`Switch to <CrossPoint>`) (`US-014`).
  - Replaced the blank white wipe in `pre_sleep_autosave()` (`firmware/main/main.cpp`) with an isolated, zero-power white-background Sleep Stats Screen (`sleep_stats.cpp`) pulling active project words, target progress bar, scene status counts, active scene, and battery percentage from `.pocketscribe/index.json`, honoring `DISPLAY_LOGICAL_WIDTH`/`DISPLAY_LOGICAL_HEIGHT` bezel margins and `DISPLAY_ROTATE_EFFECTIVE` (`0°`/`90°`/`180°`/`270°`) (`US-015`).
  - Documented exact ESP-IDF build, `idf.py size`, SPI benchmark, and dual-boot `esptool.py` flash commands in `docs/xteink-x4-v2-bringup.md`.
  - Verified zero changes to `editor.cpp` (0 ms added typing latency), 8/8 ASan/UBSan host test suites passing (`phase4` 151/151 checks), clean LVGL 9.6 WebAssembly compile (`web_client/dist/draftling.wasm`), and independent Context-Free Adversarial Subagent Audit `PASS` (`US-016`).

## `v0.3.0` — Phase 3: Split-Pane Frontmatter Inspector & Pinned Research Reference (`RD-003`)
- **Date:** 2026-12-12
- **Commit:** `ad4d3df`
- **Initiative:** `RD-003` (`OKR-01.2`)
- **Stories Delivered:** `US-009`, `US-010`, `US-011`, `US-012`
- **Highlights:**
  - Added isolated Phase 3 module (`inspector_ui.cpp` / `private_include/inspector_ui.h`) driving Draftling's existing `s_panes[1]` and `EDITOR_MAX_DOCS=2` pool with minimal hooks in `editor_ui.cpp` and **zero** changes to `editor.cpp` (0 ms added typing latency) (`US-012`).
  - Added Linked Frontmatter Inspector mode (secondary pane default) auto-following Pane 0's active scene YAML properties (`title`, `synopsis`, `tags`, custom keys) and Word-Smith `ws-structure.md` flag/target metadata, with inline editing (`Enter`/`E`), flag cycling (`S`), atomic strict-`---` write-back, and incremental `.pocketscribe/index.json` updates (`US-009`).
  - Added keyboard-only `Alt+P` fuzzy quick picker with recents-first ranking to pin any project `.md` reference note into `s_panes[1]` (or unpin via `[Inspector: Active Scene]`) and seamless `Ctrl+Tab` pane switching (`US-010`).
  - Persisted per-project `split_ratio` (`50/50`, `2/3`, `1/3`) and `last_pinned_file` atomically in `.pocketscribe/config.json` via `project_config.cpp` with safe missing/traversal path fallback (`US-011`).
  - Verified across all 7 ASan/UBSan host test suites (`phase3` 77/77 checks, `phase2`, `frontmatter`, `ws_structure`, `projects`, `undo`, `git_sync`), full LVGL 9.6 WebAssembly compile (`web_client/dist/draftling.wasm`), and independent Context-Free Adversarial Subagent Audit (`PASS` after fixing 5 findings).

## `v0.2.1` — LVGL 9.6 / WASM Full-Build Cleanup (`RD-002`)
- **Date:** 2026-12-12
- **Commit:** `2779df7`
- **Initiative:** `RD-002` (`OKR-01.2`)
- **Highlights:**
  - Removed 7 leftover Fountain (`scan_ck_ftn` / `ftn_state_t`) references in `editor_ui.cpp` uncovered by full Emscripten + LVGL 9.6 WebAssembly compilation.
  - Fixed `s_newfmt_opt_lbl` out-of-bounds loop reset in `editor_ui.cpp` (`NEWFMT_COUNT = 1`) for Markdown-only builds.
  - Verified full WebAssembly firmware build (`web_client/dist/draftling.wasm`) compiles and links cleanly with 0 errors.

## `v0.2.0` — Phase 2: Project Homescreen, Modal Binder & Scene Outliner (`RD-002`)
- **Date:** 2026-12-12
- **Commit:** `5dea229`
- **Initiative:** `RD-002` (`OKR-01.2`)
- **Stories Delivered:** `US-005`, `US-006`, `US-007`, `US-008`
- **Highlights:**
  - Added `.pocketscribe/config.json` atomic persistence and minimalist Project Homescreen (`project_config.cpp`) with recursive `.md` counts, cached word totals, and per-project selective sync toggles (`Space`/`S`), plus nested path support in `projects.cpp` (`US-005`).
  - Added keyboard-driven Modal Folder/File Binder (`Alt+B`, `binder_ui.cpp`) mirroring arbitrary-depth user-defined folders in `ws-structure.md` order with rolled-up folder word counts (`US-006`).
  - Added keyboard-driven Scene Outliner (`Alt+O`, `outliner_ui.cpp`) with Word-Smith order, frontmatter synopses, flags, `words/target` progress, `Alt+Up`/`Alt+Down` atomic `ws-structure.md` reordering, inline flag cycling (`S`), and strict `---` YAML synopsis editing (`E`) (`US-007`).
  - Added context-preserving `Tab` / `Alt+B` / `Alt+O` modal navigation (`pocketscribe_nav.cpp`) with responsive `800×480` landscape and `480×800` portrait layouts, LVGL 9.6 overlay integration in `editor_ui.cpp`, and zero changes to `editor.cpp`'s keystroke path (`US-008`).
  - Verified across 6 ASan/UBSan host test suites (`phase2`, `projects`, `frontmatter`, `ws_structure`, `undo`, `git_sync`) and independent adversarial subagent audit.

## `v0.1.0` — Phase 1: Obsidian Word-Smith Data Model & Recursive Nested Git Sync (`RD-001`)
- **Date:** 2026-12-12
- **Commit:** `84badd0`
- **Initiative:** `RD-001` (`OKR-02.1`)
- **Stories Delivered:** `US-001`, `US-002`, `US-003`, `US-004`
- **Backlog Resolved:** `BL-001`, `BL-002`, `BL-003`
- **Highlights:**
  - Forked `clackups/draftling` base and stripped `.fountain`, `.txt`, and EPUB reader (`US-001`) for a lean Markdown-only core.
  - Added Word-Smith-safe YAML frontmatter parser/writer (`frontmatter.cpp`) with strict `---` fences (`BL-002`) and prose-offset splitting in `editor.cpp` (`US-002`).
  - Added Word-Smith `ws-structure.md` parser/atomic writer and incremental `.pocketscribe/index.json` cache (`ws_structure.cpp`), verified against the real-world `Sample Novel` fixture (`US-003`, `BL-003`).
  - Extended `git_sync` (`git_sync.cpp`, `git_merge.c`) for recursive nested Obsidian folders, 3-way directory merging, `.pocketscribe/` exclusion, and fast-forward `remoteref` tracking (`US-004`, `BL-001`).
  - Verified across 5 ASan/UBSan host test suites (`undo`, `projects`, `frontmatter`, `ws_structure`, and 15/15 `git_sync` tests).
