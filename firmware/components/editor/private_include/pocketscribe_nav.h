#pragma once

/* pocketscribe_nav.h -- Phase 2 Modal Navigation State Machine & LVGL Overlay
 * (Homescreen, Modal Binder Alt+B, Scene Outliner Alt+O, Tab flipping) (US-008).
 *
 * Strictly isolated from editor.cpp's keystroke path (0 ms typing overhead).
 */

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
#include "binder_ui.h"
#include "outliner_ui.h"
#include "project_config.h"

#include <string>
#include <vector>

namespace pocketscribe {

enum class NavMode {
    None,
    Homescreen,
    Binder,
    Outliner,
};

enum class NavKeyCode {
    None,
    Up,
    Down,
    PageUp,
    PageDown,
    Left,
    Right,
    Enter,
    Escape,
    Tab,
    Space,
    Backspace,
    Char,
};

struct NavKey {
    NavKeyCode code = NavKeyCode::None;
    char       ch   = 0;
    bool       alt  = false;
    bool       ctrl = false;
};

enum class NavAction {
    None,
    Redraw,
    Close,
    OpenFile,
    OpenProject,
};

struct NavResult {
    NavAction   action = NavAction::None;
    std::string project_name;
    std::string rel_path;
    std::string abs_path;
};

struct NavScreenBuffer {
    int                      cols = 58;
    bool                     portrait = false;
    std::string              header;
    std::vector<std::string> body;
    std::string              footer;
};

class NavController {
public:
    NavMode mode() const { return mode_; }
    bool    is_open() const { return mode_ != NavMode::None; }
    bool    editing_synopsis() const { return editing_synopsis_; }
    bool    creating_project() const { return creating_project_; }
    bool    creating_scene() const { return creating_scene_; }
    bool    creating_binder_file() const { return creating_binder_file_; }
    bool    creating_binder_folder() const { return creating_binder_folder_; }
    bool    moving_binder_file() const { return moving_binder_file_; }
    bool    confirming_delete() const { return confirming_delete_; }
    const std::vector<std::string> &move_targets() const { return move_targets_; }
    size_t  move_cursor() const { return move_cursor_; }
    bool    home_new_row_selected() const { return home_new_row_; }
    bool    outliner_new_row_selected() const { return outliner_new_row_; }
    bool    from_homescreen() const { return from_homescreen_; }
    void    set_has_active_editor(bool has_editor) { has_active_editor_ = has_editor; }
    bool    has_active_editor() const { return has_active_editor_; }
    const std::string &synopsis_draft() const { return synopsis_draft_; }
    const std::string &name_draft() const { return name_draft_; }

    const HomeScreenModel &homescreen() const { return home_; }
    const BinderModel     &binder() const { return binder_; }
    const OutlinerModel   &outliner() const { return outliner_; }
    std::string            active_project_name() const;

    void open_homescreen(const std::string &sd_root,
                         const std::string &current_project = "");

    void open_binder(const std::string &project_root,
                     const std::string &project_name,
                     const std::string &active_rel_file = "");

    void open_outliner(const std::string &project_root,
                       const std::string &project_name,
                       const std::string &folder_rel_path = "",
                       const std::string &active_rel_file = "");

    void close();

    /* Refresh index.json and reload the active view if it matches project_root
     * without clobbering from_homescreen_, active drafts, or unsaved Outliner state.
     * Returns true if the active overlay needs a repaint. */
    bool on_project_synced(const std::string &project_root);

    NavResult handle_key(const NavKey &key);

    /* Render current modal into responsive text lines for any E-Ink resolution
     * (e.g. 800x480 landscape or 480x800 portrait). */
    NavScreenBuffer render(int width_px, int height_px) const;

private:
    NavResult handle_homescreen_key(const NavKey &key);
    NavResult handle_binder_key(const NavKey &key);
    NavResult handle_outliner_key(const NavKey &key);
    NavResult handle_synopsis_edit_key(const NavKey &key);
    NavResult handle_name_create_key(const NavKey &key);
    NavResult handle_move_file_key(const NavKey &key);
    NavResult handle_delete_confirm_key(const NavKey &key);

    void flip_binder_to_outliner();
    void flip_outliner_to_binder();

    NavMode         mode_ = NavMode::None;
    std::string     sd_root_;
    std::string     project_root_;
    std::string     project_name_;
    HomeScreenModel home_;
    BinderModel     binder_;
    OutlinerModel   outliner_;

    bool            has_active_editor_ = true;
    bool            from_homescreen_   = false;
    bool            home_new_row_      = false;
    bool            outliner_new_row_  = false;
    bool            editing_synopsis_  = false;
    bool            creating_project_       = false;
    bool            creating_scene_         = false;
    bool            creating_binder_file_   = false;
    bool            creating_binder_folder_ = false;
    bool            moving_binder_file_     = false;
    bool            confirming_delete_      = false;
    std::string     delete_target_label_;
    std::vector<std::string> move_targets_;
    size_t          move_cursor_            = 0;
    std::string     synopsis_draft_;
    std::string     name_draft_;
};

/* Refresh .pocketscribe/index.json from disk (e.g. after Git pull/merge). */
bool refresh_project_index_after_sync(const std::string &project_root);

} /* namespace pocketscribe */
#endif /* __cplusplus */

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*pocketscribe_open_file_cb_t)(const char *abs_path,
                                            const char *project_name,
                                            const char *rel_path);
typedef void (*pocketscribe_open_project_cb_t)(const char *project_name,
                                               const char *last_rel_file);

bool pocketscribe_modal_is_open(void);
void pocketscribe_modal_set_has_active_editor(bool has_editor);
void pocketscribe_modal_repaint(void);
void pocketscribe_modal_set_status(const char *msg);

void pocketscribe_modal_open_homescreen(const char *sd_root,
                                        const char *current_project,
                                        pocketscribe_open_file_cb_t on_open_file,
                                        pocketscribe_open_project_cb_t on_open_project);

void pocketscribe_modal_open_binder(const char *project_root,
                                    const char *project_name,
                                    const char *active_rel_file,
                                    pocketscribe_open_file_cb_t on_open_file,
                                    pocketscribe_open_project_cb_t on_open_project);

void pocketscribe_modal_open_outliner(const char *project_root,
                                      const char *project_name,
                                      const char *folder_rel_path,
                                      const char *active_rel_file,
                                      pocketscribe_open_file_cb_t on_open_file,
                                      pocketscribe_open_project_cb_t on_open_project);

void pocketscribe_modal_handle_key(const void *kb_event);
void pocketscribe_modal_close(void);
void pocketscribe_modal_on_project_synced(const char *project_root);
bool pocketscribe_modal_get_project(char *out, size_t n);

#ifdef __cplusplus
}
#endif
