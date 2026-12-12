# 📋 PocketScribe — Active Sprint User Stories & Operational Backlog

---

## 🔥 Active Sprint User Stories (`NOW`)

*No active sprint stories — ready to promote `RD-003` from `NEXT` and spec `US-009`+.*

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
| **BL-004** | Draftling partition table mismatches CrossPoint dual-boot offsets | Hardware / Dual-Boot | Critical | To Do | `RD-004` | `OKR-03.1` | Draftling uses `otadata` at `0xd000` (7.94 MiB slots) vs CrossPoint/XType `otadata` at `0xE000` (6.25 MiB slots at `0x10000` / `0x650000`). |
