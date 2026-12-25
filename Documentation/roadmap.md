# 🗺️ PocketScribe — Now-Next-Later Outcome Roadmap

> Governed by Janna Bastow's **Granularity Funnel**: detailed User Stories (`US-XXX`) exist strictly in **🔥 NOW**; **⚡ NEXT** holds candidate `Scope`; **🔭 LATER** holds strategic `Themes`.

---

## 🔥 NOW (100% Certainty — Active Cycle)

### `RD-028` — Hardware Buttons, Wake-to-Note, Pane Shortcuts & Daily-Driver UX Polish
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` *(also advances `OKR-01.1` & `OKR-03.1`; Quality Guardrail: `0` changes to `editor.cpp`, `≤ 100 ms` keystroke-to-glass latency, and clean host/WASM/Linux/ESP-IDF builds)*
- **Domain:** Hardware & Pocket Writing UX | **Priority:** High | **Value / Effort:** High / Medium
- **Traceability:** `BL-046`, `BL-047`, `BL-048`, `BL-049`, `BL-050`, `BL-051`, `BL-052`, `BL-054`
- **Problem:** Physical X4 buttons are unresponsive/dropped (`BL-051`), 2-pane viewer shortcuts appear broken (`BL-050`), `Ctrl+H` Focus Mode hides both pane filenames (`BL-047`), scrolling past the bottom fold jumps a full page (`BL-046`), waking from sleep or creating a new note lands on file lists instead of the note (`BL-049`, `BL-052`), files don't sort by last-modified first (`BL-054`), and `Switch to CrossPoint` is buried in a submenu (`BL-048`).
- **Outcome:** Hardware buttons and 2-pane shortcuts work reliably, Focus Mode keeps both pane titles visible in split view, scroll-mode fold navigation scrolls smoothly, waking from sleep or creating a note opens straight into the editor, recent notes appear at the top, and switching to CrossPoint is one tap from the top `F1` menu.
- **Candidate Solution / Hypothesis:** Tune/fix X4 button polling & light-sleep interaction in `main.cpp`, audit and repair split-pane shortcut dispatch and `Ctrl+H` per-pane headers, adjust Scroll-mode fold stepping in the LVGL viewport, persist last-open doc across deep sleep, open new notes immediately, default-sort by `mtime` descending, and promote `MENU_ITEM_DUAL_BOOT_SWITCH` to top-level `F1`.
- **Scope (`US-090`–`US-094`):**
  - `US-090`: Diagnose & fix Xteink X4 physical hardware button responsiveness (`BL-051`)
  - `US-091`: Audit & fix 2-pane/reference shortcuts & keep both pane titles visible in `Ctrl+H` Focus Mode (`BL-050`, `BL-047`)
  - `US-092`: Smooth fold-scrolling in editor Scroll mode (`BL-046`)
  - `US-093`: Wake from deep sleep to last viewed document & open newly created notes directly (`BL-049`, `BL-052`)
  - `US-094`: Default last-modified file sorting & top-level `F1` "Switch to CrossPoint" (`BL-054`, `BL-048`)

### `RD-027` — Git Tagging, Prebuilt GitHub Releases & Automated Firmware CI
- **Parent Objective / Target KR:** `OKR-04` ➔ `OKR-04.1` *(Quality Guardrail: published binaries remain under the `6.25 MB` `ota_0`/`ota_1` budget with matching SHA-256 checksums and zero secrets in CI)*
- **Domain:** Release Engineering | **Priority:** High | **Value / Effort:** High / Small
- **Problem:** PocketScribe has no `v*` git tags or GitHub Releases yet, so writers who want to try it on an Xteink X4 v2 must install ESP-IDF v6.1+, clone the repository, and compile `pocketscribe.bin` locally. Meanwhile, `.github/workflows/ci.yml` only runs 2 of the 9 host test suites.
- **Outcome:** Users can download verified, ready-to-flash `pocketscribe.bin` binaries directly from a permanent GitHub Release URL or flash straight from Chrome/Edge over USB-C in ~30 seconds with zero installs — while every PR runs the full host ASan/UBSan test suite.
- **Candidate Solution / Hypothesis:** Add a tag-triggered `.github/workflows/release.yml` building `xteink_x4_classic` app-only + merged full-flash `.bin` + `SHA256SUMS.txt`, expand `ci.yml` to all host test runners, publish an ESP Web Tools GitHub Pages flasher, and document tagging & install flows.
- **Scope (`US-095`–`US-098`):**
  - `US-095`: Tag-triggered ESP-IDF firmware release workflow (`.github/workflows/release.yml`)
  - `US-096`: Expand `.github/workflows/ci.yml` to run all host ASan/UBSan test suites
  - `US-097`: Zero-install ESP Web Tools browser flasher on GitHub Pages
  - `US-098`: Document `v*` tagging, SHA-256 verification, dual-boot vs. full-flash installs, and browser flasher

---

## ⚡ NEXT (60–80% Certainty — Upcoming Cycles)

### `RD-020` — Cable-Free Wi-Fi Dual-Boot Reader Installer & Device Settings Backup
- **Parent Objective / Target KR:** `OKR-03` ➔ `OKR-03.1` *(Quality Guardrail: power-loss-safe flashing that can never brick PocketScribe's active slot or corrupt `otadata`)*
- **Domain:** Hardware & Dual-Boot | **Priority:** Medium | **Value / Effort:** Medium / Medium
- **Traceability:** `BL-025`
- **Problem:** Installing or updating `CrossPoint` / `CrossInk` in the alternate `6.25 MB` OTA slot requires a computer, USB cable, and manual offsets, and full flash wipes erase internal NVS preferences, Wi-Fi config, and paired keyboard metadata.
- **Outcome:** Writers install or update unmodified companion e-readers directly over Wi-Fi in two taps, and device settings survive full flash wipes via automatic SD-card backup/restore.
- **Candidate Solution / Hypothesis:** Pair a minimal SHA-256-verified HTTPS streaming installer (header-last commit) with `RD-025`'s hardened `dual_boot.cpp` and `ps_fs`/`ps_json` SD backup mirror.
- **Scope:**
  - SHA-256-verified HTTPS streaming OTA installer targeting the inactive `6.25 MB` slot with header-last commit (`dual_boot.cpp`)
  - Two-tap in-app UI to install or update companion e-readers (`CrossPoint` / `CrossInk`) without a USB cable
  - Automatic non-sensitive NVS / device-preference / Wi-Fi & paired-keyboard metadata backup to `.pocketscribe/device_backup.json` (`BL-025`) with auto-restore on empty NVS boot
  - Host unit tests for backup JSON schema, atomic write, and power-loss-safe manifest validation

### `RD-021` — Adaptive E-Ink Refresh Controls, Multi-Panel Tuning & Latency Profiler
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.1` *(Quality Guardrail: zero added overhead in release builds; `editor.cpp` keystroke path untouched)*
- **Domain:** E-Ink Performance | **Priority:** Medium | **Value / Effort:** Medium / Medium
- **Traceability:** `BL-026`, `BL-027`, `BL-058`
- **Problem:** Writers lack an on-demand Clean vs. Fast E-Ink toggle (`Ctrl+E`) for proofreading contrast, broader X4 owners face an untuned panel lottery (`SSD1677`/`UC8179`/`UC8279`), the right vertical strip of the screen exhibits ghosting especially when the right pane is active (`BL-058`), and developers lack an automated on-device millisecond latency profiler.
- **Outcome:** Writers toggle Clean vs. Fast refresh on demand, right-edge vertical ghosting is eliminated during split-pane drafting, untuned X4 batches self-tune via Beta timing presets without custom firmware builds, and debug builds log exact key-to-ink latency breakdowns.
- **Candidate Solution / Hypothesis:** Expose Clean/Fast refresh mode switching, Beta panel timing presets (`Fast 1/2/3`), diagnose/fix right-edge partial-window/settle ghosting inside the display/pane refresh path, and add a compile-gated debug latency profiler inside the display driver.
- **Scope:**
  - Explicit `Ctrl+E` Clean vs. Fast E-Ink refresh mode toggle (`BL-027`) with status feedback and NVS persistence
  - Diagnose and fix right-edge vertical E-Ink ghosting bug especially visible when the right pane is active (`BL-058`)
  - Beta panel timing presets (`Fast 1/2/3`) for `SSD1677` / `UC8179` / `UC8279` panels in `display_xteink_epd.cpp`
  - Compile-gated debug key-to-ink latency profiler (`BL-026`) logging `BLE arrival -> draw -> SPI push -> EPD BUSY` with zero release-build overhead
  - Keymap entry for `Ctrl+E` with `0` changes to `editor.cpp`

### `RD-017` — Offline Spelling Check & Gentle Typo Suggestions
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` *(Quality Guardrail: zero added keystroke latency on `editor.cpp`; if porting code or bundling a word list such as `en_words.dat` from MicroSlate or another upstream source, verify license compatibility first and add attribution to `THIRD_PARTY_LICENSES.md`)*
- **Domain:** Pocket Writing UX | **Priority:** Medium | **Value / Effort:** High / Medium
- **Problem:** Writers drafting long chapters offline on the Xteink X4 have no quick way to catch or fix typos without waiting until they sync back to desktop Obsidian, while naive spellcheckers burn PSRAM and slow down typing.
- **Outcome:** Writers can optionally enable subtle offline US/UK English spellchecking and on-demand correction suggestions (`Ctrl+J`) while preserving `≤ 100 ms` typing speed and PSRAM headroom.
- **Candidate Solution / Hypothesis:** Embed a compact flash-mapped sorted English word list (`0` bytes PSRAM, fitting cleanly inside the `52%`-free `6.25 MB` OTA slot), evaluate strictly on deferred idle outside `editor.cpp`, and store custom fiction words under `.pocketscribe/`.
- **Scope:**
  - License-verified compact flash-mapped sorted English word list (US/UK, `0` bytes PSRAM) with `THIRD_PARTY_LICENSES.md` attribution
  - Deferred idle word-checking engine running strictly outside `editor.cpp` to preserve `≤ 100 ms` latency
  - On-demand correction suggestion overlay (`Ctrl+J`) with keyboard selection and atomic in-place replacement
  - Per-project custom fiction & worldbuilding glossary stored under `.pocketscribe/`

### `RD-029` — Markdown Lists, Indentation & To-Do Checklists
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` *(Quality Guardrail: `0` changes to `editor.cpp`; zero added keystroke latency)*
- **Domain:** Pocket Writing UX | **Priority:** Medium | **Value / Effort:** Medium / Small
- **Traceability:** `BL-045`, `BL-053`
- **Problem:** Writers can auto-continue Markdown bullets on `Enter` (`BL-012`), but cannot `Tab`/`Shift+Tab` to indent/outdent nested list items or create and toggle Markdown to-do checkboxes (`- [ ]` / `- [x]`).
- **Outcome:** Writers can indent/outdent Markdown bullets smoothly with `Tab`/`Shift+Tab` and draft/toggle `- [ ]` to-do checklists on-device.
- **Candidate Solution / Hypothesis:** Extend `md_editor.cpp` and `editor_ui.cpp` list handling to support nested `Tab`/`Shift+Tab` indentation and `- [ ] ` / `- [x] ` continuation + toggle shortcut.
- **Scope:**
  - Nested Markdown bullet `Tab` / `Shift+Tab` indent and outdent handling in `md_editor.cpp` (`BL-045`)
  - Task-list continuation (`- [ ] ` / `- [x] `) on `Enter` in `md_editor.cpp` (`BL-053`)
  - On-device keyboard shortcut to toggle checkbox state (`[ ]` ↔ `[x]`) on the current line
  - Host unit tests covering nested bullets, indentation bounds, and checklist toggling with `0` changes to `editor.cpp`

---

## 🔭 LATER (20–40% Certainty — Future)

> Ordered by promotion priority. Per the Granularity Funnel, `LATER` cards carry strategic **`Themes`** only (no granular scope lists or user stories).

### `RD-022` — Distraction-Free Drafting Modes (Typewriter & Pagination)
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` *(Quality Guardrail: `0` changes to `editor.cpp`'s gap buffer; zero added keystroke latency)*
- **Domain:** Pocket Writing UX | **Priority:** Low | **Value / Effort:** Medium / Small
- **Traceability:** `BL-023`
- **Problem:** During rough first drafts, seeing previous paragraphs invites premature self-editing, while line-by-line scrolling on E-Ink introduces repeated line-shift refreshes compared to clean page flips.
- **Outcome:** Writers can cycle smoothly between Scroll, Typewriter (centered active line), and Pagination (clean full-page flips) alongside Focus Mode (`Ctrl+H`).
- **Candidate Solution / Hypothesis:** Implement Typewriter and Pagination strictly in the modularized LVGL viewport layer (after `RD-026`) with zero changes to `editor.cpp`.
- **Themes:** Centered Typewriter Flow · E-Ink Full-Page Flip Pagination · Composable Focus Mode (`Ctrl+H`)

### `RD-030` — Cross-Folder & Cross-Repo Note Moving
- **Parent Objective / Target KR:** `OKR-02` ➔ `OKR-02.1` *(Quality Guardrail: atomic file move + `ws-structure.md` and `.pocketscribe/index.json` consistency across source and target repositories)*
- **Domain:** Obsidian Sync & Data | **Priority:** Low | **Value / Effort:** Medium / Medium
- **Traceability:** `BL-055`
- **Problem:** Writers can move notes within a single project, but cannot move a note from one folder/project (and its associated Git repository) to another on-device.
- **Outcome:** Writers can move notes cleanly across folders and projects/Git repos on-device without orphaned `ws-structure.md` entries or broken sync state.
- **Candidate Solution / Hypothesis:** Extend the Move Picker and `ps_fs` atomic move helpers to support cross-project targets, updating source/destination `ws-structure.md` and `.pocketscribe/index.json` cleanly.
- **Themes:** Cross-Folder Note Move · Cross-Repo Move & Git Cleanup · Atomic `ws-structure.md` Sync

### `RD-031` — Linked Document Outline & Binder Sort Controls
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` *(Quality Guardrail: `0` changes to `editor.cpp`; zero added keystroke latency on the typing path)*
- **Domain:** Pocket Writing UX | **Priority:** Low | **Value / Effort:** Medium / Small
- **Traceability:** `BL-056`, `BL-057`
- **Problem:** Writers viewing the unpinned right-hand Linked Frontmatter Inspector only see YAML properties without a structural outline of the active left-pane file (`BL-057`), and cannot toggle Binder/file sorting between alphabetical and last-opened order (`BL-056`).
- **Outcome:** Writers can scan a file's Markdown heading outline alongside its frontmatter in the right pane and switch file lists between alphabetical and last-opened sorting on demand.
- **Candidate Solution / Hypothesis:** Extend `inspector_ui.cpp` to parse and render Markdown headings alongside frontmatter in unpinned Linked Inspector mode, and add a persisted sort-mode toggle (alphabetical vs. last-opened) in `binder_ui.cpp`.
- **Themes:** Right-Pane Markdown Heading Outline · Combined Frontmatter + Outline Inspector · User-Selectable Binder Sort Mode

---

## 🟢 DONE (Shipped Capabilities)

### `RD-018` — Zero-Friction GitHub QR Sign-In (OAuth Device Flow) *(`v0.22.0`)*
- **Parent Objective / Target KR:** `OKR-04` ➔ `OKR-04.3` *(also advances `OKR-02.1`, Score: `1.00`)*
- **Domain:** Obsidian Sync & Data | **Priority:** High | **Commits:** `5fb4afc`..`1d8147d` | **Release:** `v0.22.0`
- **Shipped Capabilities (Production Bedrock):**
  - Implemented native RFC 8628 GitHub OAuth Device Flow (`POST /login/device/code`, `POST /login/oauth/access_token`, `GET /user`) in `github_oauth.{h,cpp}` with `CONFIG_POCKETSCRIBE_GITHUB_OAUTH_CLIENT_ID="Ov23liveSPUcmKB6mRk3"` (zero `client_secret`, zero relay server), bounded JSON parsing, `mbedtls_platform_zeroize()` secret cleanup, and atomic `sd_card_write_file()` `git.cfg` writer preserving manual PAT compatibility (`US-087`, `5fb4afc`, `1d8147d`).
  - Enabled `CONFIG_LV_USE_QRCODE=y` (`CONFIG_LV_USE_CANVAS=y`) across ESP-IDF and `linux/shim/lv_conf.h`, and added `Menu -> Sync... -> GitHub Sign-In (QR)...` with Wi-Fi auto-connect/settle, high-contrast E-Ink `lv_qrcode` + `user_code` + countdown modal, `lv_async_call()` marshaling, and `Esc` cancel (`US-088`, `c62ca1a`).
  - Added `GET /user/repos` (`github_oauth_list_repos_async()`), wrap-around keyboard picker for repository -> target (`Project` / `+ New project` / `Word-Smith`) -> optional subfolder `path=`, atomic `git.cfg` persistence, and immediate initial `git_sync_start()` (`US-089`, `e85b1ea`), verified on physical Xteink X4 v2.
- **Delivered Stories:** `US-087`, `US-088`, `US-089`

### `RD-019` — Extended Active Battery Life & Instant BLE Keyboard Wake *(`v0.21.1`)*
- **Parent Objective / Target KR:** `OKR-04` ➔ `OKR-04.2` *(also advances `OKR-03.1` & `OKR-01.1`, Score: `1.00`)*
- **Domain:** Hardware & Power | **Priority:** High | **Commits:** `4f42288`..`f93df4d` | **Release:** `v0.21.1`
- **Shipped Capabilities (Production Bedrock):**
  - Enabled `CONFIG_PM_ENABLE=y`, `CONFIG_FREERTOS_USE_TICKLESS_IDLE=y`, `CONFIG_BT_CTRL_MODEM_SLEEP=y` (`MAIN_XTAL` LP clock), `esp_pm_configure()` (`80`–`160 MHz` DFS + `light_sleep_enable=true`), and `usb_msc` `ESP_PM_NO_LIGHT_SLEEP` PM lock (`US-084`, `BL-028`, `4f42288`).
  - Added configurable `ble_tx_power_t` (`-9 dBm` default via `CONFIG_BT_CTRL_DFT_TX_POWER_LEVEL_N9` + `esp_ble_tx_power_set()`), NVS persistence in `ble_kb`, and `Connectivity` UI selector (`US-085`, `BL-028`, `4359e41`).
  - Enabled `CONFIG_BT_GATTC_CACHE_NVS_FLASH=y` and `esp_ble_gattc_cache_clean()` invalidation on bond removal and failed `esp_hidh_dev_open()` after `s_link_up` (`US-086`, `BL-024`).
- **Delivered Stories:** `US-084`, `US-085`, `US-086`
- **Resolved Backlog Items:** `BL-024`, `BL-028`

### `RD-026` — Sleep/Driver Concurrency, Modularization, Runtime Efficiency & History Cleanup *(`v0.20.2`)*
- **Parent Objective / Target KR:** `OKR-04` ➔ `OKR-04.1` *(also advances `OKR-01.1` & `OKR-03.1`, Score: `1.00`)*
- **Domain:** Firmware Stability & Architecture | **Priority:** Medium | **Commits:** `9ab2a5c`..`2c752cf` | **Release:** `v0.20.2`
- **Shipped Capabilities (Production Bedrock):**
  - Offloaded inactivity sleep & `ble_keyboard_forget_all()` out of the 3.5 KB `esp_timer` task with atomic once-guard, USB MSC idle-inhibit + FatFs write skip + spinlock `s_lock` init, and single continuous LVGL lock through deep-sleep teardown (`US-081`, `BL-041`, `9ab2a5c`).
  - Fixed cross-task UI/driver races: spinlock-guarded `s_repeat_*`, lock-free spinlock FIFO for `wifi_state_cb()` & `git_sync_cb()`, `fmt_task()` `lv_async_call` marshaling, `wifi_manager_disconnect()` mutex, BLE `s_hidh_lock` / bond removal / `REPORT_FMT_BOOT_EXT`, EPD SPI-DMA completion semaphore, and `battery`/`lvgl_port`/`sd_card` hygiene (`US-082`, `BL-042`, `b1051ff`).
  - Extracted `power_sleep.{h,cpp}` from `main.cpp` and `text_counts.{h,cpp}` / `editor_ui_fmt.{h,cpp}` from `editor_ui.cpp`; landed binary-search `off_map_get()`, FNV-1a `git_oidset_has()`, PSRAM `git_merge`, controller-specific EPD scratch buffers, and allocation-free `QuickPinPickerModel::fuzzy_score()` (`US-083`, `BL-043`, `307a6f8`, `98544bc`).
  - Executed Option B1 (`git-filter-repo`) history scrub across all `102` commits (removing historical internal governance/hook files and replacing private repo/project names with sanitized placeholders) with verified `0` remaining hits and identical `HEAD^{tree}` (`US-083`, `BL-043`, `v0.20.2`).

### `RD-025` — Firmware Security, Crash-Safe Storage & Editor Data-Integrity Hardening *(`v0.19.0`)*
- **Parent Objective / Target KR:** `OKR-04` ➔ `OKR-04.1` *(also advances `OKR-02.1`, `OKR-01.2` & `OKR-03.1`, Score: `1.00`)*
- **Domain:** Firmware Security & Reliability | **Priority:** High | **Commits:** `4dbc644`..`c6fe7a9` | **Release:** `v0.19.0` (`c6fe7a9`)
- **Shipped Capabilities (Production Bedrock):**
  - Hardened `git_sync` (`US-074`, `BL-034`, `4dbc644`): OID/symref validation, `SIZE_MAX` buffer/object guards, `strtoul` hardening, `run_sync()`/`git_http_push()` bounds, `GIT_MAX_TREE_DEPTH = 16`, `https://` + redacted URLs + `mbedtls_platform_zeroize()`, `pack[320]`/`resp_path[336]` truncation checks, pack v2/`OFS_DELTA`/SHA-1/body-bounds checks, zero-OID equality & `git_merge.c` NULL guards.
  - Hardened BLE keyboard (`US-075`, `BL-035`, `9295ee1`): bond-only auto-reconnect, explicit Pairing Mode (`s_pairing_mode`), `ESP_BLE_SM_ONLY_ACCEPT_SPECIFIED_SEC_AUTH`, physical Confirm/Back Numeric Comparison confirmation, immediate disconnect & `s_link_authenticated` gating, and PINs removed from `ESP_LOGI`.
  - Hardened Wi-Fi/Reset/Logs (`US-076`, `BL-036`, `2bcffae`): wiped `/sdcard/wifi.cfg` on forget & Factory Reset, skipped `editor_ui_save_all_docs()`/`save_before()` on reset with explicit SD/`git.cfg` warning, enforced `WIFI_AUTH_WPA2_PSK` + PMF, zeroized remaining secret RAM buffers via `mbedtls_platform_zeroize()`, switched release default log level to `WARN` (~38 KB flash saved), and documented dual-boot Secure Boot/Flash Encryption trade-offs in `docs/ARCHITECTURE.md` §11.
  - Enforced shared `ps_path.h` `.md`-only containment on `@` pins, `last_rel`, and `Save As` (`US-077`, `BL-037`, `5e2e835`).
  - Added full `esp_image_verify(ESP_IMAGE_VERIFY, ...)` + `chip_id`, `esp_ota_get_app_partition_count()`, save-error abort, and `usb_msc`/`ble_keyboard_shutdown()` teardown to dual-boot switching (`US-078`, `BL-038`, `0332074`).
  - Consolidated 6 non-crash-safe writers, file readers, and JSON parsers into shared `ps_fs.h`/`ps_json.h` with `.dtmp`/`fsync`/`sd_card_replace_with()`/`.bak` rollback, `kMaxTreeDepth = 16`, `kMaxDepth = 32`, UTF-16 surrogate pair decoding, and clamped `parse_uint32()` (`US-079`, `BL-039`, `bec425c`, ~7.5 KB flash saved).
  - Fixed editor module correctness bugs `F-28`–`F-32` (`pocketscribe_nav`, `inspector_ui`, `keymap` staged + fixed-point swap load & bare `Space`/`Tab`, `md_editor` UAI + static `md_line_info_t`, `sleep_stats` `HISTORY_MARK_END` & `INT64_MIN` UB) (`US-080`, `BL-040`).
  - Verified full gate: `0` diff on `editor.cpp`, 6/6 host ASan/UBSan suites passing, `web_client` WASM passing, `linux/tools/gen_sdkconfig.py` passing, ESP-IDF `xteink_x4_classic` passing (`0x2f85f0` bytes, `52%` free), and every story independently audited `APPROVED`.
- **Delivered Stories:** `US-074`, `US-075`, `US-076`, `US-077`, `US-078`, `US-079`, `US-080`
- **Resolved Backlog Items:** `BL-034`, `BL-035`, `BL-036`, `BL-037`, `BL-038`, `BL-039`, `BL-040`

### `RD-024` — Public Open-Source Release Gate (Licensing, Privacy, Web & Linux Hardening) *(`v0.18.0`)*
- **Parent Objective / Target KR:** `OKR-04` ➔ `OKR-04.1` *(also advances `OKR-02.1`, Score: `1.00`)*
- **Domain:** Open-Source Readiness & Security | **Priority:** Critical | **Commits:** `f7040c5`..`6eb4378` | **Release:** `v0.18.0` (`5c9971b`)
- **Shipped Capabilities (Production Bedrock):**
  - Added root `THIRD_PARTY_LICENSES.md` (verbatim SIL OFL 1.1 for Lexend Deca, Montserrat, Noto Sans Mono; Bitstream Vera + MIT for Hack; MIT/ISC/Apache-2.0 for all retained libs) and `NOTICE` (linked from `LICENSE` & `README.md`), updated `linux/packaging/deb/copyright` to post-`RD-023` paths, and added XType MIT attribution header to `dual_boot.cpp` (`US-069`, `BL-030`).
  - Scrubbed private repo/project names across 10 tracked docs, comments, and test files; hardened `.gitignore` (`git.cfg`, `wifi.cfg`, `settings.nvs`, `.env`, `.pm-backup/`, `*.dSYM/`, `__pycache__/`, `compile_commands.json`, `AGENTS.md`, `Documentation/governance.md`); added `CONTRIBUTING.md`; removed duplicate `scripts/verify-story.{js,cjs}` and `.githooks/commit-msg`; rebranded `web_client`/`linux` packaging metadata and expanded `README.md` with build/flash/test instructions + MicroSlate inspiration credit (`US-070`, `BL-031`).
  - Hardened `web_client`: blocked `op_read()` on `git.cfg` (`op_write()` retained), removed `?keylog` `localStorage` persistence, added strict CSP with `data-*` metadata (no inline `<script>`), replaced `innerHTML` in `showMessage()`, bound `serve.py` to `127.0.0.1` (`nosniff`/`no-referrer`), and enforced `https://` + CRLF/control header guards in `http_client_web.c` (`US-071`, `BL-032`).
  - Hardened `linux/` & build supply chain: eliminated plaintext passwords from `nmcli` `argv` (always using `0600` `passwd-file` + `zeroize()`) and guarded SSID args in `wifi_linux.c`; rejected CRLF/control chars/`':'` keys & negative `Content-Length` with `pthread_once` TLS init in `http_client_linux.c`; locked `settings.nvs.tmp` to `0600` + `fchmod` in `nvs_linux.cpp`; pinned commit SHAs (`lvgl`, `wayland`, `wayland-protocols`) and SHA-256 digests (`kconfiglib`, `miniz`) with `shasum -a 256` fallback across Makefiles and `git_sync/test/host/run.sh` (`US-072`, `BL-033`).
  - Verified full gate: `0` lines diff on `editor.cpp`, 7/7 host ASan/UBSan suites passing, `linux/tools/gen_sdkconfig.py` passing, `web_client` WASM passing, and ESP-IDF `xteink_x4_classic` passing (`0x3012d0`, `52%` free) (`US-073`).
- **Delivered Stories:** `US-069`, `US-070`, `US-071`, `US-072`, `US-073`
- **Resolved Backlog Items:** `BL-030`, `BL-031`, `BL-032`, `BL-033`

### `RD-023` — Lean X4 Codebase Pruning & Dead Upstream Feature Removal *(`v0.17.0`)*
- **Parent Objective / Target KR:** `OKR-03` ➔ `OKR-03.1` *(also advances `OKR-04.1` & `OKR-01.2`, Score: `1.00`)*
- **Domain:** Firmware & Codebase Hygiene | **Priority:** High | **Release:** `v0.17.0` (`79d97e3`)
- **Shipped Capabilities (Production Bedrock):**
  - Removed unreachable/dormant upstream components (`fw_update`, `wifi_file_server`, `kermit`, `draftbox`, `draftling_logo`, `espressif/mdns`, `CONFIG_TINYUSB_CDC_ENABLED`, `CONFIG_LV_USE_QRCODE`, `CONFIG_LV_USE_LODEPNG`) and ~3,230 LOC of dead UI in `editor_ui.cpp` (EPUB, Draftbox, Kermit, Wi-Fi File Server, FW Update, Fountain autocomplete, OOB 1-option `newfmt` picker — closing `F-01`, `F-07`, `F-17`, `F-26`) (`US-064`).
  - Pruned multi-script fonts (`beng`, `cjk`, `deva`, `tamil`, `telu`), `harfbuzz/`, `ime/`, `lowres*`, unused Hack/Montserrat sizes, and 27 unused LVGL widgets + examples/demos; switched `web_client` and `linux` to Latin-only `PACK=default` while preserving all 6 Lexend Deca prose sizes (`US-065`).
  - Pruned non-X4 hardware components (`fastepd`, `vroland/epdiy`, `m5stack_tab5`, `esp_hosted`, `io_expander`, `power`, `touchscreen`, `usb_kbd`, `tab5_kbd`, `matrix_kbd`), 15 non-X4 display drivers, ~25 non-X4 board configs/presets/partitions, and distilled `main.cpp` from `4,492` → `367` lines (`US-066`).
  - Recorded complete pruned upstream `clackups/draftling` provenance in `docs/ARCHITECTURE.md` (§10) and `Documentation/` SSOT (`US-067`), and verified `-18.80 MB` (`-78.3%`, 691 files deleted), `~760 KB` saved in `pocketscribe.bin` (`0x3012d0`, `52%` free in `ota_0`), `0` changes to `editor.cpp`, all host ASan/UBSan + WASM + Linux + ESP-IDF builds passing, and physical Xteink X4 v2 hardware burn-in (`US-068`).
- **Delivered Stories:** `US-064`, `US-065`, `US-066`, `US-067`, `US-068`
- **Resolved Backlog Items:** `BL-029`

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
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.9.0` (`da0139a`) .. `v0.9.5` (`6e2e843`)
- **Shipped Capabilities (Production Bedrock):**
  - Built the shared `96×72` 1-bit sculpted keycap (`¶`) + ruled folded page motif and `392×47` smooth Montserrat wordmark (`ps_motif_data.h`, `ps_icons.h`, `ps_icons.c`), wired into both the cold-boot splash (`s_scr_ble_prompt`, `1500 ms` timer in `editor_ui.cpp` / `main.cpp`) and Sleep Stats (`sleep_stats.cpp`) with self-contained Montserrat `16 / 22 / 32` glyph tables (`ps_sleep_font.h`) (`US-035`, `US-036`).
  - Unified UI typography onto `Montserrat 16 / 22` (`sdkconfig.defaults`, `lv_conf.h`), redesigned Homescreen, Outliner, and `F1` Menu/Settings with Rolodex selection (`2 px` box + `6 px` left accent bar, zero horizontal dividers), page-chunked pagination, full-width layout (reclaiming `28 px` touch rail), `"PocketScribe > Projects (N)"` header, and FATFS atomic overwrite fixes (`project_config.cpp`, `ws_structure.cpp`, `outliner_ui.cpp`, `inspector_ui.cpp`), verified on physical X4 v2 with zero changes to `editor.cpp` (`US-037`).
- **Delivered Stories:** `US-035`, `US-036`, `US-037`

### `RD-010` — X4-Native Typography, 1-Bit Iconography, Card Hierarchy & Editor Feel (`Option A`) *(`v0.8.0`–`v0.8.4`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` (Score: `1.00`)
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.8.0` (`7098cb7`) .. `v0.8.4` (`953f9e4`)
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
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.5.0` (`9790f4f`) .. `v0.5.9` (`ebd8acf`)
- **Shipped Capabilities (Production Bedrock):**
  - Default cold-boot routing to PocketScribe's Project Homescreen (`pocketscribe_nav.cpp` / `editor_ui.cpp`), `Enter` on project -> Folder Binder, one-level-up `Esc` (`Editor -> Binder -> Homescreen`), and wake-from-sleep direct Editor resume (`US-017`).
  - Tight `0 px` vertical-gap XType-inspired 1-bit cards with `5 px` solid black left selection bars, `+ New project` / `+ New scene` action rows, and distinct 1-line Binder tree (`22 px`) vs. 2-line Outliner story cards (`46 px`) with `Tab` header cues (`US-018`, `US-019`).
  - Binder in-place file (`N`), folder (`F`), and destination-picker move (`M`) actions with path-traversal protection and atomic `.pocketscribe/index.json` key migration (`US-021`, `US-022`).
  - Right-hand clickable X4 button rail (`▲ ▼ ✓ ↩`), unified 1-bit card styling across `F1` Menu & Settings (`LV_FONT_DEFAULT`, `Quit PocketScribe`, GitHub `git.cfg` setup prompt), streamlined Action -> Key Help page, and letter/`Cmd`/`Ctrl` shortcuts (`US-020`), with zero changes to `editor.cpp`, `phase5_test` (`77` checks `PASS`), and `origin/main` pushed.
- **Delivered Stories:** `US-017`, `US-018`, `US-019`, `US-020`, `US-021`, `US-022`

### `RD-004` — Xteink X4 v2 Hardware Bring-Up, CrossPoint Dual-Boot & Sleep Stats Screen *(Phase 4 — `v0.4.0`)*
- **Parent Objective / Target KR:** `OKR-03` ➔ `OKR-03.1` *(also advances `OKR-01.1`)*
- **Domain:** Hardware & Firmware | **Priority:** Critical | **Release:** `v0.4.0` (`b78a520`)
- **Shipped Capabilities (Production Bedrock):**
  - Verified `boards/xteink_x4_classic.h` against XType `[env:x4c]` / FreeInk SDK pin assignments with `SSD1677`/`UC8179` Quick LUTs enabled by default and `CONFIG_DRAFTLING_XTEINK_SPI_CLOCK_MHZ` (`5..20` MHz, default `5`) in `Kconfig.projbuild` and `display_xteink_epd.cpp` (`US-013`).
  - Resolved `BL-004`: aligned `partitions_xteink_x4_classic.csv` and added `partitions_dual.csv` to CrossPoint/XType's exact 16 MB dual-boot layout (`nvs` @ `0x9000/0x5000`, `otadata` @ `0xE000/0x2000`, 6.25 MB `ota_0`/`ota_1` @ `0x10000`/`0x650000`, `spiffs` @ `0xC90000`, `coredump` @ `0xFF0000`) and implemented direct `BootRecord` `otadata` slot switching (`dual_boot.cpp`) in `F1 -> System & Storage` (`US-014`).
  - Replaced `pre_sleep_autosave()` blank white wipe (`main.cpp`) with the isolated, rotation- and margin-aware white-background Sleep Stats Screen (`sleep_stats.cpp`) pulling project words, target progress, scene status counts, active scene, and battery percentage from `.pocketscribe/index.json` (`US-015`).
  - Documented ESP-IDF build, `idf.py size`, SPI benchmark, and dual-boot `esptool.py` flash commands in `docs/xteink-x4-v2-bringup.md`, with zero changes to `editor.cpp`, 8/8 ASan/UBSan host test suites passing (`phase4` 151/151 checks), clean LVGL 9.6 WebAssembly build, and independent adversarial audit `PASS` (`US-016`).
- **Delivered Stories:** `US-013`, `US-014`, `US-015`, `US-016`
- **Resolved Backlog Items:** `BL-004`

### `RD-003` — Split-Pane Frontmatter Inspector & Pinned Research Reference *(Phase 3 — `v0.3.0`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2` (Score: `1.00`)
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.3.0` (`ad4d3df`)
- **Shipped Capabilities (Production Bedrock):**
  - Linked Frontmatter Inspector mode (`inspector_ui.cpp`) defaulting in `s_panes[1]`, auto-following Pane 0's active scene YAML properties and Word-Smith flag/target metadata with inline editing (`Enter`/`E`), flag cycling (`S`), strict `---` atomic write-back, and incremental `.pocketscribe/index.json` updates (`US-009`).
  - Keyboard-only `Alt+P` fuzzy quick picker with recents-first ranking to pin any project `.md` reference into `s_panes[1]` via `EDITOR_MAX_DOCS=2`, `Ctrl+Tab` pane switching, and unpinning via `[Inspector: Active Scene]` (`US-010`).
  - Per-project atomic persistence of `split_ratio` (`50/50`, `2/3`, `1/3`) and `last_pinned_file` in `.pocketscribe/config.json` via `project_config.cpp` with safe missing/traversal path fallback (`US-011`).
  - Isolated `inspector_ui` module with minimal hooks in `editor_ui.cpp`, zero changes to `editor.cpp` (0 ms added typing latency), 7/7 ASan/UBSan host test suites passing, clean LVGL 9.6 WebAssembly build, and independent adversarial audit `PASS` (`US-012`).
- **Delivered Stories:** `US-009`, `US-010`, `US-011`, `US-012`

### `RD-002` — Minimalist Project Homescreen, Folder Binder & Scene Outliner *(Phase 2 — `v0.2.0` / `v0.2.1`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2`
- **Domain:** Pocket Writing UX | **Priority:** High | **Release:** `v0.2.0` (`5dea229`), `v0.2.1` (`2779df7`)
- **Shipped Capabilities (Production Bedrock):**
  - Minimalist Project Homescreen (`Alt+H`) & atomic `.pocketscribe/config.json` selective sync toggle (`project_config.cpp`) with nested path support in `projects.cpp` (`US-005`).
  - Modal Folder/File Binder (`Alt+B`, `binder_ui.cpp`) mirroring arbitrary-depth folders in `ws-structure.md` order with rolled-up folder word counts (`US-006`).
  - Scene Outliner (`Alt+O`, `outliner_ui.cpp`) with Word-Smith order, synopses, flags, `words/target` progress, `Alt+Up`/`Alt+Down` atomic reordering, and inline `E`/`S` editing (`US-007`).
  - Instant `Tab` / `Alt+B` / `Alt+O` modal navigation (`pocketscribe_nav.cpp`) with LVGL 9.6 WebAssembly simulator verification across `800×480` & `480×800` and zero keystroke-path overhead (`US-008`).
- **Delivered Stories:** `US-005`, `US-006`, `US-007`, `US-008`

### `RD-001` — Seamless Obsidian Word-Smith Data Model & Nested Git Sync *(Phase 1 — `v0.1.0`)*
- **Parent Objective / Target KR:** `OKR-02` ➔ `OKR-02.1` (Score: `1.00`)
- **Domain:** Obsidian Sync & Data | **Priority:** Critical | **Release:** `v0.1.0` (`84badd0`)
- **Shipped Capabilities (Production Bedrock):**
  - Markdown-only Draftling firmware base with `.fountain`, `.txt`, and EPUB reader removed (`US-001`).
  - Word-Smith-safe YAML frontmatter parser/writer (`frontmatter.cpp`) with strict `---` fences and prose-offset hiding (`US-002`, `BL-002`).
  - Word-Smith `ws-structure.md` parser/atomic writer and `.pocketscribe/index.json` incremental cache (`ws_structure.cpp`), verified against the real `Sample Novel` fixture (`US-003`, `BL-003`).
  - Recursive nested-folder Git sync & 3-way merge (`git_sync.cpp`, `git_merge.c`) with `.pocketscribe/` exclusion (`US-004`, `BL-001`).
- **Delivered Stories:** `US-001`, `US-002`, `US-003`, `US-004`
- **Resolved Backlog Items:** `BL-001`, `BL-002`, `BL-003`
