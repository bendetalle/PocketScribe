# PocketScribe "Scrivener-Lite" Architecture for Xteink X4 (Obsidian + Word-Smith Edition)

This document outlines how **PocketScribe** (`C++ / ESP-IDF / LVGL`) delivers a fast, Scrivener-like **progressive elaboration** workflow on the **Xteink X4** (4.3", 800×480 E-Ink, BLE keyboard-first) while staying 100% native to **Obsidian + Word-Smith** (`ws-structure.md` + YAML frontmatter).

---

## 1. Prime Directive: XType-Class Typing Speed

> [!IMPORTANT]
> **Typing latency is the #1 technical requirement.** Every other feature in this document (Binder, Outliner, Inspector, sync) is secondary and must never add work to the keystroke path. Any change that measurably slows typing versus XType is rejected, regardless of the feature it enables.

### 1.1. The Keystroke Path (What Happens on Every Key Press)

Only these steps may run between a key press and the pixels changing:

1. Insert the character into the gap buffer (`editor.cpp`).
2. Re-layout **only the current line/paragraph** in the active pane.
3. Flush **only the dirty rectangle** of that line to the panel.

Nothing else. Specifically **forbidden on the keystroke path**: word counting, YAML/frontmatter parsing, writing to the SD card, updating `.pocketscribe/index.json`, redrawing the secondary pane, redrawing status bars, cursor blinking.

### 1.2. Display Driver Rules (Ported from XType)

The audit in Section 7.1 shows where XType's speed comes from. These rules apply to our EPD driver:

| Rule | Why |
| :--- | :--- |
| **Windowed dirty-rect updates** (`epdSetWindow`-style) | Sends ~1 KB per keystroke instead of the full 48 KB frame (×3 planes). |
| **20 MHz SPI** for small window updates | Only viable because transfers are tiny; full-frame flushes stay at a lower clock. |
| **Short-frame typing LUT** + keep panel rails powered between keystrokes | Removes the power-up/down cycle and the long factory waveform from each update. |
| **Suppress cursor blink while typing** | Blink redraws compete with typing redraws. |
| **Secondary pane is static while typing** | A second pane costs **0 ms per keystroke** as long as it is never in the dirty rectangle. |
| **Full refresh only on mode switches** | Opening/closing the Binder, Outliner or switching files triggers one clean full refresh to clear ghosting. Typing never does. |

### 1.3. Deferred Work (Runs Only When You Pause)

| Work | When it runs |
| :--- | :--- |
| Autosave to SD | After ~2 s idle, on `Ctrl+S`, on file switch, before sleep. |
| Word count refresh | Same idle trigger; shown in the status bar on the next redraw. |
| Frontmatter write-back (synopsis/status edits) | When leaving the Outliner/Inspector field, never while typing prose. |
| `.pocketscribe/index.json` update | On save of a file, and after a Git pull (only for changed files). |

### 1.4. Memory Rules

- Keep at most **two text buffers** in RAM: the active prose file and the secondary-pane file.
- Never load the whole manuscript into one buffer or LVGL text area.
- The Outliner reads from the index cache, not from the files themselves (see Section 3.4).

> [!NOTE]
> **Architecture decision (verified 2026-12-11):** Code audits of all three repos confirmed that **Draftling already ported XType's windowed dirty-rect driver and typing LUTs** (`epd_ssd1677_quick.cpp`, `epd_uc8179_quick.cpp`, enabled by default) and already disables cursor blink on EPD targets. **Path A (Draftling base + surgical XType ports)** is therefore the recommended path (see Section 7.3).

---

## 2. Core Design Principle: Modal + 2-Pane Instead of 3-Column

On a desktop, Scrivener shows **Binder + Editor + Inspector** side by side. At 800×480 pixels, three permanent columns leave ~25 characters per column, which is unusable for drafting.

Instead, the X4 uses **one primary workspace (1 or 2 panes)** plus **keyboard-toggled overlays** backed by your synced Obsidian project folders:

```mermaid
flowchart TD
    HW["Xteink X4 Hardware (800x480 E-Ink, BLE Keyboard, MicroSD)"]
    IDF["Firmware + XType-style Dirty-Rect EPD Driver"]
    Store["Obsidian Project Folder (Nested .md with YAML Frontmatter + ws-structure.md)"]
    Sync["Wi-Fi + Recursive Git Sync (GitHub to Obsidian Git / iCloud)"]

    Home["Project Homescreen: Select and Sync Projects"]
    Binder["Binder (Alt+B): Folders and Files"]
    Outliner["Outliner (Alt+O): Title + Synopsis + Status + Words"]
    Editor["Prose Editor: Clean Prose + Optional Secondary Pane"]

    HW --> IDF
    IDF --> Store
    Store <--> Sync
    Store --> Home
    Home --> Binder
    Store --> Outliner
    Store --> Editor
```

---

## 3. Data Model: Word-Smith Native (YAML Frontmatter + `ws-structure.md`)

Every project on the MicroSD card mirrors its Obsidian project folder 1:1. Files are **Markdown only** (`.md`); no proprietary format, no sidecar files.

### 3.1. Folder Layout on MicroSD (Example)

```text
/sd/projects/MyNovel/
├── ws-structure.md            # Word-Smith custom order, targets, non-MD metadata
├── .pocketscribe/              # Local X4-only cache & config (.gitignored)
│   ├── index.json             # Cached frontmatter, synopses & word counts (see 3.4)
│   └── config.json            # Project settings (Git remote, font, split ratio, last pinned file)
├── Manuscript/
│   ├── 01_Act_One/
│   │   ├── The_Arrival.md     # YAML frontmatter (synopsis, status, target) + prose
│   │   └── The_Letter.md
│   └── 02_Act_Two/
│       └── ...
├── Research/
│   ├── Worldbuilding.md
│   ├── Timeline.md
│   ├── Characters/
│   │   └── Elena.md
│   └── Places/
│       └── Vienna_Station.md
└── Front_and_Back_Matter/
    └── Dedication.md
```

### 3.2. Folders Are User-Defined, Not Fixed

The folder names above are **examples only**. The X4 does not hard-code any folder:

- The Binder simply mirrors whatever folders and subfolders exist in the Obsidian project (any depth, any names).
- Order comes from `ws-structure.md` where Word-Smith defines it; anything not listed falls back to alphabetical.
- The only thing the X4 needs to know is **which folder is the manuscript** (the one the Outliner shows by default). This is read from Word-Smith's project definition if available, otherwise set once per project in `.pocketscribe/config.json` (`"manuscript_folder": "Manuscript"`).
- Adding, renaming or reorganising folders is done in Obsidian; the X4 picks the change up on the next sync.

> [!IMPORTANT]
> **Verified against upstream [`Sadsnake1/word-smith`](https://github.com/Sadsnake1/word-smith) (`src/plugin/stores.ts:1460-1601`, `src/core/settings.ts:254`):**
> - Word-Smith keeps **one `ws-structure.md` per vault** (default `Word-Smith/ws-structure.md`, using vault-relative POSIX paths) rather than one per project folder, and has no hardcoded `manuscriptRoots` setting.
> - **Write-back safety rules:** Any X4 edit to `ws-structure.md` must write atomically, preserve both `<!-- wordsmith:structure:start -->` and `<!-- wordsmith:structure:end -->` markers (missing `end` triggers Word-Smith to silently overwrite from backup, `stores.ts:1003-1022`), preserve all untouched sections verbatim, and never leave an empty section header (treated as explicit deletion, `stores.ts:316-317`).
> - **Frontmatter word-count rule:** Word-Smith's `scanNonProseLines` (`src/core/text-engine.ts:1506-1507`) only closes YAML frontmatter on `---` — **never `...`** (using `...` causes the entire prose body to count as 0 words).

### 3.3. How Scrivener's Layers Map to Obsidian + Word-Smith (Verified)

| Scrivener Layer | Actual Storage in Word-Smith | Purpose |
| :--- | :--- | :--- |
| **Order (`### order: <folder>`)** | `ws-structure.md` (`stores.ts:2330-2332`) | Immediate children (files & subfolders) in custom drag-and-drop sequence without `001-` filename prefixes. |
| **Targets, Flags & Deadlines (`### goals: notes`, `### targets: folders`, `### deadlines: notes and folders`)** | `ws-structure.md` (`stores.ts:141-167, 328-357`) | Word-Smith stores note targets, flags (`draft`, `revise`, `done`, `outline`, `blocked`), folder targets, and deadlines here — **not** in YAML frontmatter. |
| **Outline Layer (Synopsis, POV, Tags, Custom Properties)** | YAML frontmatter (`--- ... ---`) inside each `.md` file (`organizer-window.ts:1180-1218`) | Custom columns declared in `### columns: user` (e.g., `synopsis`, `pov`) plus `tags` live in each note's YAML frontmatter. |
| **Prose Layer (Main Text)** | Markdown body below the closing `---` | Shown in the **Prose Editor** with the frontmatter hidden, so you draft clean prose. |

> [!TIP]
> **Multi-project sync note:** Because `Word-Smith/ws-structure.md` is vault-wide, if you sync individual project folders to separate GitHub repos, a small Mac sync hook (or syncing a sparse vault repo that includes `Word-Smith/ws-structure.md` + your active project folder) keeps the X4's order, targets, and flags in sync with Word-Smith.

### 3.4. The Index Cache (`.pocketscribe/index.json`) Explained

**The problem it solves.** To draw the Outliner, the X4 needs the title, synopsis, status and word count of every scene. Without a cache, opening the Outliner means: open each `.md` file on the SD card, read it, find the frontmatter, parse it, count the words of the prose, close it. On an ESP32 reading a FAT-formatted SD card over SPI, each file open/read/close costs a few milliseconds, and counting words means reading the **whole** file, not just the top. For a novel with ~80 scene files that adds up to an estimated **0.5 to 2 seconds of frozen screen** every time you open the Outliner or Binder (estimate, to be measured on hardware in Phase 4).

**What the cache is.** A single small file per project that stores, for every `.md` file:

```json
{
  "Manuscript/01_Act_One/The_Letter.md": {
    "mtime": 1765459200,
    "size": 10842,
    "title": "The Letter",
    "synopsis": "She reads the forged telegram and realises her brother never boarded.",
    "status": "Draft",
    "target": 2000,
    "words": 1840,
    "body_offset": 212
  }
}
```

`body_offset` is the byte position where the prose starts (after the frontmatter), so opening a file in the editor can skip straight to the prose.

**How it stays correct.**

1. **On boot / project open:** read `index.json` once (one file, a few KB). The Outliner renders immediately from it.
2. **On save of a file on the X4:** update only that file's entry (deferred, see 1.3).
3. **After a Git pull:** the sync engine already knows exactly which files changed, so only those entries are re-parsed.
4. **Safety check:** if a file's `mtime` or `size` differs from the cached values (e.g. the SD card was edited on a computer), that entry is re-parsed lazily.
5. **If the cache is missing or corrupt:** it is rebuilt once in the background with a progress note; nothing is lost because the `.md` files are always the source of truth.

**Why it is excluded from Git.** It is derived data that can always be rebuilt, it is specific to the X4, and keeping it out of Git means it can never cause a merge conflict with your desktop.

### 3.5. Using Research Notes While Drafting (Pinned Reference)

There are no clickable links on the X4. Research, character and place notes are brought into view with the keyboard only:

1. Press `Alt+P` to open a **quick file picker** (type a few letters, e.g. `ele` for `Research/Characters/Elena.md`, then `Enter`).
2. The file opens in the **secondary pane** and stays there while you move between scenes in the main pane.
3. Press `Alt+P` again to swap to another file; the last few pinned files are offered first.
4. Press `Ctrl+Tab` to move the cursor into the secondary pane (e.g. to add a note to your research file), and `Ctrl+Tab` again to return to the prose.

---

## 4. Xteink X4 Screen Mockups (800×480 E-Ink)

At 800×480, a comfortable font yields roughly **55–65 characters wide by 20–24 lines tall** in landscape.

### A. Binder (`Alt+B`)
Overlays the screen to navigate folders and open files. `Enter` opens the selected file and closes the Binder. Press **`Tab`** (or `Alt+O`) to flip straight into the Outliner for the highlighted folder, or `Esc` to close.

```text
+----------------------------------------------------------+
| BINDER: MyNovel                   [Manuscript: 14,230w]  |
+----------------------------------------------------------+
| v Manuscript/                                 [14,230w]  |
|   v 01_Act_One/                                [6,410w]  |
|       The Arrival             [Revised]        [2,150w]  |
|     > The Letter              [Draft]          [1,840w]  |  <- cursor
|       The Departure           [Outline]          [320w]  |
|   > 02_Act_Two/                                [7,820w]  |
| v Research/                                      [950w]  |
|   > Characters/                                          |
|   > Places/                                              |
| > Front_and_Back_Matter/                                 |
+----------------------------------------------------------+
| [Enter] Open  [Tab/Alt+O] Outliner  [Esc] Close          |
+----------------------------------------------------------+
```

### B. Outliner (`Alt+O`)
Shows the manuscript in Word-Smith order with each scene's synopsis, so you can see the shape of the book and pick the next scene to draft. Press **`Tab`** (or `Alt+B`) to flip back to the Binder on the same scene, or `Esc` to return to the Editor.

**Reordering on the X4:** select a scene and press `Alt+Up` / `Alt+Down` to move it. The new order is written back to `ws-structure.md` atomically when you close the Outliner, preserving both `<!-- wordsmith:structure:start/end -->` markers and all untouched sections.

```text
Landscape (800x480)                                        Vertical (480x800)
+--------------------------------------------------+       +------------------------------------+
| OUTLINER: Manuscript / 01_Act_One  [Goal: 10k w] |       | OUTLINER: 01_Act_One     [10k w]   |
+--------------------------------------------------+       +------------------------------------+
| The Arrival             [Revised]   2,150/2,000w |       | The Arrival     [Rev] 2,150/2,000w |
|    Elena reaches the station in heavy rain;      |       |   Elena reaches the station in     |
|    finds the locked locker empty.                |       |   heavy rain; finds the locked     |
|--------------------------------------------------|       |   locker empty.                    |
| > The Letter            [Draft]     1,840/2,000w |       |------------------------------------|
|    She reads the forged telegram at the cafe and |       | > The Letter    [Drf] 1,840/2,000w |
|    realizes her brother never boarded the train. |       |   She reads the forged telegram    |
|--------------------------------------------------|       |   at the cafe and realizes her     |
| The Departure           [Outline]     320/1,500w |       |   brother never boarded the train. |
|    Confronts the stationmaster; buys ticket.     |       |------------------------------------|
+--------------------------------------------------+       | The Departure   [Out]   320/1,500w |
| [Ent] Open [Tab] Binder [Alt+Up/Dn] Move         |       |   Confronts the stationmaster;     |
| [E] Synopsis  [S] Flag                           |       |   buys a ticket north.             |
+--------------------------------------------------+       +------------------------------------+
                                                           | [Ent] Open [Tab] Binder          |
                                                           | [Alt+Up/Dn] Move [E] Syn [S] Flg |
                                                           +------------------------------------+
```

### C. Drafting with a Secondary Pane

- **Main pane:** always the active prose file.
- **Secondary pane:** one of two modes:
  1. **Inspector (default):** shows the **frontmatter of the file open in the main pane**: synopsis, status, target, and any other properties you defined in Word-Smith, rendered as a simple list. It follows the main pane automatically when you switch scenes. Nothing more, nothing less.
  2. **Pinned Reference:** any other file you chose with `Alt+P` (see 3.5), e.g. a character sheet or your reading notes. It stays put while you switch scenes.

**Split ratio:** reuses Draftling's verified split options (`editor_ui.cpp:2847-2851, 3044-3054`): **50/50** (`Ctrl+2`), **2/3 : 1/3** (`Ctrl+3`), and **1/3 : 2/3** (`Ctrl+3` again), switchable per project and remembered in `config.json`. The split runs along the screen's long edge: side by side in landscape, stacked in portrait.

```text
Landscape 2/3 : 1/3 (Inspector)                    Vertical 50/50 (Pinned Reference)
+----------------------------------+-----------+   +------------------------------------+
| The Letter [Draft]  1,840/2,000  | INSPECTOR |   | PINNED: Research/Characters/Elena  |
+----------------------------------+-----------+   +------------------------------------+
| The rain drummed against the     | synopsis: |   | Elena Brandt, 34. Telegraph clerk  |
| cafe window as Elena unfolded    | Reads the |   | in Graz. Brother: Max (missing).   |
| the damp telegram.               | forged    |   | Carries her father's brass compass.|
|                                  | telegram. |   | Speaks German, Hungarian.          |
| "STOP. DO NOT COME TO VIENNA."   |           |   |                                    |
|                                  | status:   |   +------------------------------------+
| She traced the ink stamp at the  | Draft     |   | The Letter [Draft]  1,840/2,000    |
| bottom. The date was wrong, off  |           |   +------------------------------------+
| by three days, and the clerk's   | target:   |   | The rain drummed against the cafe  |
| initials were missing.           | 2000      |   | window as Elena unfolded the damp  |
|                                  |           |   | telegram.                          |
+----------------------------------+-----------+   |                                    |
| [Ctrl+Tab] Pane [Alt+P] Pin [Ctrl+1] Zen     |   | "STOP. DO NOT COME TO VIENNA."     |
+----------------------------------------------+   +------------------------------------+
                                                   | [Ctrl+Tab] Pane [Ctrl+1] Zen       |
                                                   +------------------------------------+
```

### D. Focus / Zen Mode (`Ctrl+1`)
Single pane, all bars hidden while typing. This is the fastest mode and the default for drafting.

```text
Landscape (800x480)                                Vertical (480x800)
+----------------------------------------------+   +------------------------------------+
|                                              |   |                                    |
|   The rain drummed against the cafe window   |   |   The rain drummed against the     |
|   as Elena unfolded the damp telegram.       |   |   cafe window as Elena unfolded    |
|                                              |   |   the damp telegram.               |
|   "STOP. DO NOT COME TO VIENNA."             |   |                                    |
|                                              |   |   "STOP. DO NOT COME TO VIENNA."   |
|   She traced the ink stamp at the bottom.    |   |                                    |
|   The date was wrong, off by three days,     |   |   She traced the ink stamp at the  |
|   and the clerk's initials were missing.     |   |   bottom. The date was wrong, off  |
|                                              |   |   by three days, and the clerk's   |
+----------------------------------------------+   |   initials were missing.           |
                                                   +------------------------------------+
```

### E. Sleep Stats Screen (Deep Sleep)
Upstream Draftling wipes the panel to blank white before deep sleep (`pre_sleep_autosave()`, `main.cpp:254-255`). PocketScribe replaces that blank wipe with a minimalist **white-background writing stats screen** (white background is healthier for e-paper held indefinitely in deep sleep, `main.cpp:234-236`), rendered once via `display_full_refresh()` right before `display_deep_sleep_prepare()`:

- **Data sources (zero extra SD scans):** pulls directly from `.pocketscribe/index.json`, `ws-structure.md` folder targets, session word delta, last Git sync timestamp, and battery percentage.
- **Zero impact on typing latency:** runs exclusively inside `pre_sleep_autosave()` after all open documents are saved.

```text
Landscape (800x480)                                Vertical (480x800)
+----------------------------------------------+   +------------------------------------+
|                                              |   |                                    |
|   POCKETSCRIBE                         84%    |   |   POCKETSCRIBE                84%   |
|   ----------------------------------------   |   |   ------------------------------   |
|                                              |   |                                    |
|   MyNovel                                    |   |   MyNovel                          |
|   Last scene: The Letter [Draft]             |   |   Last scene: The Letter           |
|                                              |   |                                    |
|   MANUSCRIPT   14,230 / 80,000 words  (18%)  |   |   MANUSCRIPT                       |
|   [######..............................]     |   |   14,230 / 80,000 words (18%)      |
|                                              |   |   [#####.......................]   |
|   This session: +640 words                   |   |                                    |
|   Last synced:  Today 21:40                  |   |   This session: +640 words         |
|                                              |   |   Last synced:  Today 21:40        |
|                                              |   |                                    |
|   Press power to wake                        |   |   Press power to wake              |
|                                              |   |                                    |
+----------------------------------------------+   +------------------------------------+
```

---

## 5. Navigation & Workflow State Machine

Every transition is keyboard-driven:

```mermaid
stateDiagram-v2
    [*] --> Home: Boot
    Home --> FocusEditor: Enter (open project, resume last file)
    FocusEditor --> Split: Ctrl+2 (50/50) or Ctrl+3 (2/3:1/3)
    Split --> FocusEditor: Ctrl+1 (hide secondary pane)
    Split --> Split: Alt+P (pick file to pin)

    FocusEditor --> Binder: Alt+B
    Split --> Binder: Alt+B
    Binder --> FocusEditor: Enter (open file) or Esc
    Binder --> Outliner: Tab or Alt+O

    FocusEditor --> Outliner: Alt+O
    Split --> Outliner: Alt+O
    Outliner --> Binder: Tab or Alt+B
    Outliner --> FocusEditor: Enter (draft selected scene) or Esc

    FocusEditor --> SleepStats: Ctrl+P or Idle Timeout
    Split --> SleepStats: Ctrl+P or Idle Timeout
```

> [!NOTE]
> **No compile on the X4.** Compiling the manuscript (DOCX, EPUB, PDF) is done on the desktop with Word-Smith. The X4 only drafts, edits and syncs `.md` files.

---

## 6. Deep-Dive: `clackups/draftling` Codebase & Fork Architecture

> [!NOTE]
> **Verified against upstream source repositories (2026-12-11):** All findings in Sections 3, 6, 7, and 8 have been verified directly against [`clackups/draftling`](https://github.com/clackups/draftling), [`arussellturner/XType`](https://github.com/arussellturner/XType), and [`Sadsnake1/word-smith`](https://github.com/Sadsnake1/word-smith) with exact `file:line` citations.

An inspection of the `clackups/draftling` repository (MIT License) reveals a clean, multi-platform C/C++ codebase built on **ESP-IDF v6.1+** and **LVGL v9**, with a few critical constraints that directly shape how our fork should be built.

### 6.1. Repository & Build Topology

Draftling compiles the **exact same core C/C++ components** (`components/editor`, `components/sd_card`, `components/git_sync`, `components/fonts`, `components/kb_layout`, `components/ime`) across four targets:

```text
draftling/
├── firmware/                   # ESP-IDF v6.1+ firmware (all hardware boards)
│   ├── CMakePresets.json       # Presets: xteink_x4_pro, xteink_x4_classic, etc.
│   ├── sdkconfig.defaults.xteink_x4_{pro,classic}  # ESP32-S3, TinyUSB MSC+CDC, dual-OTA
│   ├── partitions_xteink_x4_{pro,classic}.csv      # Keeps otadata so stock/Crosspoint stay flashable
│   ├── main/
│   │   ├── main.cpp            # app_main() subsystem init + pre_sleep_autosave()
│   │   └── boards/xteink_x4_{pro,classic}.h        # Pin maps & display config
│   └── components/
│       ├── editor/             # Core text engine, parsers, projects, and LVGL UI
│       │   ├── editor.cpp      # 86.7 KB (2.5k lines): Gap-buffer engine, 2-doc pool (EDITOR_MAX_DOCS=2), undo
│       │   ├── editor_ui.cpp   # 768 KB (19.1k lines): Monolithic LVGL UI, panes, file browser, menus
│       │   ├── projects.cpp    # 13.9 KB: Flat project folders (/sdcard/<project>), .project.meta
│       │   ├── md_parser.cpp / md_editor.cpp           # Markdown parsing & editing hooks
│       │   ├── fountain_parser.cpp / fountain_editor.cpp # Fountain screenplay hooks + autocomplete
│       │   ├── epub.cpp / book_image.cpp               # Read-only EPUB reader
│       │   └── test/           # Host-side ASan unit tests (undo, epub, book_image)
│       ├── sd_card/sd_card.cpp # ~36 KB: FAT/VFS file + directory + tree-delete ops
│       └── git_sync/           # Native smart-HTTP Git client (git_sync.cpp, git_odb.c, git_merge.c)
├── linux/                      # Native desktop app (Wayland/X11) — compiles firmware components unchanged
├── web_client/                 # Emscripten/WASM browser app (OPFS storage + real git_sync)
└── online_demo/                # Lightweight WASM demo
```

> [!TIP]
> **Fast Iteration Advantage:** Because `linux/` and `web_client/` compile `components/editor/` unchanged against LVGL 9.6, we can develop and test the entire Scrivener-lite UI at `800×480` and `480×800` on a desktop machine in seconds, and only flash the Xteink X4 for hardware/E-Ink verification.

---

### 6.2. Three Critical Upstream Constraints Found in the Code

Inspecting the actual source uncovered three major constraints that any clean fork must design around:

#### 1. `components/git_sync/` Is Flat-Only (Must Be Extended for Obsidian Folders)
In upstream `git_sync.cpp`, the working-tree scanner (`is_doc()`) only tracks **flat** `*.md`, `*.fountain`, and `*.txt` files directly inside `/sdcard/<project>/`. `git_merge.c` performs a flat three-way tree merge and does not walk subdirectories.

Because Obsidian + Word-Smith projects use nested, **user-defined** folders (any names, any depth, e.g. `Manuscript/`, `Research/Characters/`) plus `ws-structure.md`:
- **Selected Architecture (Nested Tree Sync — ~1–2 days):** `git_odb.c` **already implements** nested tree sorting (`git_tree_write`, `:681-707`), recursive object walking (`walk_tree_objects`, `:1031-1035`), and subtree path splicing (`splice_rec`, `:709-765`). Only ~4 functions need recursion: `build_worktree_subtree()`, checkout, and status in `git_sync.cpp`, plus `git_merge_trees_flat()` in `git_merge.c` (verifiable immediately via `firmware/components/git_sync/test/host/run.sh`).
- **Markdown only & Binary Size Budget:** Restrict `is_doc()` (`git_sync.cpp:229-235`) to `*.md` (including `ws-structure.md`). Removing `.fountain` and `.txt` touches only 10 lines in `editor_ui.cpp` and 2 lines in `editor.cpp`; removing `epub`/`book_image` touches 33 lines in `editor_ui.cpp` and 16 in `editor.cpp`.
  - *Actual binary savings:* Removing `.fountain` + `epub`/`book_jpeg` trims roughly a few tens to ~100 KB of `.text`/`.rodata` (and removes menu clutter).
  - *Does it need to be reduced further?* Probably not—an English/Latin ESP32-S3 Draftling build typically sits well under the **6.25 MB** dual-boot `ota_1` slot budget (to be verified with `idf.py size` on first build).
  - *Bigger levers (later executed in `RD-023` / `v0.17.0`):* The largest binary contributors in upstream [`clackups/draftling`](https://github.com/clackups/draftling) (`firmware/components/`) were unused **language font subsets** (`components/fonts/CMakeLists.txt`: Cyrillic, Hebrew, CJK, Tamil/Indic, extra font sizes), **`wifi_file_server`** (120 KB src), **`kermit`** (72 KB src), and **`usb_msc`**, plus `-Os` (`CONFIG_COMPILER_OPTIMIZATION_SIZE=y`).

#### 2. `editor_ui.cpp` Is a 19,153-Line Monolith (~768 KB)
All screens, panes (`s_panes[2]`), overlays, file browser, and key handlers currently live inside `components/editor/editor_ui.cpp`.
- **Fork Strategy:** Do **not** bloat `editor_ui.cpp` further or scatter changes across it. Keep all new Scrivener logic in isolated sibling modules (`frontmatter.cpp`, `ws_structure.cpp`, `binder_ui.cpp`, `outliner_ui.cpp`, `inspector_ui.cpp`) and expose a thin hook interface into `editor_ui.cpp`. This keeps rebasing upstream Draftling fixes (new boards, E-Ink waveform tweaks, BLE fixes) painless.

#### 3. Existing Keybinding Collisions & Document Pool Limits
Reading `editor_ui.cpp`'s `help_common_rows()` reveals that several shortcuts from our initial sketch are **already taken** by upstream Draftling:

| Shortcut | Already Used by Upstream Draftling | Fork Replacement (Conflict-Free) |
| :--- | :--- | :--- |
| `Ctrl+B` | Backlight / Brightness | **`Alt+B`** — Toggle Modal Binder |
| `Ctrl+L` | Switch Keyboard Layout | **`Alt+O`** — Toggle Outliner View |
| `Ctrl+P` | Sleep Now (`standby_enter_sleep`) | **`Alt+P`** — Pin / Unpin Secondary Pane |
| `Ctrl+T` | Writing Sprint (timer & word goal) | *Keep as-is!* Reuse `editor_doc_generation()` word-count hooks |
| *(New)* | — | **`Ctrl+I`** (or `Alt+N`) — Toggle Linked Inspector pane |

Also note: `editor.cpp` defines `#define EDITOR_MAX_DOCS 2` (`s_docs[2]`, reference-counted gap buffers). Because our UI shows at most **two open text documents at once** (Active Prose in `s_panes[0]` + Pinned Reference in `s_panes[1]`), **the existing 2-slot pool fits without increasing RAM pressure**—we only bump `EDITOR_MAX_DOCS` to `3` if we ever want a background scratchpad open simultaneously.

---

### 6.3. Modular Fork Layout & Integration Points

```mermaid
flowchart LR
    subgraph Upstream["Existing Draftling Core (Minimal Edits)"]
        E["editor.cpp (Gap Buffer, 2-Doc Pool)"]
        UI["editor_ui.cpp (s_panes[2], Key Router)"]
        P["projects.cpp (Project Homescreen)"]
        GS["git_sync/ (Extended Recursive Git)"]
    end

    subgraph Fork["New Fork Modules (components/editor/)"]
        FM["frontmatter.h / .cpp (YAML Parser/Writer, Prose Split)"]
        WS["ws_structure.cpp (ws-structure.md Order + index.json Cache)"]
        BUI["binder_ui.cpp (Modal Folder/File Tree)"]
        OUI["outliner_ui.cpp (Title + Frontmatter Synopsis + Status)"]
        IUI["inspector_ui.cpp (Frontmatter Inspector + Pinned Ref Toggle)"]
    end

    UI -->|Hooks: Alt+B, Alt+O, Ctrl+I, Alt+P| BUI
    UI --> OUI
    UI --> IUI
    UI -->|On scene open in pane 0| IUI
    BUI --> WS
    OUI --> WS
    OUI --> FM
    IUI --> FM
    IUI -->|Loads Pinned Ref in pane 1| E
    WS -->|Reads/writes ws-structure.md & nested .md| P
    P -->|Recursive sync| GS
```

#### Exact Files to Add / Touch
1. **New files in `firmware/components/editor/`:**
   - `private_include/frontmatter.h` & `frontmatter.cpp`: Lightweight YAML frontmatter parser/serializer (`synopsis`, `status`, `target`, `refs`) and prose-body offset splitter (so the editor only displays/edits prose below `---`).
   - `private_include/ws_structure.h` & `ws_structure.cpp`: Parses Word-Smith's `ws-structure.md` for custom ordering, walks nested Obsidian folders (`Manuscript/`, `Research/`, etc.), and maintains `.pocketscribe/index.json` cache.
   - `binder_ui.cpp`: Modal Binder LVGL screen/overlay (`Alt+B`), displaying nested Obsidian project folders and files.
   - `outliner_ui.cpp`: Outliner LVGL list (`Alt+O`) supporting landscape (`800×480`) and portrait (`480×800`) wrapping, inline YAML synopsis editing (`E`), and status cycling (`S`).
   - `inspector_ui.cpp`: Drives `s_panes[1]` in Linked Inspector (showing active scene's YAML frontmatter) vs. Pinned Reference mode (`Ctrl+I`, `Alt+P`).
2. **Minimal hooks in existing files:**
   - `components/editor/CMakeLists.txt`: Register the new `.cpp` files (`linux/draftling.mk:82-83` and `web_client/client.mk:75-90` already auto-include `$(wildcard $(COMPONENTS)/editor/*.cpp)`).
   - `components/editor/editor_ui.cpp`: Add key dispatch hooks (`Alt+B`, `Alt+O`, `Ctrl+I`, `Alt+P`), frontmatter-offset hiding in the prose editor, and a callback when `s_panes[0]` loads a new document.
   - `components/editor/projects.cpp`: Render the **Project Homescreen** (labeled Obsidian projects + selective sync status) and hide `.pocketscribe/` and `ws-structure.md` from the prose file list.
   - `components/git_sync/` (`git_sync.cpp`, `git_odb.c`, `git_merge.c`): Extend working-tree scanner and 3-way merge to support nested subdirectories.

---

### 6.4. Phased Build & Verification Roadmap

1. **Phase 1 — Word-Smith & Frontmatter Data Layer + Recursive Git Tests (No Hardware Needed):**
   - Implement `frontmatter.cpp` and `ws_structure.cpp` with `.pocketscribe/index.json` caching.
   - Extend `git_sync` for nested subdirectories and verify via host tests (`firmware/components/git_sync/test/host/run.sh`).
2. **Phase 2 — Project Homescreen, Binder & Outliner UI on Linux/Web Simulator:**
   - Build `projects.cpp` Homescreen, `binder_ui.cpp`, and `outliner_ui.cpp` and test via `make` in `linux/` or `web_client/` at both `800×480` and `480×800` window sizes.
3. **Phase 3 — Linked Inspector & Pinned References:**
   - Hook `inspector_ui.cpp` into `s_panes[1]`, reusing `editor_doc_acquire()` for the pinned file chosen via the `Alt+P` quick picker.
4. **Phase 4 — Xteink X4 v2 Hardware Bring-Up, Dual-Boot & SPI Tuning:**
   - Cross-check `boards/xteink_x4_classic.h` (marked untested on physical hardware at `:24`) against XType's verified `[env:x4c]` pin map (`XType/platformio.ini:89-98`).
   - Benchmark Draftling's built-in `epd_ssd1677_quick.cpp` / `epd_uc8179_quick.cpp` on hardware; bump windowed SPI clock from 5 MHz toward 20 MHz for small dirty rects if needed.
   - Align partition table to CrossPoint's exact offsets (`otadata` at `0xE000`, `ota_0`/`ota_1` 6.25 MB) and port XType's direct `BootRecord` `otadata` slot switcher (`XType/src/Hw.cpp:2280-2398`).

---

## 7. Firmware Base Comparison: `Draftling` vs. `XType` (Verified Audit Summary)

A verified audit of [`clackups/draftling`](https://github.com/clackups/draftling) (ESP-IDF v6.1+ / LVGL 9.6, ESP32-S3) and [`arussellturner/XType`](https://github.com/arussellturner/XType) (PlatformIO / Arduino / `xcore::Canvas`, ESP32-C3 & ESP32-S3) resolved the base-repo decision:

### 7.1. Display Driver & Typing Speed (Verified)
Upstream Draftling **already ported XType's quick-refresh driver** (`epd_ssd1677_quick.cpp`, 510 L; `epd_uc8179_quick.cpp`, 321 L) and enables it **by default** (`Kconfig.projbuild:1319-1378`, `display_xteink_epd.cpp:995-1014`).

| Dimension | `clackups/draftling` (Verified Default Path) | `arussellturner/XType` (`src/Hw.cpp`) |
| :--- | :--- | :--- |
| **SPI Transfer Scope** | `epd_ssd1677_quick.cpp:303-324, 477-479` computes the exact dirty rectangle and sends **only the changed window** (standard fallback `ssd1677_display_fast()` is only hit if fast refresh is disabled or on `UC8279`). | `epdQuickUpdate()` (`Hw.cpp:430-454`) / `uc8179QuickUpdate()` (`:727-757`) sends only dirty windows (splits up to 4 rects on UC8179). |
| **SPI Clock** | `5 MHz` (`XTEINK_SPI_CLOCK_HZ`, `display_xteink_epd.cpp:110`). | `20 MHz` on X4 SSD1677 (`Hw.cpp:40-48`). |
| **Waveform / LUT & Rails** | Ported from XType (`LUT_TYPE` 4 frames = 80 ms, `LUT_TYPE_HOLD` every 8 updates, `LUT_SETTLE` at 600 ms, `VCOM=0x30`, rails off at 1500 ms, deep sleep at 2500 ms). | Original reference (~86–97 ms measured), plus `BUSY` CPU frequency scaling (`Hw.cpp:179-198`). |
| **Cursor Blink** | **Already disabled on all EPD targets** (`editor_ui.cpp:3210-3226, 17925-17930`). | Static caret (no blink timer, `Editor.cpp:1669-1674`) + `Cmd/Ctrl+H` hide-while-typing. |

> [!IMPORTANT]
> **2-Pane Performance Principle:** Having a second static pane (Linked Inspector or Pinned Reference) costs **0 ms** per keystroke on E-Ink because the dirty-rect window only covers the changed lines in the active typing pane.

### 7.2. Hardware, Storage & Sync Comparison
- **Target Hardware (Xteink X4 v2 / Classic):** Both Draftling (`sdkconfig.defaults.xteink_x4_classic:4`) and XType (`[env:x4c]`, `platformio.ini:89-98`) confirm X4 v2 is **ESP32-S3 with 16 MB flash + 8 MB OPI PSRAM** (only X4 v1 is ESP32-C3). The 8 MB PSRAM gives Draftling + LVGL + 2 panes + `index.json` ample headroom.
- **`XType`** (`src/Storage.h`, `src/Drive.cpp`): PlatformIO + Arduino + `SdFat`, flat `/XType/notes/*.rtf` with inline control codes, one-way Google Drive OAuth upload, no folders, single `Editor` instance.
- **`Draftling`** (`components/git_sync/`): Pure-C smart-HTTP Git client (5,454 L, zero LVGL/editor deps, host ASan test harness against real `git http-backend`). Extending it to nested dirs takes **~1–2 days**; porting it to XType's Arduino/`SdFat` (no POSIX VFS) takes **~1–2 weeks**.

### 7.3. Selected Path: **Path A (`Draftling` Base + Surgical `XType` Ports)**

| Path | Base Repo | What We Keep | What We Port / Build | Verdict |
| :--- | :--- | :--- | :--- | :--- |
| **Path A *(Recommended)*** | `clackups/draftling` | Already-ported XType quick EPD driver (`SSD1677`/`UC8179`), no cursor blink, native `.md`, 2-pane splits (`50/50`, `2/3:1/3`), `git_sync` (~1–2d to recurse), Linux/WASM simulators, ESP32-S3 X4 v2 target. | Port CrossPoint-aligned `partitions_dual.csv` + direct `BootRecord` `otadata` switcher (`XType/src/Hw.cpp:2280-2398`), verify X4 v2 pin map & 20 MHz windowed SPI, add Word-Smith/frontmatter modules. | **Winner:** Fastest path to XType-class speed + Obsidian Git sync + 2-pane UX with lowest engineering risk. |
| **Path B *(XType-First)*** | `arussellturner/XType` | XType's minimal `xcore::Canvas`, `Hw.cpp`, `emu/` simulator, and CrossPoint dual-boot. | Strip `.rtf`/inline formatting back to `.md`, build 2-pane + Binder + Outliner from scratch, and spend 1–2 weeks porting POSIX/ESP-IDF `git_sync` to Arduino/`SdFat`. | Only needed if we also had to target RAM-starved ESP32-C3 X4 v1 hardware. |

---

## 8. Dual-Boot (`ota_0` / `ota_1` / `otadata`) & UI Guardrails

### 8.1. Dual-Boot Alongside CrossPoint / CrossInk (Verified Partition Mismatch!)
- **Critical Partition Alignment:** Draftling's stock `partitions_xteink_x4_{classic,pro}.csv` puts `otadata` at `0xd000` and `ota_1` at `0x800000` (7.94 MiB slots), whereas **CrossPoint / XType (`XType/partitions_dual.csv:13-18`)** puts:
  - `nvs` at `0x9000` (20 KB)
  - `otadata` at **`0xE000`** (8 KB)
  - `ota_0` at `0x10000` (**6.25 MB**, e.g. PocketScribe or CrossPoint)
  - `ota_1` at **`0x650000`** (**6.25 MB**, partner OS)
  - **Action:** PocketScribe's X4 partition table MUST adopt CrossPoint/XType's exact offsets (`0xE000`, `0x10000`, `0x650000`) so dual-booting alongside CrossPoint/CrossInk works cleanly without clobbering slots.
- **In-App Slot Switching (Port from `XType/src/Hw.cpp:2280-2398`):** Add a `Switch to Reader / Other OS` menu action that flushes open buffers (`pre_sleep_autosave()`), validates the partner slot (`0xE9` + `0xABCD5432` app descriptor magic), writes a CRC32-verified `BootRecord` to the inactive `otadata` 4 KB sector (bypassing `esp_ota_set_boot_partition()`, whose image check fails on Xteink bootloaders), and calls `esp_restart()`.
- **X4 Bootloader Gotchas:**
  1. Call `esp_ota_mark_app_valid_cancel_rollback()` on startup so SD/OTA-flashed slots do not trigger rollback loops.
  2. Keep the firmware binary well within the **6.25 MB** `ota_0`/`ota_1` slot budget (dropping `.fountain` and `epub` helps).

### 8.2. X4 UI Capabilities & Constraints (800×480 / 480×800 E-Ink)
- **Works Well:** Asymmetric 2-pane splits (e.g., 65/35 Landscape, 2/3 + 1/3 Vertical), modal Binder tree (`Alt+B`), Outliner (`Alt+O`), 2-column index-card grid in Landscape, fuzzy quick-switcher, X4 Classic keyboard/button focus groups + X4 Pro touch parity, and single-image reference viewing (`book_image.cpp`).
- **Avoid:** 3+ permanent columns, smooth/kinetic scrolling or animations (use instant snaps and stepped pagination), pan-and-zoom canvases, and >2–3 simultaneous open text buffers.

### 8.3. Governance & Spec Decisions
- **Conflict-Free Spec Lock-In:** Sections 1–4 illustrate the conceptual UX; implementation follows Section 6 (**Word-Smith native `ws-structure.md` + YAML frontmatter + nested Obsidian folders**, recursive `git_sync`, and conflict-free keybindings).
- **SSOT Documentation:** Product strategy, roadmap, active user stories, backlog, and release history are maintained under `Documentation/` (`strategy.md`, `roadmap.md`, `backlog.md`, `releases.md`, `pm-data.json`) alongside contributor guidelines in `CONTRIBUTING.md`.

---

## 9. Licensing & Upstream Credits

PocketScribe is released under the **MIT License** (see `LICENSE` and `README.md`) and preserves upstream copyright and license notices:
- **`clackups/draftling`** (MIT, `Copyright (c) 2025 clackups`) — primary firmware base (ESP-IDF / LVGL editor, gap buffer, smart-HTTP Git sync, EPD quick refresh, simulators).
- **`arussellturner/XType`** (MIT, `Copyright (c) 2026 Russell Turner`) — origin of windowed E-Ink typing LUTs and CrossPoint-compatible dual-boot `otadata` slot switching.
- **`Sadsnake1/word-smith`** (MIT, `Copyright (c) 2026 Sadsnake1`) — format compatibility with `ws-structure.md` and YAML frontmatter (no code copied).

---

## 10. Pruned Upstream Draftling Components & Provenance (`RD-023`, `v0.17.0`)

PocketScribe is derived from **`clackups/draftling`** (MIT, `Copyright (c) 2025 clackups`), a multi-board, multi-script distraction-free writer firmware. To keep PocketScribe focused on the **Xteink X4 v2** (`ESP32-S3`, `800×480` E-Ink, Latin/Markdown + Obsidian/Word-Smith over GitHub) plus the **`web_client`** WASM and **`linux`** desktop simulators, `RD-023` (`v0.17.0`) pruned unused upstream components, fonts, boards, and dead UI paths—reducing tracked repo size from **24.02 MB → 5.22 MB** (-78.3%, 691 files / -296.5k lines) and `pocketscribe.bin` from **`0x3bf200` (40% free) → `0x3012d0` (52% free)** (~760 KB saved in `ota_0`).

Every pruned upstream component is recorded below for provenance and future reference:

| Category | Pruned Upstream `clackups/draftling` Assets / Components | Reason Removed & Future Notes |
| :--- | :--- | :--- |
| **Firmware Transfer & OTA Components** | `components/fw_update/`, `components/wifi_file_server/`, `components/kermit/`, `components/git_sync/draftbox.{c,h}`, `components/editor/draftling_logo.{c,h}`, `CONFIG_TINYUSB_CDC_ENABLED`, `CONFIG_LV_USE_QRCODE`, `CONFIG_LV_USE_LODEPNG`, `espressif/mdns` | Unreachable/dormant on PocketScribe (sync is GitHub Smart-HTTP + USB MSC). Eliminated dormant OTA (`F-01`/`F-07`) and file-server (`F-17`) surfaces. *Note: `CONFIG_LV_USE_QRCODE` can be re-enabled in `RD-018` for GitHub OAuth Device Flow.* |
| **Dead `editor_ui.cpp` Features** | EPUB book reader/TOC/renderer/session (`book_*`), Draftbox UI/task, Kermit serial sync UI, Wi-Fi File Server UI, Firmware Update UI/check, Fountain screenplay autocomplete (`s_sugg_*`), and 1-option `newfmt` picker (`F-26`) | PocketScribe is Markdown-only (`.md`) and delegates e-reading to dual-booted CrossPoint/CrossInk (`ota_1`). Removed ~3,230 LOC from `editor_ui.cpp`. |
| **Multi-Script Fonts, Shaping & IME** | `components/harfbuzz/`, `components/ime/`, `components/fonts/{beng,cjk,deva,tamil,telu}/`, `cjk_font.c`, `indic_font.c`, `tamil_font.c`, `lowres*.c`, `hires*_{9,22,26,30,34,38}.c`, `sdkconfig.defaults.lang_*`, `fonts/test/`, `fonts/tools/gen_{cjk,indic,tamil}_*.py`, `merge_cjk_fonts.py`, `LV_FONT_MONTSERRAT_{16,36}` | PocketScribe uses Lexend Deca (`14–30 px`) for prose, Montserrat (`18–32 px`) for headings/UI, and `hires` Hack slots `11/14/16/18` (`default` Latin/Cyrillic/Hebrew/Latin-Ext pack). Both `web_client` and `linux` now build with `PACK=default`. |
| **Unused LVGL Widgets & Examples** | `CONFIG_LV_BUILD_EXAMPLES=n`, `CONFIG_LV_BUILD_DEMOS=n`, and 27 unused LVGL widgets (`animimg`, `arc`, `arclabel`, `bar`, `buttonmatrix`, `calendar`, `canvas`, `chart`, `checkbox`, `dropdown`, `imagebutton`, `keyboard`, `led`, `line`, `menu`, `msgbox`, `roller`, `scale`, `slider`, `span`, `spinbox`, `spinner`, `switch`, `table`, `tabview`, `textarea`, `tileview`, `win`) | Only `obj`, `label`, `button`, `image`, and `list` are used across PocketScribe UI; disabling unused widgets/examples saves flash and ~500 compile units. |
| **Non-X4 Hardware Boards & Drivers** | `components/{fastepd,io_expander,power,touchscreen,usb_kbd,tab5_kbd,matrix_kbd}/`, `vroland/epdiy`, `espressif/m5stack_tab5`, `espressif/esp_hosted`, 15 non-X4 display drivers (`display_{epdiy,fastepd,h752,ili9341,ili9488,jd9365,m5paper,m5papers3,m5tab5,rlcd,st7701,st7789,st7796,uc8179,waveshare_epd}*`, `bl_ledc.h`, `rlcd_rgb565.h`, `epd_board_papers3.c`, `epdiy_idf_compat.h`), ~25 non-X4 `main/boards/*.h`, `sdkconfig.defaults.*`, `partitions*.csv`, `CMakePresets.json` presets, and ~4,125 LOC of non-X4 board bring-up in `main.cpp` | PocketScribe targets `xteink_x4_classic` (ESP32-S3 Xteink X4 v2), `web` (WASM simulator), and `linux` (desktop simulator). Mouse input in `web_client`/`linux` remains supported via `CONFIG_DRAFTLING_TOUCHSCREEN` without the ESP32 `touchscreen` component. |

---

## 11. Security Notes & Dual-Boot Trade-Offs

- **Secure Boot / Flash Encryption / NVS Encryption (`F-18`):** Disabled by design on the Xteink X4 v2 dual-boot build (`xteink_x4_classic`). Because PocketScribe shares flash and the `otadata`/`nvs` regions with unsigned companion e-reader firmware (`CrossPoint` / `CrossInk` in `ota_1`), burning eFuse keys for hardware Secure Boot or Flash Encryption would permanently prevent booting the companion app.
- **Compensating Controls (`US-074`–`US-076`):** Strict `https://` enforcement and userinfo redaction in `git_sync`, bond-only BLE auto-reconnect with explicit Pairing Mode and physical Numeric Comparison confirmation, `WIFI_AUTH_WPA2_PSK` + PMF for passworded APs, `/sdcard/wifi.cfg` removal on forget/reset (with explicit warning that SD drafts and project `git.cfg` remain unless manually removed), `mbedtls_platform_zeroize()` on in-RAM secrets, and `CONFIG_LOG_DEFAULT_LEVEL_WARN=y` on release builds.
