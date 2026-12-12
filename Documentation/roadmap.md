# 🗺️ PocketScribe — Now-Next-Later Outcome Roadmap

> Governed by Janna Bastow's **Granularity Funnel**: detailed User Stories (`US-XXX`) exist strictly in **🔥 NOW**; **⚡ NEXT** holds candidate `Scope`; **🔭 LATER** holds strategic `Themes`.

---

## 🔥 NOW (100% Certainty — Active Cycle)

### `RD-001` — Seamless Obsidian Word-Smith Data Model & Nested Git Sync *(Phase 1)*
- **Parent Objective / Target KR:** `OKR-02` ➔ `OKR-02.1`
- **Domain:** Obsidian Sync & Data | **Priority:** Critical
- **Problem:** Upstream Draftling only tracks flat `.md`/`.fountain`/`.txt` files, has no YAML frontmatter awareness, and cannot read or write Word-Smith's `ws-structure.md` order, targets, or flags—preventing 1:1 syncing with real Obsidian projects.
- **Outcome:** A stripped, Markdown-only PocketScribe core that parses/writes Word-Smith's `ws-structure.md` and YAML frontmatter safely, caches outline metadata in `.pocketscribe/index.json` for instant rendering, and 3-way merges nested Obsidian folders over Git.
- **Hypothesis:** Extending Draftling's existing `git_odb.c` nested-tree engine and adding isolated `frontmatter.cpp` + `ws_structure.cpp` modules will achieve 100% host-verified round-trip fidelity in ~1–2 days without touching the keystroke path.
- **Constituent Stories:** `US-001`, `US-002`, `US-003`, `US-004`
- **Grounded Backlog Items:** `BL-001`, `BL-002`, `BL-003`

---

## ⚡ NEXT (60–80% Certainty — Upcoming Cycles)

### `RD-002` — Minimalist Project Homescreen, Folder Binder & Scene Outliner *(Phase 2)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2`
- **Domain:** Pocket Writing UX | **Priority:** High
- **Problem:** Writers on a 4.3" E-Ink screen need an uncluttered way to pick which Obsidian projects to sync, browse arbitrary user-defined folders (`Manuscript/`, `Research/Characters/`, etc.), view scene synopses, and reorder chapters without leaving the keyboard.
- **Outcome:** Fast, keyboard-first Project Homescreen, Modal Binder (`Alt+B`), and Outliner (`Alt+O`) with instant `Tab` flipping between Binder and Outliner, verified on Linux/WASM simulators in both `800×480` and `480×800`.
- **Hypothesis:** Rendering the Binder and Outliner directly from `.pocketscribe/index.json` inside isolated LVGL modules (`binder_ui.cpp`, `outliner_ui.cpp`) keeps navigation instant and avoids bloating `editor_ui.cpp`.
- **Candidate Scope:**
  - Project Homescreen listing labeled Obsidian projects with selective sync toggle
  - Modal Folder/File Binder (`Alt+B`) mirroring user-defined folders at any depth
  - Scene Outliner (`Alt+O`) displaying Word-Smith order, frontmatter synopses, flags, targets, and `Alt+Up/Down` atomic reordering
  - Seamless `Tab` / `Alt+B` / `Alt+O` navigation between Binder and Outliner, verified in Linux/WASM simulators

### `RD-003` — Split-Pane Frontmatter Inspector & Pinned Research Reference *(Phase 3)*
- **Parent Objective / Target KR:** `OKR-01` ➔ `OKR-01.2`
- **Domain:** Pocket Writing UX | **Priority:** High
- **Problem:** Drafting long-form prose on a pocket deck requires glancing at a scene's synopsis or consulting book/character research notes without losing typing flow or clicking fragile hyperlinks.
- **Outcome:** An optional secondary pane (`50/50` via `Ctrl+2` or `2/3:1/3` via `Ctrl+3`) that defaults to the active scene's YAML frontmatter and lets writers pin any research/character note via `Alt+P` quick picker with 0 ms typing-latency overhead.
- **Hypothesis:** Driving Draftling's existing `s_panes[1]` and 2-doc pool (`EDITOR_MAX_DOCS=2`) through an isolated `inspector_ui.cpp` module delivers Scrivener-style reference drafting with zero keystroke-path overhead.
- **Candidate Scope:**
  - Linked Frontmatter Inspector mode auto-following the active scene's YAML properties
  - Keyboard-only Pinned Reference mode (`Alt+P` fuzzy quick picker with recent files first, `Ctrl+Tab` pane switch)
  - Reuse Draftling's `50/50` and `2/3:1/3` split ratios along the screen's long edge, remembered per project
  - Verify 0 ms added typing latency when secondary pane is open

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

*No releases shipped yet.*
