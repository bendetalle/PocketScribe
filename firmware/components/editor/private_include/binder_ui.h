#pragma once

/* binder_ui.h -- Modal Folder/File Binder (Alt+B) model & formatting (US-006).
 *
 * Mirrors arbitrary-depth user-defined Obsidian folders, respects
 * ws-structure.md ordering with case-insensitive alphabetical fallback,
 * rolls up folder word counts directly from .pocketscribe/index.json,
 * and supports instant Tab / Alt+O flipping into the Scene Outliner.
 */

#include "ws_structure.h"

#include <stddef.h>
#include <stdint.h>
#include <set>
#include <string>
#include <vector>

namespace pocketscribe {

struct BinderRow {
    std::string rel_path;      /* project-relative POSIX path, e.g. "Manuscript/01_Act_One/The_Letter.md" */
    std::string name;          /* display name (folder name + '/' or scene title) */
    std::string parent_folder; /* parent folder rel_path ("" for project root) */
    bool        is_dir   = false;
    bool        expanded = false;
    int         depth    = 0;
    uint64_t    words    = 0;
    std::string status;        /* Word-Smith flag / status badge */
};

class BinderModel {
public:
    /* Load project binder from .pocketscribe/index.json + ws-structure.md +
     * directory layout. If active_file is non-empty, its ancestor folders are
     * expanded and the cursor is placed on it. */
    void load(const std::string &project_root,
              const std::string &project_name,
              const std::string &active_file = "");

    const std::string &project_root() const { return project_root_; }
    const std::string &project_name() const { return project_name_; }
    const std::string &ws_structure_path() const { return ws_path_; }
    uint64_t           total_words() const { return total_words_; }

    const std::vector<BinderRow> &rows() const { return rows_; }
    size_t cursor() const { return cursor_; }
    bool   empty() const { return rows_.empty(); }

    const BinderRow *selected() const;
    void move_cursor(int delta);

    /* Right arrow: expand collapsed folder, or step into first child. */
    void expand_selected();

    /* Left arrow: collapse expanded folder, or jump to parent folder. */
    void collapse_selected();

    /* Enter: toggles folder expand/collapse (returns false), or sets out_file
     * to the selected .md rel_path and returns true to open in Editor. */
    bool activate_selected(std::string &out_file);

    /* Expand all ancestors of rel_path and place cursor on it (used when
     * flipping back from Outliner via Tab / Alt+B). */
    bool select_path(const std::string &rel_path);

    /* Context passed when flipping to Outliner via Tab or Alt+O. */
    void outliner_context(std::string &out_folder, std::string &out_scene) const;

    /* Create a new .md file or subfolder inside the selected folder (or
     * project root) and select it. Returns true on success. */
    bool create_file(const std::string &title);
    bool create_folder(const std::string &name);

    /* List all destination folders in tree order ("" = project root first). */
    std::vector<std::string> list_folders() const;

    /* Move the currently selected .md file into dest_folder_rel ("" = root)
     * and select it. Returns false if no file selected, target exists, or
     * rename fails. */
    bool move_selected_file(const std::string &dest_folder_rel);
    bool delete_selected_file();

    /* Responsive E-Ink line formatting (landscape ~58 cols, portrait ~34 cols). */
    std::string format_header(int cols) const;
    std::string format_row(size_t idx, int cols) const;
    static std::string format_footer(int cols);

    /* Helper: locate ws-structure.md for a project (checks project root,
     * <project>/Word-Smith/, and sibling <sd_root>/Word-Smith/). */
    static std::string find_ws_structure(const std::string &project_root,
                                         bool *out_vault_wide = nullptr);

private:
    struct TreeNode {
        std::string           rel_path;
        std::string           raw_name;
        std::string           display_name;
        std::string           parent_folder;
        bool                  is_dir = false;
        uint64_t              words  = 0;
        int64_t               mtime  = 0;
        std::string           status;
        std::vector<TreeNode> children;
    };

    void scan_dirs(const std::string &abs_dir, const std::string &rel_dir,
                   TreeNode &parent, int depth);
    void sort_tree(TreeNode &node);
    uint64_t rollup_words(TreeNode &node);
    void rebuild_rows(const std::string &keep_path = "");
    void flatten(const TreeNode &node, int depth);
    void expand_ancestors(const std::string &rel_path);

    std::string            project_root_;
    std::string            project_name_;
    std::string            ws_path_;
    bool                   vault_wide_ws_ = false;
    WsStructureDoc         ws_doc_;
    ProjectIndex           index_;
    TreeNode               root_;
    std::set<std::string>  expanded_;
    std::vector<BinderRow> rows_;
    size_t                 cursor_      = 0;
    uint64_t               total_words_ = 0;
};

} /* namespace pocketscribe */
