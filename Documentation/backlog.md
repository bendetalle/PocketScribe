# 📋 PocketScribe — Active Sprint User Stories & Operational Backlog

---

## 🔥 Active Sprint User Stories (`NOW` — `RD-001`)

### `US-001` — Markdown-Only Firmware Base & Legacy Format Removal
- **Initiative:** `RD-001` | **Target KR:** `OKR-02.1` | **Status:** `To Do`
- **Narrative:** As a writer using Obsidian exclusively, I want PocketScribe to fork Draftling with `.fountain`, `.txt`, and the built-in EPUB reader cleanly removed, so that the firmware binary stays lean for the 6.25 MB dual-boot slot and the UI stays minimalist.
- **Acceptance Criteria:**
  - **Scenario: Clean Markdown-Only Build**
    - **Given** the forked Draftling firmware workspace
    - **When** `.fountain`, `.txt`, `epub.cpp`, `book_image.cpp`, and `book_jpeg.c` are removed from `components/editor` and `git_sync`'s `is_doc()`
    - **Then** the Linux simulator and host unit tests compile with zero errors and only `.md` files are listed or synced.

### `US-002` — YAML Frontmatter Splitter & Word-Smith Safe Writer
- **Initiative:** `RD-001` | **Target KR:** `OKR-02.1` | **Status:** `To Do`
- **Narrative:** As a writer outlining in Word-Smith, I want PocketScribe to parse and update YAML frontmatter (`synopsis`, `tags`, custom properties) while hiding the frontmatter block in the Prose Editor, so that I draft clean prose without ever breaking Word-Smith's word counts.
- **Acceptance Criteria:**
  - **Scenario: Prose Offset Hiding & Strict `---` Fence**
    - **Given** a Markdown scene starting with `---` YAML frontmatter on line 1
    - **When** `frontmatter.cpp` parses and writes back an edited `synopsis` property
    - **Then** the Prose Editor starts at `body_offset` below the closing `---`, preserves unknown keys verbatim, deletes cleared keys instead of writing empty strings, and always closes with `---` (never `...`).

### `US-003` — Word-Smith Structure Parser & Instant Index Cache
- **Initiative:** `RD-001` | **Target KR:** `OKR-02.1` | **Status:** `To Do`
- **Narrative:** As a writer organizing chapters in Word-Smith, I want PocketScribe to parse `ws-structure.md` (order, targets, flags, custom columns) and maintain `.pocketscribe/index.json`, so that opening the Binder or Outliner is instant without freezing the ESP32.
- **Acceptance Criteria:**
  - **Scenario: Real-World `Sample Novel` Fixture Round-Trip**
    - **Given** the real `Sample Novel` `ws-structure.md` fixture containing spaces in paths, nested paths under `### order: Sample Novel`, `### columns: user`, and `### goals: notes`
    - **When** `ws_structure.cpp` parses, reorders a scene, and writes back atomically
    - **Then** both `<!-- wordsmith:structure:start/end -->` markers and all untouched sections are preserved verbatim, no empty sections are emitted, and `.pocketscribe/index.json` updates only modified entries (verified under ASan host tests).

### `US-004` — Recursive Nested-Folder Git Sync & 3-Way Merge
- **Initiative:** `RD-001` | **Target KR:** `OKR-02.1` | **Status:** `To Do`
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
| **BL-001** | Upstream `git_sync` skips nested subdirectories | Sync Architecture | Critical | To Do | `RD-001` | `OKR-02.1` | `git_sync.cpp:254-330` and `git_merge.c:626-747` only track flat files; blocks 1:1 Obsidian folder syncing. |
| **BL-002** | YAML `...` closer breaks Word-Smith word counts | Data Integrity | High | To Do | `RD-001` | `OKR-02.1` | `word-smith/src/core/text-engine.ts:1506-1507` only closes frontmatter on `---`; writing `...` causes the entire scene to count as 0 words. |
| **BL-003** | Vault-wide `ws-structure.md` has spaces & nested `order:` paths | Data Integrity | High | To Do | `RD-001` | `OKR-02.1` | Real `Sample Novel` fixture showed spaces in filenames and subfolder paths directly under `### order: Sample Novel`; parser must match full vault-relative paths. |
| **BL-004** | Draftling partition table mismatches CrossPoint dual-boot offsets | Hardware / Dual-Boot | Critical | To Do | `RD-004` | `OKR-03.1` | Draftling uses `otadata` at `0xd000` (7.94 MiB slots) vs CrossPoint/XType `otadata` at `0xE000` (6.25 MiB slots at `0x10000` / `0x650000`). |
