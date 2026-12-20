# 🗺️ PocketScribe — Now-Next-Later Outcome Roadmap

> Governed by Janna Bastow's **Granularity Funnel**: detailed User Stories (`US-XXX`) exist strictly in **🔥 NOW**; **⚡ NEXT** holds candidate `Scope`; **🔭 LATER** holds strategic `Themes`.

---

## 🔥 NOW (100% Certainty — Active Cycle)

### `RD-023` — Lean X4 Codebase Pruning & Dead Upstream Feature Removal
- **Parent Objective / Target KR:** `OKR-03` ➔ `OKR-03.1` *(also advances `OKR-01.2`)*
- **Domain:** Firmware & Codebase Hygiene | **Priority:** High | **Value / Effort:** High / Large
- **Traceability:** `BL-029`
- **Problem:** Inherited upstream Draftling assets (unused multi-script fonts, HarfBuzz, IME dicts, FastEPD, ~25 unrelated boards, dormant `fw_update`, unreachable `wifi_file_server`/`kermit`, and dead EPUB/Draftbox/Fountain UI) account for ~78% (~19 MB) of the tracked repository, ~700+ KB of `pocketscribe.bin`, unnecessary third-party license burden, and dormant security surfaces (`F-01`, `F-07`, `F-17`, `F-26`) ahead of public open-sourcing.
- **Outcome:** PocketScribe ships as a lean, maintainable Xteink X4 v2 codebase (keeping `web_client` WASM simulator and `linux/` working with Latin-only fonts, `0` changes to `editor.cpp`), with `18.80 MB` (`-78.3%`, 691 files / -296.5k LOC) pruned from git, `~760 KB` (`0x3bf200` → `0x3012d0`, `40%` → `52%` free in `ota_0`) saved in `pocketscribe.bin`, and every pruned upstream component's prior existence documented in SSOT (`docs/ARCHITECTURE.md` §10).
- **Candidate Solution / Hypothesis:** Remove unreachable firmware components (`fw_update`, `wifi_file_server`, `kermit`, `draftbox`, `draftling_logo`), dead `editor_ui.cpp` code (EPUB, Draftbox, Kermit, Wi-Fi File Server, Fountain autocomplete, 1-option `newfmt`), unused multi-script fonts/`harfbuzz`/`ime`/Hack sizes/LVGL widgets, and non-X4 hardware boards/drivers (`fastepd`, `epdiy`, `io_expander`, `power`, `touchscreen`, `usb_kbd`, `tab5_kbd`, `matrix_kbd`, ~25 non-X4 presets/drivers), verifying with host ASan/UBSan + WASM + ESP-IDF `xteink_x4_classic` builds.
- **Active Stories:** `US-064`, `US-065`, `US-066`, `US-067`, `US-068`

---

## ⚡ NEXT (60–80% Certainty — Upcoming Cycles)

### `RD-024` — Public Open-Source Release Gate (Licensing, Privacy, Web & Linux Hardening)
- **Parent Objective / Target KR:** `OKR-02` ➔ `OKR-02.1`
- **Domain:** Open-Source Readiness & Security | **Priority:** Critical | **Value / Effort:** High / Medium
- **Traceability:** `BL-030`, `BL-031`, `BL-032`, `BL-033`
- **Problem:** Missing SIL OFL 1.1 notices for Lexend Deca and Montserrat derivatives, incomplete third-party attribution, private repo references, and web/Linux security issues (`OP_READ` `git.cfg`, `?keylog` persistence, `wifi_linux.c` `argv` passwords) block publishing the source code safely.
- **Outcome:** PocketScribe passes full open-source licensing, privacy, and web/Linux security verification ready for public release.
- **Candidate Scope:**
  - Root `THIRD_PARTY_LICENSES.md` + `NOTICE` (SIL OFL 1.1 for Lexend Deca & Montserrat + retained third-party libs), `deb/copyright` & `dual_boot.cpp` attribution (`P-01`, `P-02`).
  - Scrub private repo/project names from tracked files; harden `.gitignore`, `README.md`, and contributor docs; remove duplicate `verify-story.{js,cjs}` / `.githooks/commit-msg` (`P-03`, `P-07`, `P-11`, `P-14`, `P-15`).
  - Harden `web_client` (`OP_READ` `git.cfg` block, remove `?keylog`, CSP, `serve.py` `127.0.0.1`, `http_client_web.c`) and `linux/` (`wifi_linux.c`, `http_client_linux.c`, `nvs_linux.cpp`, Makefile SHA-256 pinning) (`P-04`–`P-06`, `P-08`–`P-10`, `P-12`, `P-13`).

### `RD-025` — Firmware Security, Crash-Safe Storage & Editor Data-Integrity Hardening
- **Parent Objective / Target KR:** `OKR-02` ➔ `OKR-02.1` *(also advances `OKR-01.2` & `OKR-03.1`)*
- **Domain:** Firmware Security & Reliability | **Priority:** High | **Value / Effort:** High / Large
- **Traceability:** `BL-034`, `BL-035`, `BL-036`, `BL-037`, `BL-038`, `BL-039`, `BL-040`
- **Problem:** Untrusted Git sync parsing (`OID` path traversal/symref injection, `git_odb`/`git_buf`/`run_sync` overflows, HTTP creds), unauthenticated BLE auto-connect/pairing, plaintext `wifi.cfg`/`git.cfg` surviving forget/factory reset, `@` pin/`last_rel`/`Save As` path exposure, 6 non-crash-safe atomic writers, and shallow dual-boot verification create security and data-loss risks.
- **Outcome:** PocketScribe firmware resists untrusted Git/BLE/path inputs, wipes secrets properly, uses one crash-safe atomic write layer, and verifies alternate dual-boot images before switching.
- **Candidate Scope:**
  - Harden `git_sync` (`git_net.c`, `git_odb.c`, `git_pack.c`, `git_merge.c`, `git_sync.cpp`) (`F-02`–`F-06`, `F-13`–`F-16`, `F-27`).
  - Harden BLE pairing/reconnect, Wi-Fi `WIFI_AUTH_WPA2_PSK` + forget, Factory Reset credential wipe, `@` pin/`last_rel`/`Save As` guards, `mbedtls_platform_zeroize()`, release `WARN` logs, and `dual_boot.cpp` `esp_image_verify()` (`F-08`–`F-13`, `F-18`, `F-25`).
  - Consolidate crash-safe `ps_fs`/`ps_json` and fix high/medium bugs in `pocketscribe_nav`, `inspector_ui`, `keymap`, `md_editor`, `sleep_stats`, `binder_ui`, `outliner_ui`, `frontmatter`, `ws_structure`, `projects` (`F-19`, `F-28`–`F-32`).

### `RD-026` — Sleep/Driver Concurrency, Modularization, Runtime Efficiency & History Cleanup
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.1` *(also advances `OKR-03.1`)*
- **Domain:** Firmware Stability & Architecture | **Priority:** Medium | **Value / Effort:** High / Large
- **Traceability:** `BL-041`, `BL-042`, `BL-043`
- **Problem:** Deep-sleep teardown runs inside the 3.5 KB `esp_timer` task with split LVGL locks and USB MSC FAT32 risk; cross-task races affect key-repeat, `wifi_state_cb`, BLE LEDs, and EPD SPI-DMA; `editor_ui.cpp` and `main.cpp` remain monolithic; and pre-public git history retains private repo names.
- **Outcome:** Sleep, USB MSC, Wi-Fi, BLE, and EPD DMA are race-free, `editor_ui.cpp` and `main.cpp` are cleanly modularized, hot non-typing paths are optimized, and git history is cleanly scrubbed via Option B1 (`git-filter-repo`) before going public.
- **Candidate Scope:**
  - Offload inactivity sleep & `ble_keyboard_forget_all()` from `esp_timer` with single-lock teardown and USB MSC guard; fix `s_repeat_*`, `wifi_state_cb` AB-BA deadlock, BLE `send_leds` UAF/RPA bonds/boot-ext, EPD SPI-DMA semaphore, `wifi_manager_disconnect` mutex, `fmt_task`/`git_sync_cb` `lv_async_call`, `editor_ui` safety/modal leaks, and `battery`/`lvgl_port`/`sd_card` hygiene (`F-20`–`F-24` + Med/Low).
  - Modularize `editor_ui.cpp` and `main.cpp` + `power_sleep.cpp`; apply PSRAM (`git_merge` + controller-specific EPD buffers), binary-search (`off_map_get` / `git_oidset_has`), single-stat/dirty `index.json`, and `QuickPinPicker`/`nav`/`sleep_stats` efficiency wins (`Section 5C/5D`).
  - Execute Option B1 (`git-filter-repo`) history scrub prior to public launch.

### `RD-017` — Offline Spelling Check & Gentle Typo Suggestions
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` *(Quality Guardrail: zero added keystroke latency on `editor.cpp`)*
- **Domain:** Pocket Writing UX | **Priority:** Medium | **Value / Effort:** High / Medium
- **Problem:** Writers drafting long chapters offline on the Xteink X4 have no quick way to catch or fix spelling mistakes without waiting until they sync back to desktop Obsidian. Traditional spellcheckers burn RAM and slow down typing if they run on every keypress.
- **Outcome:** Writers can optionally enable subtle offline US/UK English spellchecking and on-demand correction suggestions (`Ctrl+J`) during drafting while preserving PocketScribe's sub-100 ms keystroke-to-glass speed and 8 MB PSRAM headroom.
- **Candidate Solution / Hypothesis:** Embed a compact, pre-sorted English word list (`en_words.dat`, modeled on MicroSlate v3's flash-mapped binary-search dictionary) directly in flash (taking 0 bytes of PSRAM and fitting comfortably inside the 49%-free `6.25 MB` OTA slot), run checks strictly on deferred idle / word boundaries outside `editor.cpp`, and store user-approved custom words (character names, worldbuilding terms) on the SD card under `.pocketscribe/`.
- **Candidate Scope:**
  - Embedded read-only flash word list (US & UK English toggle, off by default in Settings).
  - Deferred idle word check with subtle visual indicator and `Ctrl+J` suggestion popup.
  - Per-project / global `.pocketscribe/` custom dictionary for proper nouns and fiction terminology.
  - Zero changes to `editor.cpp`'s keystroke insertion path; verified under host ASan/UBSan + WASM + ESP-IDF `xteink_x4_classic` (`< 6.25 MB`).

### `RD-018` — Zero-Friction GitHub QR Sign-In (OAuth Device Flow)
- **Parent Objective / Target KR:** `OKR-02` ➔ `OKR-02.1` *(Quality Guardrail: zero backend relay server required; full backward compatibility with existing `git.cfg` PAT files)*
- **Domain:** Obsidian Sync & Data | **Priority:** High | **Value / Effort:** High / Medium
- **Problem:** Setting up GitHub sync on PocketScribe currently requires non-technical writers to manually generate a fine-grained Personal Access Token (PAT) in GitHub settings and type or copy a `git.cfg` file onto the MicroSD card—creating steep onboarding friction.
- **Outcome:** Any writer can connect PocketScribe to their GitHub repository in under 60 seconds by scanning a QR code on their phone and selecting their repo directly on the X4 screen—no manual PATs or config file editing required.
- **Candidate Solution / Hypothesis:** Implement GitHub's native RFC 8628 OAuth Device Authorization Flow (`POST https://github.com/login/device/code`) directly on the ESP32-S3 by re-enabling LVGL's QR code widget (`CONFIG_LV_USE_QRCODE=y`, pruned in `RD-023`), polling for authorization, querying the user's repositories via GitHub's REST API, and persisting the selected project's sync credentials atomically.
- **Candidate Scope:**
  - On-device QR code + 8-character device code screen under `F1 -> Sync -> Connect to GitHub...`.
  - Native HTTPS device-code polling and repository picker list on the X4 (with optional `Word-Smith/` companion repo detection).
  - Seamless coexistence with manual `git.cfg` fine-grained PAT setups and zero third-party relay servers.

### `RD-019` — Extended Active Battery Life & Instant BLE Keyboard Wake
- **Parent Objective / Target KR:** `OKR-03` ➔ `OKR-03.1` *(also advances `OKR-01.1`; Quality Guardrail: zero regression in `≤ 100 ms` keystroke-to-glass latency or BLE keyboard reliability)*
- **Domain:** Hardware & Power | **Priority:** High | **Value / Effort:** High / Medium
- **Traceability:** `BL-024`, `BL-028`
- **Problem:** While PocketScribe's deep-sleep standby sips microamps, `sdkconfig.defaults` and `sdkconfig.defaults.xteink_x4_classic` currently leave ESP-IDF power management (`CONFIG_PM_ENABLE`, `CONFIG_FREERTOS_USE_TICKLESS_IDLE`, `CONFIG_BT_CTRL_MODEM_SLEEP`) off and run BLE TX power at default (`+3 dBm`), giving roughly 2×–3× fewer active writing hours per charge than MicroSlate v3 on the same X4 battery. Additionally, `ble_keyboard.cpp:475-494` runs a full blocking GATT service discovery handshake on every keyboard reconnect (~1–3 s delay before the first keystroke lands).
- **Outcome:** PocketScribe automatically takes millisecond CPU and BLE modem micro-naps between keystrokes, runs the BLE radio at low desk-range power by default, and lets bonded keyboards start typing immediately upon wake/encryption.
- **Candidate Solution / Hypothesis:** Enable ESP-IDF dynamic frequency scaling / tickless light sleep and BLE modem sleep on `esp32s3`, add a user-adjustable BLE TX power setting (`esp_ble_tx_power_set()`, defaulting to `-9 dBm`), and enable NVS GATT handle caching (`CONFIG_BT_GATTC_CACHE_NVS_FLASH` / cached handle routing) to eliminate reconnect discovery stalls.
- **Candidate Scope:**
  - `sdkconfig.defaults.xteink_x4_classic` power-management enablement (`CONFIG_PM_ENABLE`, `CONFIG_FREERTOS_USE_TICKLESS_IDLE`, `CONFIG_BT_CTRL_MODEM_SLEEP`) and SPI/EPD wake lock hygiene.
  - Configurable BLE TX power (`-9 dBm` default up to `+9 dBm`) in `Settings -> Connectivity -> Bluetooth` persisted in NVS.
  - Fast BLE wake-to-type via NVS-cached GATT handles so bonded keyboards deliver keystrokes immediately on reconnect without blocking on full discovery.
  - Bench verification on physical X4 v2 confirming stable BLE typing, zero `editor.cpp` changes, and preserved `≤ 100 ms` latency.

### `RD-020` — Cable-Free Wi-Fi Dual-Boot Reader Installer & Device Settings Backup
- **Parent Objective / Target KR:** `OKR-03` ➔ `OKR-03.1` *(Quality Guardrail: power-loss-safe flashing that can never brick PocketScribe's active slot or corrupt `otadata`)*
- **Domain:** Hardware & Dual-Boot | **Priority:** Medium | **Value / Effort:** Medium / Medium
- **Traceability:** `BL-025`
- **Problem:** Installing or updating a companion e-reader (`CrossPoint` or `CrossInk`) in PocketScribe's alternate `6.25 MB` OTA slot currently requires a computer, USB cable, `esptool.py` or Web Serial, and manual hex offsets. Furthermore, full firmware flashes or hardware swaps can wipe internal NVS flash, forcing users to re-enter Wi-Fi credentials, re-pair BLE keyboards, and reconfigure device preferences.
- **Outcome:** Writers can install, switch, or update unmodified `CrossPoint` or `CrossInk` directly from Settings over Wi-Fi in two taps—and device preferences, Wi-Fi networks, and paired keyboard metadata automatically survive flash wipes via SD-card backup/restore.
- **Candidate Solution / Hypothesis:** Reuse PocketScribe's existing Wi-Fi stack, `dual_boot.cpp` `BootRecord` switcher (which already boots stock unmodified images without custom `MSSWITCH` forks), and a minimal SHA-256-verified HTTPS streaming downloader (upstream `fw_update` was pruned in `RD-023`) to stream official CrossPoint/CrossInk release binaries into the inactive `6.25 MB` OTA slot (writing the first 4 KB header sector last for power-loss safety), and mirror NVS preferences/config into `.pocketscribe/device_backup.json` for silent auto-restore when NVS is empty.
- **Candidate Scope:**
  - `Settings -> System -> Companion E-Reader` UI listing official `CrossPoint` and `CrossInk` releases with installed version detection.
  - Power-loss-safe HTTPS download into the inactive OTA slot (optional SD cache + 4 KB header-last commit + magic validation) and one-click switching via `dual_boot.cpp`.
  - Automatic `.pocketscribe/device_backup.json` mirror & boot-time NVS recovery for device preferences, Wi-Fi config, and paired keyboard metadata.

### `RD-021` — Adaptive E-Ink Refresh Controls, Multi-Panel Tuning & Latency Profiler
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.1` *(Quality Guardrail: zero added overhead in release builds; `editor.cpp` keystroke path untouched)*
- **Domain:** E-Ink Performance | **Priority:** Medium | **Value / Effort:** Medium / Medium
- **Traceability:** `BL-026`, `BL-027`
- **Problem:** While PocketScribe is verified at `≤ 100 ms` on tuned `UC8279` X4 v2 hardware, writers currently lack an on-demand toggle between fast drafting and razor-sharp proofreading contrast (`Ctrl+E`), broader X4 owners face a hardware "panel lottery" (`SSD1677` / `UC8179` / untuned `UC8279` batches) without user-selectable Beta timing presets (`Fast 1/2/3`), and developers lack an automated on-device millisecond profiler to verify latency regressions across future releases.
- **Outcome:** Writers can toggle Clean vs. Fast E-Ink refresh on demand (`Ctrl+E`), owners of untuned X4 panel batches can self-tune `Fast 1/2/3` timing and refresh-aware cursor styles without flashing custom builds, and debug builds log exact key-to-ink millisecond breakdowns automatically.
- **Candidate Solution / Hypothesis:** Expose an explicit `Ctrl+E` Clean/Fast refresh mode switcher in `display_xteink_epd.cpp` (with `Fast 1/2/3` beta timing presets for untuned panels and optional solid-block vs. thin-bar cursor pairing), plus a compile-gated debug latency profiler (`key_latency.h` pattern) timestamping `BLE arrival → LVGL draw → SPI push → EPD BUSY`.
- **Candidate Scope:**
  - `Ctrl+E` Clean vs. Fast E-Ink refresh mode toggle (persisted in Settings/NVS) alongside existing `Ctrl+R` manual full clear.
  - X4 multi-panel Beta refresh presets (`Fast 1 / Fast 2 / Fast 3`) for untuned `SSD1677`/`UC8179`/`UC8279` batches and refresh-mode-aware cursor style switching.
  - Compile-gated debug-only key-to-ink latency profiler (`0` overhead in release builds) validating `≤ 100 ms` end-to-end latency.

### `RD-022` — Distraction-Free Drafting Modes (Typewriter & Pagination)
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` *(Quality Guardrail: `0` changes to `editor.cpp`'s gap buffer; zero added keystroke latency)*
- **Domain:** Pocket Writing UX | **Priority:** Low | **Value / Effort:** Medium / Small
- **Traceability:** `BL-023`
- **Problem:** PocketScribe currently offers Scroll (default) and Focus/Zen (`Ctrl+H`) modes. During rough first drafts, seeing previous paragraphs can invite premature self-editing, while scrolling long scenes line-by-line on E-Ink introduces repeated line-shift refreshes compared to clean page flips.
- **Outcome:** Writers can cycle smoothly between **Scroll**, **Typewriter** (single active line centered vertically on a clean page), and **Pagination** (full-page flips with zero per-line scroll shifts), selectable from the Editor Menu or shortcut and combinable with Focus Mode (`Ctrl+H`).
- **Candidate Solution / Hypothesis:** Implement Typewriter and Pagination viewport modes purely in the LVGL rendering/viewport layer (`editor_ui.cpp` / isolated viewport helper) with persisted preference in Settings and zero changes to `editor.cpp`.
- **Candidate Scope:**
  - **Typewriter mode:** centers the active typing line on a calm white canvas (hiding prior lines until exiting mode or moving cursor).
  - **Pagination mode:** advances/rewinds by clean full screenfuls with page indicators and zero per-line scroll refreshes.
  - Keyboard shortcut & `Ctrl+M` Editor Menu switching, fully compatible with Focus Mode (`Ctrl+H`) and verified on host/WASM/X4 hardware.

---

## 🔭 LATER (20–40% Certainty — Future)

*(Empty.)*

---

## 🟢 DONE (Shipped Capabilities)

### `RD-006` — User-Customizable Keyboard Shortcuts (`keymap.json`) *(`v0.16.0`–`v0.16.1`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` (Score: `1.00`)
- **Domain:** Pocket Writing UX | **Priority:** Low | **Release:** `v0.16.0`..`v0.16.1`
- **Shipped Capabilities (Production Bedrock):**
  - Added `keymap.h` / `keymap.cpp` action-dispatch table (`KeyCombo`, `KeyContext`, `KeyAction`, `KeymapTable`) with `.pocketscribe/keymap.json` atomic persistence, safe defaults, malformed-JSON fallback, reserved-key guards, and conflict detection (`US-060`).
  - Routed `Global`, `Editor`, `Nav`, and `Inspector` shortcuts across `editor_ui.cpp`, `pocketscribe_nav.cpp`, and `inspector_ui.cpp` through `keymap_global()` with `0` changes to `editor.cpp` (`US-061`).
  - Made Homescreen, Binder, Outliner, Inspector, and Editor footers/headers, `Ctrl+M` Menu labels, and `Help` text dynamic, and added `Settings -> Device -> Shortcuts...` live rebind/conflict/reset flow (`US-062`, `US-063`).
- **Delivered Stories:** `US-060`, `US-061`, `US-062`, `US-063`

### `RD-016` — Wrap-Around Cursor Navigation Across All Menus & Lists *(`v0.15.0`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` (Score: `1.00`)
- **Domain:** Pocket Writing UX | **Priority:** Low | **Release:** `v0.15.0`
- **Shipped Capabilities (Production Bedrock):**
  - Implemented wrap-around `Up`/`Down` cursor navigation across `HomeScreenModel` (`+ New project`), `BinderModel`, `OutlinerModel` (`+ New beat`), `FrontmatterInspectorModel`, `QuickPinPickerModel`, Move Picker, and all `F1` Menu, Settings, and Picker lists (`US-057`, `US-058`, `BL-022`), while preserving `PageUp`/`PageDown` clamping.
  - Cleaned up `PocketScribe > ...` headers, scaled up Homescreen/Binder/Outliner/Menu/Settings visuals, and added 6 distinct Lexend Deca editor sizes (`14/16/20/22/26/30 px`) mapped 1:1 to Settings font sizes (`US-059`).
- **Delivered Stories:** `US-057`, `US-058`, `US-059`
- **Resolved Backlog Items:** `BL-022`

### `RD-014` — Extended Sleep Stats & `Word-Smith/ws-history.md` Session Telemetry *(`v0.14.0`)*
- **Parent Objective / Target KR:** `OKR-03` ➔ `OKR-03.1` *(also advances `OKR-02.1`, Score: `1.00`)*
- **Domain:** Hardware & Telemetry | **Priority:** Medium | **Release:** `v0.14.0`
- **Shipped Capabilities (Production Bedrock):**
  - Added `sleep_stats_find_history_file()`, `ws-history.md` parser (`<!-- wordsmith:history:start/end -->` preserving `### By note` and outside text), civil-calendar consecutive-day streak calculation (with offline latest-active fallback), and atomic pre-sleep updates (`sleep_stats_commit_session()`) with graceful fallback when `Word-Smith/` is absent (`US-054`, `BL-014`).
  - Added `.pocketscribe/sleep_state.json` session delta tracking with Git-sync baseline reset (`refresh_project_index_after_sync()` in `pocketscribe_nav.cpp`), extended `sleep_stats_render()` (`Today`, `Session`, `Streak` + `file`/`files` wording), and verified zero `editor.cpp` changes across host ASan/UBSan (`phase4_test` 194, `phase5_test` 123, `phase3_test` 81, `phase2`), WASM, and ESP-IDF `xteink_x4_classic` (`US-055`, `US-056`).
- **Delivered Stories:** `US-054`, `US-055`, `US-056`
- **Resolved Backlog Items:** `BL-014`

### `RD-015` — Minimalist `F1` Menu Hierarchy, Non-Editor E-Ink Flicker Reduction & Web Server Removal *(`v0.13.0`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` *(also advances `OKR-01.1`, Score: `1.00`)*
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.13.0`
- **Shipped Capabilities (Production Bedrock):**
  - Reorganized `F1` Menu (`editor_ui.cpp`) to a minimal top level (`Settings...`, `Sync...`, `Storage...`, `Help (Ctrl+/)`, `Sleep now (Ctrl+P)`) with `Settings...` -> `Device...` / `Connectivity...` / `System...` (merged `Standby timeout`, `Factory reset`, `Version: v<ver>`), and per-project Git sync entries under `Sync...` (`US-049`, `US-051`, `BL-019`, `BL-021`).
  - Removed `Sync via browser...` (`MENU_ITEM_KERMIT`) and `Web file server...` (`MENU_ITEM_WIFI_FILE_SERVER`) from `F1` menus (`US-050`, `BL-020`).
  - Eliminated full-screen E-Ink flashes on Homescreen/Binder/Outliner/`F1` Menu/QuickPicker transitions via `UC8279` partial refreshes (`display_xteink_epd.cpp`, `pocketscribe_nav.cpp`, `editor_ui.cpp`, `inspector_ui.cpp`) (`US-052`, `BL-016`, `BL-017`).
  - Added black-on-white Sleep-style Version screen (`show_version_info()`) and upscaled `PS_MOTIF` / `ps_emblem_boot` by `75%` (`168×126`) across Sleep Stats and Version/Boot screens (`US-053`), verified on physical X4 v2 with zero `editor.cpp` changes.
- **Delivered Stories:** `US-049`, `US-050`, `US-051`, `US-052`, `US-053`
- **Resolved Backlog Items:** `BL-016`, `BL-017`, `BL-019`, `BL-020`, `BL-021`

### `RD-013` — Markdown Drafting Ergonomics (`PageUp`/`PageDown`, Auto-Bullets & Cross-Project Pinning) *(`v0.12.0`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` (Score: `1.00`)
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.12.0`
- **Shipped Capabilities (Production Bedrock):**
  - Added `PageUp`/`PageDown` (and `Ctrl+Up`/`Ctrl+Down`) page jumping across Homescreen, Binder, Outliner (`pocketscribe_nav.cpp`), and `Alt+P` QuickPicker (`inspector_ui.cpp`) (`US-044`, `BL-011`).
  - Implemented `md_enter(bool shift)` (`md_editor.cpp`) for automatic `- ` / `* ` / `+ ` bullet continuation and empty-bullet list exit (`US-045`, `BL-012`).
  - Switched `BinderModel` (`binder_ui.cpp`) and `OutlinerModel` (`outliner_ui.cpp`) to display `.md` filenames instead of YAML `title` keys (`US-046`, `BL-015`).
  - Extended `QuickPinPickerModel` and `resolve_pin_abs_path()` (`inspector_ui.cpp`) for cross-folder and cross-project note pinning (`@Project/path/file.md`) (`US-047`, `BL-013`).
  - Added onboard `[X] Del` file deletion with confirmation prompt and index cleanup (`binder_ui.cpp`, `outliner_ui.cpp`, `pocketscribe_nav.cpp`), plus `s_lbl_prompt_val` live prompt updates (`US-048`, `BL-018`), verified on physical X4 v2 with zero `editor.cpp` changes.
- **Delivered Stories:** `US-044`, `US-045`, `US-046`, `US-047`, `US-048`
- **Resolved Backlog Items:** `BL-011`, `BL-012`, `BL-013`, `BL-015`, `BL-018`

### `RD-012` — X4 Bezel Margins, Lexend Deca 14pt Typography & E-Ink Flicker Reduction *(`v0.11.0`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.1` *(also advances `OKR-01.2`, Score: `1.00`)*
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.11.0`
- **Shipped Capabilities (Production Bedrock):**
  - Added `DEFAULT_MARGIN_V = 12` (`s_top`, `s_bottom`) on `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC` (`display_margins.cpp`) so the Prose Editor clears the physical X4 top bezel (`US-040`, `BL-007`).
  - Removed the legacy `24 px` right-hand button rail from `paint_inspector_panel()` (`inspector_ui.cpp`) so the secondary pane uses full width (`US-041`, `BL-008`).
  - Added `try_fast_prompt_update()` (`pocketscribe_nav.cpp`) and state caching in `paint_inspector_panel()` (`inspector_ui.cpp`) to eliminate full-screen E-Ink flashes during tag edits and 2-pane drafting (`US-042`, `BL-009`).
  - Generated 4-bit anti-aliased LVGL Lexend Deca fonts (`ps_font_lexend_16`, `ps_font_lexend_20`, `ps_font_lexend_22`) and wired them into `body_font()` (`editor_ui.cpp`), verified with zero `editor.cpp` changes (`US-043`, `BL-010`).
- **Delivered Stories:** `US-040`, `US-041`, `US-042`, `US-043`
- **Resolved Backlog Items:** `BL-007`, `BL-008`, `BL-009`, `BL-010`

### `RD-011` — Optional Sibling `Word-Smith/` Companion Git Sync & PocketScribe Branding *(`v0.10.0`)*
- **Parent Objective / Target KR:** `OKR-02` ➔ `OKR-02.1` (Score: `1.00`)
- **Domain:** Obsidian Sync & Data | **Priority:** High | **Release:** `v0.10.0`
- **Shipped Capabilities (Production Bedrock):**
  - Added conditional sibling `/sdcard/Word-Smith/` companion sync (`editor_ui.cpp`) gated strictly on `git_sync_is_configured(<sd_root>/Word-Smith)`, keeping non-Word-Smith projects 100% pure `.md` while automatically syncing `ws-structure.md`, `ws-history.md`, and `ws-settings.md` alongside `Sample Novel` / `My Drafts` and refreshing the active project's Outliner/Binder/Inspector (`US-038`).
  - Updated Git commit author/messages (`git_sync.cpp`), firmware update UI (`editor_ui.cpp`), and Wi-Fi File Server AP/UI/mDNS (`wifi_file_server.*`) from `Draftling` to `PocketScribe`, verified with zero changes to `editor.cpp`, `git_sync` host tests, `phase5_test` (`123 checks`), LVGL 9.6 WASM, and ESP-IDF `xteink_x4_classic` on physical hardware (`US-039`).
- **Delivered Stories:** `US-038`, `US-039`

### `RD-009` — Custom PocketScribe Boot Loading Screen, Brand Identity & Rolodex UI *(`v0.9.0`–`v0.9.5`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` (Score: `1.00`)
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.9.0` (`8ac9d32`) .. `v0.9.5` (`4dd2d6e`)
- **Shipped Capabilities (Production Bedrock):**
  - Built the shared `96×72` 1-bit sculpted keycap (`¶`) + ruled folded page motif and `392×47` smooth Montserrat wordmark (`ps_motif_data.h`, `ps_icons.h`, `ps_icons.c`), wired into both the cold-boot splash (`s_scr_ble_prompt`, `1500 ms` timer in `editor_ui.cpp` / `main.cpp`) and Sleep Stats (`sleep_stats.cpp`) with self-contained Montserrat `16 / 22 / 32` glyph tables (`ps_sleep_font.h`) (`US-035`, `US-036`).
  - Unified UI typography onto `Montserrat 16 / 22` (`sdkconfig.defaults`, `lv_conf.h`), redesigned Homescreen, Outliner, and `F1` Menu/Settings with Rolodex selection (`2 px` box + `6 px` left accent bar, zero horizontal dividers), page-chunked pagination, full-width layout (reclaiming `28 px` touch rail), `"PocketScribe > Projects (N)"` header, and FATFS atomic overwrite fixes (`project_config.cpp`, `ws_structure.cpp`, `outliner_ui.cpp`, `inspector_ui.cpp`), verified on physical X4 v2 with zero changes to `editor.cpp` (`US-037`).
- **Delivered Stories:** `US-035`, `US-036`, `US-037`

### `RD-010` — X4-Native Typography, 1-Bit Iconography, Card Hierarchy & Editor Feel (`Option A`) *(`v0.8.0`–`v0.8.4`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` (Score: `1.00`)
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.8.0` (`5f7f5f6`) .. `v0.8.4` (`03f8c2d`)
- **Shipped Capabilities (Production Bedrock):**
  - Upgraded Homescreen, Binder, Outliner (`pocketscribe_nav.cpp`), and `F1` Menu/Settings/Help (`editor_ui.cpp`) to crisp 1-bit `19 px` (`hires_11`) titles and `16 px` (`hires_9` with `DRAFTLING_HIRES_SLOT_9` / `FONT_9` fallback) metadata while keeping `LV_SYMBOL_*` on `LV_FONT_DEFAULT` in the X4 rail (`US-031`).
  - Added 8 `16×16` `LV_COLOR_FORMAT_I1` 1-bit icons (`ps_icons.h`, `ps_icons.c`: project, closed/open folder, scene, sync on/off, battery, BLE keyboard) wired into Homescreen, Binder, Outliner, and header status indicators (`US-032`).
  - Increased card/row geometry (`60 px` cards, `38 px` `+ New` rows, `32 px` Binder/Move rows, `34 px` header, `28 px` footer, `2 px` borders, `6 px` selection bars) while preserving zero-flash `try_fast_selection_update()` (`US-033`).
  - Implemented Option A editor polish (`US-034`): Focus Mode (`Ctrl+H` hiding/restoring chrome bars, `Ctrl+Shift+H` Find & Replace), crisper default editor font (`s_font_size = 14`), `LVGL_TASK_MIN_DELAY_MS = 5` on `CONFIG_DRAFTLING_MODEL_XTEINK_X4_CLASSIC` (`lvgl_port.cpp`), `v<version>` headers, direct X4 Homescreen cold boot, `Word-Smith/` directory resolution & hiding (`BL-005`, `BL-006`), and `Power` `2 s` hold sleep + `Up` `2 s` hold forget keyboards (`v0.8.4`), verified on physical X4 v2 with zero changes to `editor.cpp`.
- **Delivered Stories:** `US-031`, `US-032`, `US-033`, `US-034`
- **Resolved Backlog Items:** `BL-005`, `BL-006`

### `RD-007` — Physical Xteink X4 v2 Hardware Bring-Up, Latency Bench & Dual-Boot Verification *(`v0.7.0`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.1` *(also completes `OKR-03.1`, Score: `1.00`)*
- **Domain:** Hardware & Firmware | **Priority:** Critical | **Release:** `v0.7.0`
- **Shipped Capabilities (Production Bedrock):**
  - Renamed ESP-IDF project to `pocketscribe` (`firmware/CMakeLists.txt`), fixed ESP32-S3 format/guard warnings (`editor_ui.cpp`, `project_config.cpp`, `pocketscribe_nav.cpp`), and verified `pocketscribe.bin` (`0x3347c0` bytes, `49%` free under `6.25 MB` OTA slot budget) (`US-027`).
  - Flashed `ota_0` on physical Xteink X4 v2 (`ESP32-S3 rev v0.2`, `8 MB` Octal PSRAM, `16 MB` flash) alongside `CrossPoint` (`ota_1`) and verified bidirectional `BootRecord` `otadata` slot switching (`US-028`).
  - Upgraded `uc8279_display_fast()` (`display_xteink_epd.cpp`) with dirty-box `0x90` `PARTIAL_WINDOW`, `600 ms` idle `Settle` pass, `1500 ms` `POWER_OFF`, and `20 MHz` SPI (`US-029`).
  - Eliminated full-screen black flash on Homescreen/Binder/Outliner `Up`/`Down` (`try_fast_selection_update()`), routed transient status messages to the modal footer (`pocketscribe_modal_set_status()`), hardened pre-sleep LVGL locking + modal lifecycle, and verified `CW2017`, `1-bit SDMMC`, `7` RTC buttons, `BLE` keyboard, `USB MSC`, live Wi-Fi GitHub sync (`owner/sample-novel`), and `Sleep Stats` + `GPIO3` wake on physical hardware (`US-030`).
- **Delivered Stories:** `US-027`, `US-028`, `US-029`, `US-030`

### `RD-008` — Live GitHub + Obsidian Word-Smith Two-Way Vault Sync *(`v0.6.0`)*
- **Parent Objective / Target KR:** `OKR-02` ➔ `OKR-02.1` (Score: `1.00`)
- **Domain:** Obsidian Sync & Data | **Priority:** High | **Release:** `v0.6.0`
- **Shipped Capabilities (Production Bedrock):**
  - Validated live two-way sync against private GitHub repo `owner/sample-novel` via fine-grained PAT (`x-access-token`) in the LVGL 9.6 Web Simulator (`Git: Sync complete (committed, rebased, 2 file(s) updated, pushed)`), with HTTP `401`/`403`/`404` status mapping in `git_net.c` / `git_sync.cpp`, `NULL` push-report guard, and leading-whitespace/comment/quote handling in `git.cfg` (`US-023`).
  - Verified lossless nested-folder + spaces-in-filenames + `---` YAML frontmatter + `ws-structure.md` round-trip and `.pocketscribe/` exclusion in `git_sync` host ASan/UBSan tests (`US-024`).
  - Implemented post-sync `.pocketscribe/index.json` cache refresh and safe Homescreen/Binder/Outliner/Linked-Inspector reload (`NavController::on_project_synced()`, `pocketscribe_modal_on_project_synced()`) preserving `from_homescreen_`, active drafts, and dirty Outliner state (`US-025`).
  - Enforced selective `sync_enabled` in `sync_project()`, added `HomeProjectRow::git_configured` (`[SYNC: --]` when `git.cfg` is absent), and fixed `context_project()` (`pocketscribe_modal_get_project()`) so `F1` Menu / `Ctrl+G` target the selected Homescreen/Binder/Outliner project (`US-026`), with zero changes to `editor.cpp`, 9/9 ASan/UBSan suites passing (`phase5_test` 117 checks), and clean WASM build (`9204090241bf`).
- **Delivered Stories:** `US-023`, `US-024`, `US-025`, `US-026`

### `RD-005` — X4-Native E-Ink Homescreen, Card UI & Guided User Flows *(Phase 5 — `v0.5.0`–`v0.5.9`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` (Score: `1.00`)
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.5.0` (`18923d8`) .. `v0.5.9` (`74092dc`)
- **Shipped Capabilities (Production Bedrock):**
  - Default cold-boot routing to PocketScribe's Project Homescreen (`pocketscribe_nav.cpp` / `editor_ui.cpp`), `Enter` on project -> Folder Binder, one-level-up `Esc` (`Editor -> Binder -> Homescreen`), and wake-from-sleep direct Editor resume (`US-017`).
  - Tight `0 px` vertical-gap XType-inspired 1-bit cards with `5 px` solid black left selection bars, `+ New project` / `+ New scene` action rows, and distinct 1-line Binder tree (`22 px`) vs. 2-line Outliner story cards (`46 px`) with `Tab` header cues (`US-018`, `US-019`).
  - Binder in-place file (`N`), folder (`F`), and destination-picker move (`M`) actions with path-traversal protection and atomic `.pocketscribe/index.json` key migration (`US-021`, `US-022`).
  - Right-hand clickable X4 button rail (`▲ ▼ ✓ ↩`), unified 1-bit card styling across `F1` Menu & Settings (`LV_FONT_DEFAULT`, `Quit PocketScribe`, GitHub `git.cfg` setup prompt), streamlined Action -> Key Help page, and letter/`Cmd`/`Ctrl` shortcuts (`US-020`), with zero changes to `editor.cpp`, `phase5_test` (`77` checks `PASS`), and `origin/main` pushed.
- **Delivered Stories:** `US-017`, `US-018`, `US-019`, `US-020`, `US-021`, `US-022`

### `RD-004` — Xteink X4 v2 Hardware Bring-Up, CrossPoint Dual-Boot & Sleep Stats Screen *(Phase 4 — `v0.4.0`)*
- **Parent Objective / Target KR:** `OKR-03` ➔ `OKR-03.1` *(also advances `OKR-01.1`)*
- **Domain:** Hardware & Firmware | **Priority:** Critical | **Release:** `v0.4.0` (`3108f7b`)
- **Shipped Capabilities (Production Bedrock):**
  - Verified `boards/xteink_x4_classic.h` against XType `[env:x4c]` / FreeInk SDK pin assignments with `SSD1677`/`UC8179` Quick LUTs enabled by default and `CONFIG_DRAFTLING_XTEINK_SPI_CLOCK_MHZ` (`5..20` MHz, default `5`) in `Kconfig.projbuild` and `display_xteink_epd.cpp` (`US-013`).
  - Resolved `BL-004`: aligned `partitions_xteink_x4_classic.csv` and added `partitions_dual.csv` to CrossPoint/XType's exact 16 MB dual-boot layout (`nvs` @ `0x9000/0x5000`, `otadata` @ `0xE000/0x2000`, 6.25 MB `ota_0`/`ota_1` @ `0x10000`/`0x650000`, `spiffs` @ `0xC90000`, `coredump` @ `0xFF0000`) and implemented direct `BootRecord` `otadata` slot switching (`dual_boot.cpp`) in `F1 -> System & Storage` (`US-014`).
  - Replaced `pre_sleep_autosave()` blank white wipe (`main.cpp`) with the isolated, rotation- and margin-aware white-background Sleep Stats Screen (`sleep_stats.cpp`) pulling project words, target progress, scene status counts, active scene, and battery percentage from `.pocketscribe/index.json` (`US-015`).
  - Documented ESP-IDF build, `idf.py size`, SPI benchmark, and dual-boot `esptool.py` flash commands in `docs/xteink-x4-v2-bringup.md`, with zero changes to `editor.cpp`, 8/8 ASan/UBSan host test suites passing (`phase4` 151/151 checks), clean LVGL 9.6 WebAssembly build, and independent adversarial audit `PASS` (`US-016`).
- **Delivered Stories:** `US-013`, `US-014`, `US-015`, `US-016`
- **Resolved Backlog Items:** `BL-004`

### `RD-003` — Split-Pane Frontmatter Inspector & Pinned Research Reference *(Phase 3 — `v0.3.0`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` (Score: `1.00`)
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.3.0` (`6e28f71`)
- **Shipped Capabilities (Production Bedrock):**
  - Linked Frontmatter Inspector mode (`inspector_ui.cpp`) defaulting in `s_panes[1]`, auto-following Pane 0's active scene YAML properties and Word-Smith flag/target metadata with inline editing (`Enter`/`E`), flag cycling (`S`), strict `---` atomic write-back, and incremental `.pocketscribe/index.json` updates (`US-009`).
  - Keyboard-only `Alt+P` fuzzy quick picker with recents-first ranking to pin any project `.md` reference into `s_panes[1]` via `EDITOR_MAX_DOCS=2`, `Ctrl+Tab` pane switching, and unpinning via `[Inspector: Active Scene]` (`US-010`).
  - Per-project atomic persistence of `split_ratio` (`50/50`, `2/3`, `1/3`) and `last_pinned_file` in `.pocketscribe/config.json` via `project_config.cpp` with safe missing/traversal path fallback (`US-011`).
  - Isolated `inspector_ui` module with minimal hooks in `editor_ui.cpp`, zero changes to `editor.cpp` (0 ms added typing latency), 7/7 ASan/UBSan host test suites passing, clean LVGL 9.6 WebAssembly build, and independent adversarial audit `PASS` (`US-012`).
- **Delivered Stories:** `US-009`, `US-010`, `US-011`, `US-012`

### `RD-002` — Minimalist Project Homescreen, Folder Binder & Scene Outliner *(Phase 2 — `v0.2.0` / `v0.2.1`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2`
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.2.0` (`e62ce3c`), `v0.2.1` (`c0ae661`)
- **Shipped Capabilities (Production Bedrock):**
  - Minimalist Project Homescreen (`Alt+H`) & atomic `.pocketscribe/config.json` selective sync toggle (`project_config.cpp`) with nested path support in `projects.cpp` (`US-005`).
  - Modal Folder/File Binder (`Alt+B`, `binder_ui.cpp`) mirroring arbitrary-depth folders in `ws-structure.md` order with rolled-up folder word counts (`US-006`).
  - Scene Outliner (`Alt+O`, `outliner_ui.cpp`) with Word-Smith order, synopses, flags, `words/target` progress, `Alt+Up`/`Alt+Down` atomic reordering, and inline `E`/`S` editing (`US-007`).
  - Instant `Tab` / `Alt+B` / `Alt+O` modal navigation (`pocketscribe_nav.cpp`) with LVGL 9.6 WebAssembly simulator verification across `800×480` & `480×800` and zero keystroke-path overhead (`US-008`).
- **Delivered Stories:** `US-005`, `US-006`, `US-007`, `US-008`

### `RD-001` — Seamless Obsidian Word-Smith Data Model & Nested Git Sync *(Phase 1 — `v0.1.0`)*
- **Parent Objective / Target KR:** `OKR-02` ➔ `OKR-02.1` (Score: `1.00`)
- **Domain:** Obsidian Sync & Data | **Priority:** Critical | **Release:** `v0.1.0` (`7d0b688`)
- **Shipped Capabilities (Production Bedrock):**
  - Markdown-only Draftling firmware base with `.fountain`, `.txt`, and EPUB reader removed (`US-001`).
  - Word-Smith-safe YAML frontmatter parser/writer (`frontmatter.cpp`) with strict `---` fences and prose-offset hiding (`US-002`, `BL-002`).
  - Word-Smith `ws-structure.md` parser/atomic writer and `.pocketscribe/index.json` incremental cache (`ws_structure.cpp`), verified against the real `Sample Novel` fixture (`US-003`, `BL-003`).
  - Recursive nested-folder Git sync & 3-way merge (`git_sync.cpp`, `git_merge.c`) with `.pocketscribe/` exclusion (`US-004`, `BL-001`).
- **Delivered Stories:** `US-001`, `US-002`, `US-003`, `US-004`
- **Resolved Backlog Items:** `BL-001`, `BL-002`, `BL-003`
