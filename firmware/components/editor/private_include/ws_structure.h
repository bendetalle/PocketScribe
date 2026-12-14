#pragma once

/* ws_structure.h -- Word-Smith ws-structure.md parser/atomic writer and
 * .pocketscribe/index.json incremental metadata cache (US-003 / BL-003).
 *
 * Verified against word-smith/src/plugin/stores.ts:
 *   - Preserves <!-- wordsmith:structure:start --> / <!-- wordsmith:structure:end -->
 *     markers and any user text outside them verbatim.
 *   - Matches paths by full vault-relative POSIX path, preserving spaces.
 *   - Never emits empty section headers (treated as deletion by Word-Smith).
 *   - Preserves all untouched sections verbatim on write-back.
 *   - Writes atomically via temp file + rename.
 */

#include <stddef.h>
#include <stdint.h>
#include <map>
#include <string>
#include <vector>

namespace pocketscribe {

struct WsRow {
    std::string path;
    bool        on = true; /* checkbox state for export sections */
    std::string note;      /* value after em-dash/en-dash (goals, targets, columns, etc.) */
    bool        is_checkbox = false;
};

struct WsSection {
    std::string        scope; /* text after "### " */
    std::vector<WsRow> rows;
    bool               dirty = false; /* modified by PocketScribe */
    /* Original raw lines inside this section (used to preserve untouched
     * sections verbatim on write-back). */
    std::vector<std::string> raw_lines;
};

struct WsStructureDoc {
    bool                   has_markers = false;
    bool                   legacy_export_markers = false;
    std::string            prefix_outside; /* user notes before start marker */
    std::string            suffix_outside; /* user notes after end marker */
    std::string            preamble;       /* Word-Smith intro text before first ### */
    std::vector<WsSection> sections;       /* preserves original section order */
};

struct WsNoteGoal {
    uint32_t    target = 0;
    std::string flag; /* draft, revise, done, outline, blocked, or empty */
};

/* Parse ws-structure.md content. */
WsStructureDoc ws_parse(const char *data, size_t len);
WsStructureDoc ws_load_file(const std::string &file_path);

/* Locate ws-structure.md for a project: checks <project>/ws-structure.md,
 * <project>/Word-Smith/ws-structure.md, and sibling <sd_root>/Word-Smith/ws-structure.md.
 * Sets *out_exists (if non-null) and *out_vault_wide (if non-null). */
std::string ws_find_structure_file(const std::string &project_root,
                                   bool *out_vault_wide = nullptr,
                                   bool *out_exists = nullptr);

/* Query helpers. */
std::vector<std::string> ws_get_order(const WsStructureDoc &doc, const std::string &folder_scope);
WsNoteGoal               ws_get_note_goal(const WsStructureDoc &doc, const std::string &vault_path);
uint32_t                 ws_get_folder_target(const WsStructureDoc &doc, const std::string &folder_path);
std::vector<std::string> ws_get_user_columns(const WsStructureDoc &doc);

/* Mutation helpers (marks affected section dirty for clean write-back). */
void ws_set_order(WsStructureDoc &doc, const std::string &folder_scope,
                  const std::vector<std::string> &ordered_paths);
bool ws_move_in_order(WsStructureDoc &doc, const std::string &folder_scope,
                      const std::string &item_path, int delta);
void ws_set_note_goal(WsStructureDoc &doc, const std::string &vault_path,
                      uint32_t target, const std::string &flag);

/* Serialize back to Markdown, preserving markers, outside text, and all
 * untouched sections verbatim. Never emits empty sections. */
std::string ws_serialize(const WsStructureDoc &doc);

/* Write atomically to disk (write <path>.tmp + rename). Returns true on success. */
bool ws_save_file_atomic(const WsStructureDoc &doc, const std::string &file_path);

/* ---- .pocketscribe/index.json incremental cache ---- */

struct IndexEntry {
    int64_t     mtime       = 0;
    uint64_t    size        = 0;
    std::string title;
    std::string synopsis;
    std::string status;
    uint32_t    target      = 0;
    uint32_t    words       = 0;
    uint32_t    body_offset = 0;
};

struct ProjectIndex {
    /* Keyed by project-relative POSIX path (e.g. "Manuscript/01_Act_One/The_Letter.md"). */
    std::map<std::string, IndexEntry> entries;
};

struct IndexRefreshStats {
    uint32_t total_files   = 0;
    uint32_t cached_hits   = 0;
    uint32_t reparsed      = 0;
    uint32_t removed       = 0;
};

/* Load .pocketscribe/index.json from project_root (returns empty index if missing/corrupt). */
ProjectIndex index_load(const std::string &project_root);

/* Save .pocketscribe/index.json atomically (creates .pocketscribe/ if needed). */
bool index_save(const std::string &project_root, const ProjectIndex &idx);

/* Walk project_root recursively for *.md files (skipping hidden dirs/files and
 * ws-structure.md), re-parsing ONLY files whose mtime or size changed.
 * vault_prefix is optional (e.g. "Sample Novel") when ws-structure.md keys are
 * prefixed by the project folder name. */
IndexRefreshStats index_refresh(const std::string &project_root,
                                ProjectIndex &idx,
                                const WsStructureDoc *ws_doc = nullptr,
                                const std::string &vault_prefix = "");

/* Update a single file's entry in the index (for deferred save on X4). */
bool index_update_file(const std::string &project_root,
                       const std::string &rel_path,
                       ProjectIndex &idx,
                       const WsStructureDoc *ws_doc = nullptr,
                       const std::string &vault_prefix = "");

} /* namespace pocketscribe */
