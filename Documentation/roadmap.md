# 🗺️ PocketScribe — Now-Next-Later Outcome Roadmap

> Governed by Janna Bastow's **Granularity Funnel**: detailed User Stories (`US-XXX`) exist strictly in **🔥 NOW**; **⚡ NEXT** holds candidate `Scope`; **🔭 LATER** holds strategic `Themes`.

---

## 🔥 NOW (100% Certainty — Active Cycle)

*Ready to promote `RD-004` (Phase 4) from ⚡ NEXT.*

---

## ⚡ NEXT (60–80% Certainty — Upcoming Cycles)

### `RD-004` — Xteink X4 v2 Hardware Bring-Up, CrossPoint Dual-Boot & Sleep Stats Screen *(Phase 4)*
- **Parent Objective / Target KR:** `OKR-03` ➔ `OKR-03.1`
- **Domain:** Hardware & Firmware | **Priority:** Critical
- **Problem:** Draftling's stock X4 Classic board header is untested on physical hardware, its partition table mismatches CrossPoint/XType's dual-boot offsets (`0xd000` vs `0xE000`), and its sleep path wipes the screen blank white instead of surfacing useful writing progress.
- **Outcome:** Verified Xteink X4 v2 firmware with ≤ 100 ms typing speed, safe one-click dual-boot switching with CrossPoint/CrossInk, and a zero-power white-background Sleep Stats Screen.
- **Hypothesis:** Aligning the partition table to CrossPoint's exact 6.25 MB layout, porting XType's direct `BootRecord` `otadata` switcher (`XType/src/Hw.cpp:2280-2398`), and replacing the blank wipe in `pre_sleep_autosave()` (`main.cpp:254-255`) will deliver a rock-solid daily driver.
- **Candidate Scope:**
  - Cross-check `boards/xteink_x4_classic.h` against XType's verified `[env:x4c]` pin map and benchmark windowed SPI speed (5 MHz vs. 20 MHz)
  - Adopt CrossPoint-aligned `partitions_dual.csv` (`otadata` at `0xE000`, 6.25 MB `ota_0`/`ota_1`) and port XType's direct `BootRecord` slot switcher
  - Replace `pre_sleep_autosave()` blank white wipe with the minimalist Sleep Stats Screen pulling from `.pocketscribe/index.json`
  - Verify binary size via `idf.py size` and measure keystroke latency on physical X4 v2 hardware
- **Grounded Backlog Items:** `BL-004`

---

## 🔭 LATER (20–40% Certainty — Future)

*No speculative themes yet — focused strictly on delivering Phases 1–4 first.*

---

## 🟢 DONE (Shipped Capabilities)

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
