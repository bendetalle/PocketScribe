# 🚀 PocketScribe — Release Ledger

> Immutable chronological ledger of shipped SemVer builds (`vMAJOR.MINOR.PATCH`). Pre-commercial builds remain on `v0.x.x`.

---

## `v0.1.0` — Phase 1: Obsidian Word-Smith Data Model & Recursive Nested Git Sync (`RD-001`)
- **Date:** 2026-12-12
- **Initiative:** `RD-001` (`OKR-02.1`)
- **Stories Delivered:** `US-001`, `US-002`, `US-003`, `US-004`
- **Backlog Resolved:** `BL-001`, `BL-002`, `BL-003`
- **Highlights:**
  - Forked `clackups/draftling` base and stripped `.fountain`, `.txt`, and EPUB reader (`US-001`) for a lean Markdown-only core.
  - Added Word-Smith-safe YAML frontmatter parser/writer (`frontmatter.cpp`) with strict `---` fences (`BL-002`) and prose-offset splitting in `editor.cpp` (`US-002`).
  - Added Word-Smith `ws-structure.md` parser/atomic writer and incremental `.pocketscribe/index.json` cache (`ws_structure.cpp`), verified against the real-world `Sample Novel` fixture (`US-003`, `BL-003`).
  - Extended `git_sync` (`git_sync.cpp`, `git_merge.c`) for recursive nested Obsidian folders, 3-way directory merging, `.pocketscribe/` exclusion, and fast-forward `remoteref` tracking (`US-004`, `BL-001`).
  - Verified across 5 ASan/UBSan host test suites (`undo`, `projects`, `frontmatter`, `ws_structure`, and 15/15 `git_sync` tests).
