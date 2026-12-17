#pragma once

/* outliner_ui.h -- Scene Outliner (Alt+O) model, atomic Word-Smith reordering,
 * inline synopsis/flag editing, and responsive card formatting (US-007).
 */

#include "ws_structure.h"

#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

namespace pocketscribe {

struct OutlinerItem {
    std::string rel_path; /* project-relative POSIX path */
    std::string ws_path;  /* path key in ws-structure.md */
    std::string title;
    std::string synopsis;
    std::string flag;     /* "", "outline", "draft", "revise", "done", "blocked" */
    uint32_t    words  = 0;
    uint32_t    target = 0;
};

class OutlinerModel {
public:
    /* Load scenes for folder_rel_path (empty => auto-resolve manuscript folder).
     * If select_scene is non-empty, places cursor on that scene. */
    void load(const std::string &project_root,
              const std::string &project_name,
              const std::string &folder_rel_path = "",
              const std::string &select_scene = "");

    const std::string &project_root() const { return project_root_; }
    const std::string &project_name() const { return project_name_; }
    const std::string &folder_rel_path() const { return folder_rel_; }
    const std::string &ws_structure_path() const { return ws_path_; }
    uint32_t           folder_target() const { return folder_target_; }
    uint64_t           folder_words() const { return folder_words_; }

    const std::vector<OutlinerItem> &items() const { return items_; }
    size_t cursor() const { return cursor_; }
    bool   empty() const { return items_.empty(); }
    bool   is_dirty() const { return ws_dirty_ || index_dirty_; }

    const OutlinerItem *selected() const;
    void move_cursor(int delta);

    /* Alt+Up (-1) / Alt+Down (+1): reorder selected scene in ws-structure.md.
     * Returns true if moved, false on out-of-bounds (safe no-op). */
    bool reorder_selected(int delta);

    /* S key: cycle Word-Smith flag on selected scene and stage ws-structure.md
     * + index.json update. Returns the new flag string. */
    std::string cycle_selected_flag();

    /* E key commit: update selected scene's YAML frontmatter `synopsis` using
     * strict `---` fences and update .pocketscribe/index.json incrementally. */
    bool set_selected_synopsis(const std::string &new_synopsis);

    /* Create a new .md scene in folder_rel_path with strict --- YAML
     * frontmatter and select it. Returns true on success. */
    bool create_scene(const std::string &title);
    bool delete_selected();

    /* Atomically flush pending ws-structure.md and .pocketscribe/index.json
     * changes on Outliner close. Returns true on success (or nothing dirty). */
    bool flush();

    /* Responsive E-Ink card formatting (800x480 landscape ~56 cols,
     * 480x800 portrait ~34 cols). */
    std::string              format_header(int cols) const;
    std::vector<std::string> format_card(size_t idx, int cols) const;
    static std::string       format_footer(int cols);

private:
    std::string resolve_folder(const std::string &project_root,
                               const std::string &requested) const;
    std::string to_ws_path(const std::string &rel_path) const;
    std::string to_ws_scope(const std::string &folder_rel) const;

    std::string               project_root_;
    std::string               project_name_;
    std::string               folder_rel_;
    std::string               ws_path_;
    std::string               order_scope_;
    bool                      vault_wide_ws_ = false;
    WsStructureDoc            ws_doc_;
    ProjectIndex              index_;
    std::vector<OutlinerItem> items_;
    size_t                    cursor_        = 0;
    uint32_t                  folder_target_ = 0;
    uint64_t                  folder_words_  = 0;
    bool                      ws_dirty_      = false;
    bool                      index_dirty_   = false;
};

} /* namespace pocketscribe */
