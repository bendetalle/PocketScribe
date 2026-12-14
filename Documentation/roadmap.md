# 🗺️ PocketScribe — Now-Next-Later Outcome Roadmap

> Governed by Janna Bastow's **Granularity Funnel**: detailed User Stories (`US-XXX`) exist strictly in **🔥 NOW**; **⚡ NEXT** holds candidate `Scope`; **🔭 LATER** holds strategic `Themes`.

---

## 🔥 NOW (100% Certainty — Active Cycle)

### `RD-010` — X4-Native Typography, 1-Bit Iconography, Card Hierarchy & Editor Feel (`Option A`)
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2`
- **Domain:** Pocket Writing UX | **Priority:** High
- **Problem:** Physical Xteink X4 v2 hardware testing (`800×480` at `~220 DPI` on `4.26"` E-Ink) revealed that PocketScribe's UI and editor feel lack visual polish and readability compared to XType:
  1. **Text too small & thin:** `pocketscribe_nav.cpp` leaves card titles/rows on `CONFIG_LV_FONT_DEFAULT_MONTSERRAT_14=y` (`14 px` ≈ `1.6 mm` tall on physical glass), and Montserrat's thin strokes look faint under fast E-Ink refreshes.
  2. **Cramped spacing:** `46 px` project/outliner cards and `22 px` binder rows are sized around `14 px` text, leaving little breathing room.
  3. **No 1-bit iconography or visual design:** Aside from `LV_SYMBOL_DOWN`/`RIGHT` in Binder, screens are plain text (`[SYNC: ON]`, `+ New project`) with no folder, document, sync, battery, or keyboard icons.
  4. **Editor feel (Option A):** While XType also falls back to standard `Uc8279X4Driver` on X4 `UC8279` (`reference/XType/src/Hw.cpp:63-70`), XType's editor feels cleaner and punchier due to bolder 1-bit typography, hide-chrome focus mode (`Ctrl+H`), and a tighter input-to-flush loop.
- **Outcome:** PocketScribe's Homescreen, Binder, Outliner, `F1` Menu, and Editor feature comfortable, high-contrast E-Ink typography (`18–20 px` titles, `16 px` metadata, solid stroke weights), generous card spacing, crisp 1-bit icons, and an XType-grade distraction-free editor feel with zero changes to `editor.cpp`.
- **Hypothesis:** Explicit font sizing (`FONT_18`/`FONT_20` titles, `FONT_16` body/meta), `56–64 px` card heights, custom 1-bit icon glyphs, and Option A editor polish (focus mode + tighter flush scheduling) will deliver XType-class visual appeal and drafting satisfaction while preserving split-pane Inspector, Word-Smith `.md`, and the Web simulator.
- **Active Sprint User Stories (`NOW`):**
  - `US-031`: X4-Native Typography Scale & High-Contrast 1-Bit Font Sizing
  - `US-032`: Crisp 1-Bit Iconography (Project, Folder, Scene, Sync, Battery, Keyboard)
  - `US-033`: Generous Card Breathing Room & `F1` Menu/Settings Hierarchy
  - `US-034`: Option A Editor Polish (Focus Mode `Ctrl+H`, Crisp Editor Font & Tighter Flush Loop)
- **Reference Artifacts:** `firmware/components/editor/pocketscribe_nav.cpp`, `firmware/components/editor/editor_ui.cpp`, `firmware/sdkconfig.defaults.xteink_x4_classic`
- **Grounded Backlog Items:** —

---

## ⚡ NEXT (60–80% Certainty — Upcoming Cycles)

### `RD-009` — Custom PocketScribe Boot Loading Screen & Brand Identity
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2`
- **Domain:** Pocket Writing UX | **Priority:** Medium
- **Problem:** Even after replacing `"draftling"` with `"PocketScribe"` (`FONT_26`), the boot / BLE-connect loading screen (`s_scr_ble_prompt` in `firmware/components/editor/editor_ui.cpp:18353-18421`) still looks like a Draftling clone: plain centered title + `"Initializing..."` / BLE status text + 1 px bottom status bar.
- **Outcome:** Powering on the Xteink X4 v2 displays a bespoke, unmistakable PocketScribe boot loading screen (custom 1-bit wordmark/emblem, intentional layout, clean BLE-keyboard/wake status cue, battery badge) that sets PocketScribe apart from Draftling from the first second of cold boot.
- **Hypothesis:** Designing a dedicated 1-bit PocketScribe boot screen in `editor_ui.cpp` (or an isolated `boot_screen` module) with custom 1-bit artwork and crisp typography will establish strong product identity without adding any latency to `editor.cpp`.
- **Candidate Scope:**
  - Custom 1-bit PocketScribe wordmark / emblem graphic (nib/notebook/pocket deck motif) & bold typography
  - Clean BLE-keyboard scan / wake status indicator & battery readout integrated into the boot card
  - Consistent 1-bit framing across `800×480` (X4 Classic) and `480×800` (portrait / Web)
- **Reference Artifacts:** `firmware/components/editor/editor_ui.cpp` (`s_scr_ble_prompt`)
- **Grounded Backlog Items:** —

---

## 🔭 LATER (20–40% Certainty — Future)

### `RD-006` — User-Customizable Keyboard Shortcuts (`keymap.json`)
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2`
- **Domain:** Pocket Writing UX | **Priority:** Low
- **Problem:** Keyboard shortcuts across the Editor, Homescreen, Binder, Outliner, and Inspector are currently fixed, which can clash with personal muscle memory, non-US keyboards, or OS/browser-reserved combinations.
- **Outcome:** Writers can remap navigation and editor actions via `.pocketscribe/keymap.json` (or an in-app `Settings -> Keyboard` rebind flow) with dynamically updated footer hints and `F10` Help text.
- **Hypothesis:** Extracting shortcut checks into an action-dispatch table backed by `.pocketscribe/keymap.json` will allow full user customization without adding latency to `editor.cpp`'s keystroke path.
- **Themes:**
  - Action-dispatch keymap table across `pocketscribe_nav`, `inspector_ui`, and `editor_ui`
  - `.pocketscribe/keymap.json` persistence with safe defaults and conflict warnings
  - Dynamic shortcut footer bars and `F10` Help generation from active bindings

---

## 🟢 DONE (Shipped Capabilities)

### `RD-007` — Physical Xteink X4 v2 Hardware Bring-Up, Latency Bench & Dual-Boot Verification *(`v0.7.0`)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.1` *(also completes `OKR-03.1`, Score: `1.00`)*
- **Domain:** Hardware & Firmware | **Priority:** Critical | **Release:** `v0.7.0`
- **Shipped Capabilities (Production Bedrock):**
  - Renamed ESP-IDF project to `pocketscribe` (`firmware/CMakeLists.txt`), fixed ESP32-S3 format/guard warnings (`editor_ui.cpp`, `project_config.cpp`, `pocketscribe_nav.cpp`), and verified `pocketscribe.bin` (`0x3347c0` bytes, `49%` free under `6.25 MB` OTA slot budget) (`US-027`).
  - Flashed `ota_0` on physical Xteink X4 v2 (`ESP32-S3 rev v0.2`, `8 MB` Octal PSRAM, `16 MB` flash) alongside `CrossPoint` (`ota_1`) and verified bidirectional `BootRecord` `otadata` slot switching (`US-028`).
  - Upgraded `uc8279_display_fast()` (`display_xteink_epd.cpp`) with dirty-box `0x90` `PARTIAL_WINDOW`, `600 ms` idle `Settle` pass, `1500 ms` `POWER_OFF`, and `20 MHz` SPI (`US-029`).
  - Eliminated full-screen black flash on Homescreen/Binder/Outliner `Up`/`Down` (`try_fast_selection_update()`), routed transient status messages to the modal footer (`pocketscribe_modal_set_status()`), hardened pre-sleep LVGL locking + modal lifecycle, and verified `CW2017`, `1-bit SDMMC`, `7` RTC buttons, `BLE` keyboard, `USB MSC`, live Wi-Fi GitHub sync (`bendetalle/BrickedUp`), and `Sleep Stats` + `GPIO3` wake on physical hardware (`US-030`).
- **Delivered Stories:** `US-027`, `US-028`, `US-029`, `US-030`

### `RD-008` — Live GitHub + Obsidian Word-Smith Two-Way Vault Sync *(`v0.6.0`)*
- **Parent Objective / Target KR:** `OKR-02` ➔ `OKR-02.1` (Score: `1.00`)
- **Domain:** Obsidian Sync & Data | **Priority:** High | **Release:** `v0.6.0`
- **Shipped Capabilities (Production Bedrock):**
  - Validated live two-way sync against private GitHub repo `bendetalle/BrickedUp` via fine-grained PAT (`x-access-token`) in the LVGL 9.6 Web Simulator (`Git: Sync complete (committed, rebased, 2 file(s) updated, pushed)`), with HTTP `401`/`403`/`404` status mapping in `git_net.c` / `git_sync.cpp`, `NULL` push-report guard, and leading-whitespace/comment/quote handling in `git.cfg` (`US-023`).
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
  - Word-Smith `ws-structure.md` parser/atomic writer and `.pocketscribe/index.json` incremental cache (`ws_structure.cpp`), verified against the real `Bricked Up` fixture (`US-003`, `BL-003`).
  - Recursive nested-folder Git sync & 3-way merge (`git_sync.cpp`, `git_merge.c`) with `.pocketscribe/` exclusion (`US-004`, `BL-001`).
- **Delivered Stories:** `US-001`, `US-002`, `US-003`, `US-004`
- **Resolved Backlog Items:** `BL-001`, `BL-002`, `BL-003`
