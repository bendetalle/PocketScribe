# 🗺️ PocketScribe — Now-Next-Later Outcome Roadmap

> Governed by Janna Bastow's **Granularity Funnel**: detailed User Stories (`US-XXX`) exist strictly in **🔥 NOW**; **⚡ NEXT** holds candidate `Scope`; **🔭 LATER** holds strategic `Themes`.

---

## 🔥 NOW (100% Certainty — Active Cycle)

### `RD-005` — X4-Native E-Ink Homescreen, Card UI & Guided User Flows *(Phase 5)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2`
- **Domain:** Pocket Writing UX | **Priority:** High
- **Problem:** Cold boot currently drops writers into Draftling's legacy flat file browser while PocketScribe's Project Homescreen is hidden behind `Alt+H`, and the Binder/Outliner share identical styling with wasted vertical gaps, making navigation flows and available actions unclear without memorizing shortcuts.
- **Outcome:** A self-explanatory, XType-inspired 1-bit E-Ink UI that lands directly on PocketScribe's Project Homescreen on cold boot (or `Esc` from Binder), opens the **Folder Binder** on `Enter`, distinguishes **Binder** (compact 1-line vault tree) from **Outliner** (2-line story cards), stacks cards tightly with zero vertical gap, and renders the X4 button rail (`▲ ▼ ✓ ↩`) on X4 Classic and the Web Simulator.
- **Hypothesis:** Making `pocketscribe_nav`'s Project Homescreen the default cold-boot/`Esc` destination, tightening card density to 0 px vertical gap, and giving Binder vs. Outliner distinct visual roles with consistent shortcut footers will eliminate navigation confusion with zero keystroke-path overhead.
- **User Stories (`NOW`):**
  - `US-017`: Default Cold-Boot Project Homescreen & `Esc` Routing
  - `US-018`: Tight Zero-Gap XType-Inspired Card Grammar (Homescreen & Outliner)
  - `US-019`: Distinct Folder Binder (1-Line Vault Tree) vs. Scene Outliner (2-Line Story Cards)
  - `US-020`: X4 Button Rail, Consistent Headers/Footers & Zero Keystroke-Path Overhead
  - `US-021`: Binder In-Place File (`N`) & Folder (`F`) Creation
  - `US-022`: Binder Move File to Folder (`M`)
- **Design Artifact:** `phase5_ui_design.md` (approved UI mockups & Mermaid flow)
- **Grounded Backlog Items:** —

---

## ⚡ NEXT (60–80% Certainty — Upcoming Cycles)

*No candidate initiatives queued in `NEXT`.*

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
