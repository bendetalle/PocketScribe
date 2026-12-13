#pragma once

/* project_config.h -- Per-project .pocketscribe/config.json persistence and
 * Minimalist Project Homescreen model (US-005).
 *
 * Each Obsidian project folder on the SD card (/sdcard/<project>/) stores
 * local X4-only settings in .pocketscribe/config.json (gitignored):
 *   - sync_enabled:      selective Git sync toggle (default: true)
 *   - label:             optional human-friendly display label
 *   - manuscript_folder: primary folder shown by Outliner (default: auto)
 *   - split_ratio:       "50/50", "2/3", or "1/3" (Phase 3 ready)
 *   - last_pinned_file:  project-relative path of last Alt+P pinned note
 */

#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

namespace pocketscribe {

struct ProjectConfig {
    bool        sync_enabled      = true;
    std::string label;             /* empty => display folder name */
    std::string manuscript_folder; /* e.g. "Manuscript" or "" for auto */
    std::string split_ratio       = "2/3";
    std::string last_pinned_file;
};

/* Load <project_root>/.pocketscribe/config.json.
 * Returns defaults if missing, unreadable, or malformed JSON. */
ProjectConfig project_config_load(const std::string &project_root);

/* Save <project_root>/.pocketscribe/config.json atomically via temp+rename.
 * Creates <project_root>/.pocketscribe/ if needed. */
bool project_config_save(const std::string &project_root, const ProjectConfig &cfg);

/* ---- Minimalist Project Homescreen model ---- */

struct HomeProjectRow {
    std::string name;              /* folder name on SD card */
    std::string label;             /* display label (defaults to name) */
    std::string root_path;         /* absolute path to project folder */
    uint32_t    doc_count      = 0;   /* recursive .md count (from index or scan) */
    uint64_t    total_words    = 0;   /* sum of cached word counts from index.json */
    bool        sync_enabled   = true;
    bool        git_configured = false; /* true if git.cfg has a non-empty repo_url */
    std::string manuscript_folder;
    std::string last_file;
};

enum class HomeAction {
    None,
    OpenProject,   /* Enter on selected project */
    ToggleSync,    /* Space / S toggled sync_enabled */
    Close,         /* Esc */
};

class HomeScreenModel {
public:
    /* Scan all valid project folders under sd_root (e.g. "/sdcard").
     * Uses .pocketscribe/config.json and .pocketscribe/index.json for instant
     * display without opening every .md file. */
    void refresh(const std::string &sd_root, const std::string &select_name = "");

    const std::vector<HomeProjectRow> &rows() const { return rows_; }
    size_t cursor() const { return cursor_; }
    bool   empty() const { return rows_.empty(); }

    const HomeProjectRow *selected() const;
    void move_cursor(int delta);

    /* Toggle sync_enabled on the selected project and persist atomically to
     * .pocketscribe/config.json. Returns true if toggled & saved. */
    bool toggle_selected_sync();

    /* Create a new Obsidian project folder under sd_root with default
     * .pocketscribe/config.json. Returns true on success. */
    static bool create_project(const std::string &sd_root, const std::string &name);

    /* Format a single homescreen row for an E-Ink display of `cols` characters
     * (landscape ~58 cols, portrait ~34 cols). */
    static std::string format_row(const HomeProjectRow &row, bool selected, int cols);

    /* Format header and footer hint lines for landscape or portrait. */
    static std::string format_header(size_t project_count, int cols);
    static std::string format_footer(int cols);

private:
    std::string                 sd_root_;
    std::vector<HomeProjectRow> rows_;
    size_t                      cursor_ = 0;
};

} /* namespace pocketscribe */
