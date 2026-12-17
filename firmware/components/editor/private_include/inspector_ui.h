#pragma once

/* inspector_ui.h -- Phase 3 Split-Pane Frontmatter Inspector & Pinned Research
 * Reference (US-009, US-010, US-011, US-012).
 *
 * Drives Draftling's existing s_panes[1] and EDITOR_MAX_DOCS=2 pool through an
 * isolated module with minimal hooks in editor_ui.cpp and ZERO changes to
 * editor.cpp's keystroke path (0 ms added typing latency).
 *
 * Modes for the secondary pane (s_panes[1]):
 *   1. LinkedInspector (default): auto-follows Pane 0's active scene YAML
 *      frontmatter (title, synopsis, tags, custom properties) + Word-Smith
 *      goal/flag metadata, with inline editing when focused via Ctrl+Tab.
 *   2. PinnedReference: pins any project .md note into s_panes[1] via the
 *      keyboard-only Alt+P fuzzy quick picker (recent files ranked first).
 *
 * Persists split_ratio ("50/50", "2/3", "1/3") and last_pinned_file per
 * project atomically in .pocketscribe/config.json via project_config.cpp.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#include "frontmatter.h"
#include "project_config.h"
#include "ws_structure.h"

#include <string>
#include <vector>

namespace pocketscribe {

enum class SplitRatio {
    Half,       /* 50/50 (Ctrl+2 -> SPLIT_HALF = 1) */
    TwoThirds,  /* 2/3 : 1/3 (Ctrl+3 -> SPLIT_LEFT_2_3 = 2) */
    OneThird,   /* 1/3 : 2/3 (Ctrl+3 again -> SPLIT_LEFT_1_3 = 3) */
};

std::string split_ratio_to_string(SplitRatio r);
SplitRatio  split_ratio_from_string(const std::string &s);
int         split_ratio_to_draftling_mode(SplitRatio r);
SplitRatio  split_ratio_from_draftling_mode(int mode);

/* Validate that a project-relative path is non-empty, relative (no leading /),
 * contains no ".." traversal segments, and no backslashes or NUL bytes. */
bool inspector_is_safe_rel_path(const std::string &rel_path);

enum class SecondaryPaneMode {
    LinkedInspector,
    PinnedReference,
};

struct InspectorField {
    std::string key;          /* YAML key or synthetic key ("__flag__", "__words__") */
    std::string label;        /* Human display label */
    std::string value;        /* Display / editable scalar value */
    bool        editable   = true;
    bool        is_ws_flag = false;
    bool        is_tags    = false;
};

struct InspectorScreenBuffer {
    int                      cols     = 36;
    bool                     portrait = false;
    std::string              header;
    std::vector<std::string> body;
    std::string              footer;
};

enum class InspectorKeyCode {
    None,
    Up,
    Down,
    PageUp,
    PageDown,
    Enter,
    Escape,
    Backspace,
    Space,
    Char,
};

struct InspectorKey {
    InspectorKeyCode code = InspectorKeyCode::None;
    char             ch   = 0;
    bool             alt  = false;
    bool             ctrl = false;
};

enum class InspectorAction {
    None,
    Redraw,
    ClosePicker,
    PinFile,
    UnpinToInspector,
    FrontmatterSaved,
    OpenPicker,
};

struct InspectorResult {
    InspectorAction action         = InspectorAction::None;
    std::string     rel_path;      /* for PinFile / FrontmatterSaved */
    std::string     abs_path;      /* for PinFile / FrontmatterSaved */
    std::string     new_fm_raw;    /* serialized YAML block for editor_set_frontmatter() */
    bool            fm_raw_changed = false; /* true even when last YAML key was deleted ("") */
};

/* ---- Linked Frontmatter Inspector model (US-009) ---- */

class FrontmatterInspectorModel {
public:
    bool load_scene(const std::string &project_root,
                    const std::string &project_name,
                    const std::string &rel_path);

    void clear();

    bool loaded() const { return loaded_; }
    const std::string &scene_rel_path() const { return rel_path_; }
    const std::string &scene_abs_path() const { return abs_path_; }
    const std::vector<InspectorField> &fields() const { return fields_; }
    size_t cursor() const { return cursor_; }
    bool   editing() const { return editing_; }
    const std::string &edit_draft() const { return edit_draft_; }

    const InspectorField *selected() const;
    void move_cursor(int delta);

    /* Inline editing of selected frontmatter field. */
    bool begin_edit();
    void edit_insert_char(char c);
    void edit_backspace();
    void cancel_edit();
    /* Writes updated YAML frontmatter atomically (strict --- fences, deleting
     * cleared keys) and incrementally updates .pocketscribe/index.json. */
    bool commit_edit(std::string *out_new_fm_raw = nullptr);

    /* Cycle Word-Smith flag (outline -> draft -> revise -> done -> blocked -> none)
     * and persist atomically to ws-structure.md (or YAML status if no ws-structure.md).
     * Sets *out_fm_changed = true iff the .md file's YAML frontmatter was rewritten. */
    bool cycle_flag(std::string *out_new_fm_raw = nullptr, bool *out_fm_changed = nullptr);

    /* Render responsive inspector lines for Pane 1's pixel dimensions. */
    InspectorScreenBuffer render(int width_px, int height_px, bool focused) const;

private:
    std::string                 project_root_;
    std::string                 project_name_;
    std::string                 rel_path_;
    std::string                 abs_path_;
    std::string                 ws_path_;
    bool                        has_ws_file_ = false;
    bool                        loaded_      = false;
    uint32_t                    word_count_  = 0;
    uint32_t                    word_target_ = 0;
    std::vector<InspectorField> fields_;
    size_t                      cursor_      = 0;
    bool                        editing_     = false;
    std::string                 edit_draft_;
};

/* ---- Alt+P Fuzzy Quick Picker model (US-010) ---- */

struct QuickPinItem {
    std::string rel_path;         /* empty for synthetic unpin-to-inspector entry */
    std::string display_name;
    bool        is_inspector_cmd = false;
    bool        is_recent        = false;
    bool        is_pinned_now    = false;
    int         score            = 0;
};

class QuickPinPickerModel {
public:
    void open(const std::string &project_root,
              const std::string &project_name,
              const std::vector<std::string> &recent_files,
              const std::string &active_scene_rel,
              const std::string &current_pinned_rel);

    void close();
    bool is_open() const { return open_; }

    const std::string &query() const { return query_; }
    const std::vector<QuickPinItem> &items() const { return filtered_; }
    size_t cursor() const { return cursor_; }
    const QuickPinItem *selected() const;

    void type_char(char c);
    void backspace();
    void move_cursor(int delta);

    /* Deterministic fuzzy scorer: returns > 0 on match, 0 on no match. */
    static int fuzzy_score(const std::string &query, const std::string &candidate);

    InspectorScreenBuffer render(int width_px, int height_px) const;

private:
    void rebuild_filtered();

    bool                      open_ = false;
    std::string               project_root_;
    std::string               project_name_;
    std::string               active_scene_rel_;
    std::string               current_pinned_rel_;
    std::vector<std::string>  recent_files_;
    std::vector<std::string>  all_files_;
    std::string               query_;
    std::vector<QuickPinItem> filtered_;
    size_t                    cursor_ = 0;
};

/* ---- Phase 3 Split-Pane Inspector Controller (US-009..US-011) ---- */

class InspectorController {
public:
    static constexpr size_t kMaxRecentPins = 16;

    SecondaryPaneMode mode() const { return mode_; }
    SplitRatio        split_ratio() const { return split_ratio_; }
    bool              split_open() const { return split_open_; }
    bool              is_picker_open() const { return picker_.is_open(); }
    bool              is_linked_active() const {
        return split_open_ && mode_ == SecondaryPaneMode::LinkedInspector;
    }

    const std::string &project_root() const { return project_root_; }
    const std::string &project_name() const { return project_name_; }
    const std::string &active_scene_rel() const { return active_scene_rel_; }
    const std::string &pinned_rel_path() const { return pinned_rel_; }
    std::string        pinned_abs_path() const;
    const std::vector<std::string> &recent_pins() const { return recent_pins_; }

    const FrontmatterInspectorModel &inspector() const { return inspector_; }
    const QuickPinPickerModel       &picker() const { return picker_; }

    /* Notify controller that the project and/or Pane 0 active scene changed.
     * On project change, restores split_ratio & last_pinned_file from
     * .pocketscribe/config.json (falling back to LinkedInspector if missing
     * or unsafe). Returns true if project changed. */
    bool on_project_scene_changed(const std::string &project_root,
                                  const std::string &project_name,
                                  const std::string &active_scene_rel);

    /* Notify controller that Draftling's split mode changed (Ctrl+1/2/3).
     * Persists split_ratio atomically to .pocketscribe/config.json when split
     * is open. */
    void on_split_changed(bool split_open, SplitRatio ratio);

    /* Open / close the Alt+P fuzzy quick picker. */
    void open_picker();
    void close_picker();

    /* Pin a project-relative .md file into Pane 1 (persists last_pinned_file). */
    bool pin_file(const std::string &rel_path);

    /* Return Pane 1 to Linked Frontmatter Inspector mode (clears last_pinned_file). */
    void unpin_to_inspector();

    /* Handle keyboard events while Alt+P picker is open. */
    InspectorResult handle_picker_key(const InspectorKey &key);

    /* Handle keyboard events when Pane 1 has focus in LinkedInspector mode. */
    InspectorResult handle_pane_key(const InspectorKey &key);

private:
    void push_recent(const std::string &rel_path);
    void persist_config_fields(bool save_ratio, bool save_pinned);

    SecondaryPaneMode         mode_        = SecondaryPaneMode::LinkedInspector;
    SplitRatio                split_ratio_ = SplitRatio::TwoThirds;
    bool                      split_open_  = false;
    std::string               project_root_;
    std::string               project_name_;
    std::string               active_scene_rel_;
    std::string               pinned_rel_;
    std::vector<std::string>  recent_pins_;
    FrontmatterInspectorModel inspector_;
    QuickPinPickerModel       picker_;
};

} /* namespace pocketscribe */
#endif /* __cplusplus */

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*pocketscribe_pin_file_cb_t)(const char *abs_path,
                                           const char *rel_path,
                                           int desired_split_mode);
typedef void (*pocketscribe_unpin_cb_t)(void);
typedef void (*pocketscribe_fm_saved_cb_t)(const char *scene_abs_path,
                                           const char *new_fm_raw,
                                           size_t new_fm_len);
typedef void (*pocketscribe_before_fm_write_cb_t)(const char *scene_abs_path);

bool pocketscribe_inspector_is_picker_open(void);
bool pocketscribe_inspector_is_linked_active(void);
int  pocketscribe_inspector_saved_split_mode(void);
bool pocketscribe_inspector_get_pinned_abs(char *out_abs, size_t cap);

/* Sync controller when Pane 0 opens/switches a file or project.
 * If project changed and has a valid saved pinned file, writes its absolute
 * path to out_pinned_abs (if non-NULL). Returns true if project changed. */
bool pocketscribe_inspector_sync_scene(const char *project_root,
                                       const char *project_name,
                                       const char *active_rel_path,
                                       char *out_pinned_abs,
                                       size_t pinned_cap);

/* Notify controller when Draftling's split mode (Ctrl+1/2/3) changes and
 * update the LVGL overlay on s_panes[1].cont. */
void pocketscribe_inspector_on_split_changed(int draftling_split_mode,
                                             void *pane1_lv_cont,
                                             int pane1_w,
                                             int pane1_h,
                                             bool pane1_focused);

/* Refresh or hide the LVGL Linked Frontmatter Inspector panel inside
 * s_panes[1].cont. Called from editor_ui_refresh() / focus switch. */
void pocketscribe_inspector_refresh_pane(void *pane1_lv_cont,
                                         int pane1_w,
                                         int pane1_h,
                                         bool pane1_focused);

/* Open the Alt+P fuzzy quick picker modal overlay. */
void pocketscribe_inspector_open_picker(const char *project_root,
                                        const char *project_name,
                                        const char *active_rel_path,
                                        pocketscribe_pin_file_cb_t on_pin,
                                        pocketscribe_unpin_cb_t on_unpin);

/* Dispatch a keyboard event while the Alt+P quick picker is open. */
void pocketscribe_inspector_handle_picker_key(const void *kb_event);

/* Dispatch a keyboard event when Pane 1 has focus in LinkedInspector mode. */
void pocketscribe_inspector_handle_pane_key(const void *kb_event,
                                            void *pane1_lv_cont,
                                            int pane1_w,
                                            int pane1_h,
                                            pocketscribe_before_fm_write_cb_t before_write,
                                            pocketscribe_fm_saved_cb_t on_fm_saved,
                                            pocketscribe_pin_file_cb_t on_pin,
                                            pocketscribe_unpin_cb_t on_unpin);

void pocketscribe_inspector_close_all(void);

#ifdef __cplusplus
}
#endif
