# 🗺️ PocketScribe — Now-Next-Later Outcome Roadmap

> Governed by Janna Bastow's **Granularity Funnel**: detailed User Stories (`US-XXX`) exist strictly in **🔥 NOW**; **⚡ NEXT** holds candidate `Scope`; **🔭 LATER** holds strategic `Themes`.

---

## 🔥 NOW (100% Certainty — Active Cycle)

*No active initiative in `NOW` — Phases 1–5 (`RD-001` through `RD-005`) are all graduated to `DONE`.*

---

## ⚡ NEXT (60–80% Certainty — Upcoming Cycles)

### `RD-007` — Physical Xteink X4 v2 Hardware Bring-Up, Latency Bench & Dual-Boot Verification *(Phase 6)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.1` *(also completes `OKR-03.1`)*
- **Domain:** Hardware & Firmware | **Priority:** Critical
- **Problem:** Phase 4 verified the X4 v2 pin map, CrossPoint-aligned 6.25 MB dual-boot partition table, and Sleep Stats Screen on host/WASM, and Phase 5 delivered the X4-native 1-bit UI, but none of it has been flashed, bench-timed, or burn-in tested on physical Xteink X4 v2 ("Classic") hardware yet.
- **Outcome:** PocketScribe runs on physical Xteink X4 v2 hardware alongside CrossPoint/CrossInk with verified `≤ 100 ms` keystroke-to-glass E-Ink latency, reliable bidirectional dual-boot slot switching, working CW2017 battery/SDMMC/7-button/BLE hardware, and crisp physical Sleep Stats rendering.
- **Hypothesis:** Building with `sdkconfig.defaults.xteink_x4_classic`, flashing to the CrossPoint-aligned `ota_0`/`ota_1` layout (`docs/xteink-x4-v2-bringup.md`), and benchmarking `CONFIG_DRAFTLING_XTEINK_SPI_CLOCK_MHZ` (`5–20 MHz`) with Quick LUTs will hit XType-class typing speed and rock-solid dual-boot reliability on real silicon.
- **Candidate Scope:**
  - **ESP-IDF Build & 6.25 MB Slot Budget:** Compile `idf.py -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.xteink_x4_classic" build` and verify `idf.py size` stays safely under the `6.25 MB` (`0x640000`) `ota_0`/`ota_1` budget.
  - **Physical Flash & Dual-Boot Verification:** Flash `bootloader.bin`, `partition-table.bin`, and `draftling.bin` alongside CrossPoint/CrossInk per `docs/xteink-x4-v2-bringup.md` (`partitions_xteink_x4_classic.csv` / `partitions_dual.csv`) and verify bidirectional `F1 -> System & Storage -> Switch to <CrossPoint>` `BootRecord` `otadata` slot switching with zero rollback loops.
  - **Keystroke-to-Glass Latency Bench (`≤ 100 ms`):** Measure physical E-Ink keystroke latency and tune `CONFIG_DRAFTLING_XTEINK_SPI_CLOCK_MHZ` (`5..20 MHz`, default `5`) with `SSD1677`/`UC8179` Quick LUTs while verifying zero regressions to `editor.cpp`.
  - **Hardware Peripherals & Sleep Burn-In:** Verify CW2017 I2C fuel gauge (`0x63`), 1-bit SDMMC (`GPIO40/41/42`, `SD_POWER_EN=6`), 7 active-low RTC buttons + BLE keyboard pairing, and the zero-power white-background Sleep Stats Screen (`sleep_stats.cpp`) on physical E-Ink glass.
- **Reference Artifacts:** `docs/xteink-x4-v2-bringup.md`, `firmware/main/boards/xteink_x4_classic.h`, `firmware/partitions_xteink_x4_classic.csv`
- **Grounded Backlog Items:** —

### `RD-008` — Live GitHub + Obsidian Word-Smith Two-Way Vault Sync
- **Parent Objective / Target KR:** `OKR-02` ➔ `OKR-02.1`
- **Domain:** Obsidian Sync & Data | **Priority:** High
- **Problem:** Nested-folder 3-way merge is verified against a local host Git HTTP server (`git_sync/test/host/run.sh`) and a local CORS server in the WebAssembly simulator, but live HTTPS syncing against a real private GitHub repository and desktop Obsidian + Word-Smith has not been end-to-end validated yet.
- **Outcome:** Seamless, lossless two-way syncing between PocketScribe (native `linux/` simulator and physical Xteink X4 v2 over WiFi) and a real private GitHub repository bridged to desktop Obsidian + Word-Smith.
- **Hypothesis:** Testing `git.cfg` (`repo_url`, `branch=main`, fine-grained PAT `token`, `username=x-access-token`) against a real private GitHub repository with concurrent desktop Obsidian + Word-Smith edits will confirm 1:1 vault continuity and surface any real-world TLS, auth, or merge edge cases.
- **Candidate Scope:**
  - **Real GitHub Repo & Auth Validation:** Configure `<project>/git.cfg` with a real private GitHub repo + fine-grained PAT (`Contents: Read & Write`) and verify HTTPS push/pull/rebase via both the `linux/` native simulator and X4 WiFi (`F1 -> Synchronize` / `Cmd+G`).
  - **Obsidian + Word-Smith Round-Trip Continuity:** Verify nested folders, spaces in filenames, YAML frontmatter `---` fences, `ws-structure.md` order/goals, and `.pocketscribe/` exclusion stay 100% lossless between desktop Obsidian Word-Smith and PocketScribe.
  - **Two-Device Concurrent Edit & Conflict Handling:** Edit the same scene and `ws-structure.md` concurrently on desktop Obsidian and PocketScribe, verifying lossless 3-way merge, conflict handling, and `.pocketscribe/index.json` cache refresh after pull.
  - **Sync UX & Selective Sync Polish:** Verify `HomeScreenModel` `[SYNC: ON]`/`[SYNC: OFF]` behavior, clear progress/error status reporting, and `Menu > Sync > Connect to a GitHub repo...` onboarding clarity.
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
