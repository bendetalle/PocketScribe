/* pocketscribe_nav.cpp -- Phase 5 X4-Native E-Ink Homescreen, Card UI & Guided Flows
 * (RD-005 / US-017..US-020).
 *
 * Strictly isolated from editor.cpp's keystroke path (0 ms typing overhead).
 */
#include "pocketscribe_nav.h"
#include "sleep_stats.h"
#include "keymap.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

#ifndef POCKETSCRIBE_HOST_TEST
#include <lvgl.h>
#ifdef ESP_PLATFORM
#include "esp_app_desc.h"
#endif
#include "battery.h"
#include "ble_keyboard.h"
#include "display.h"
#include "kb_layout.h"
#include "ps_icons.h"
#include "font_slots.h"
#include "hires.h"
#endif

namespace pocketscribe {

static std::string parent_dir_of(const std::string &path)
{
    size_t slash = path.rfind('/');
    return (slash == std::string::npos) ? "" : path.substr(0, slash);
}

void NavController::open_homescreen(const std::string &sd_root,
                                    const std::string &current_project)
{
    if (mode_ == NavMode::Outliner) outliner_.flush();
    editing_synopsis_       = false;
    creating_project_       = false;
    creating_scene_         = false;
    creating_binder_file_   = false;
    creating_binder_folder_ = false;
    moving_binder_file_     = false;
    confirming_delete_      = false;
    move_targets_.clear();
    from_homescreen_  = false;
    outliner_new_row_ = false;
    sd_root_ = sd_root;
    home_.refresh(sd_root, current_project);
    home_new_row_ = home_.empty();
    mode_ = NavMode::Homescreen;
}

void NavController::open_binder(const std::string &project_root,
                                const std::string &project_name,
                                const std::string &active_rel_file)
{
    if (mode_ == NavMode::Outliner) outliner_.flush();
    editing_synopsis_       = false;
    creating_project_       = false;
    creating_scene_         = false;
    creating_binder_file_   = false;
    creating_binder_folder_ = false;
    moving_binder_file_     = false;
    confirming_delete_      = false;
    move_targets_.clear();
    outliner_new_row_ = false;
    if (mode_ != NavMode::Homescreen) {
        from_homescreen_ = false;
    }
    project_root_ = project_root;
    project_name_ = project_name;
    if (sd_root_.empty()) {
        sd_root_ = parent_dir_of(project_root_);
    }
    binder_.load(project_root, project_name, active_rel_file);
    mode_ = NavMode::Binder;
}

void NavController::open_outliner(const std::string &project_root,
                                  const std::string &project_name,
                                  const std::string &folder_rel_path,
                                  const std::string &active_rel_file)
{
    if (mode_ == NavMode::Outliner) outliner_.flush();
    editing_synopsis_       = false;
    creating_project_       = false;
    creating_scene_         = false;
    creating_binder_file_   = false;
    creating_binder_folder_ = false;
    moving_binder_file_     = false;
    confirming_delete_      = false;
    move_targets_.clear();
    from_homescreen_  = false;
    project_root_ = project_root;
    project_name_ = project_name;
    std::string folder = folder_rel_path.empty()
                             ? parent_dir_of(active_rel_file)
                             : folder_rel_path;
    outliner_.load(project_root, project_name, folder, active_rel_file);
    outliner_new_row_ = outliner_.empty();
    mode_ = NavMode::Outliner;
}

void NavController::close()
{
    if (mode_ == NavMode::Outliner) {
        outliner_.flush();
    }
    editing_synopsis_       = false;
    creating_project_       = false;
    creating_scene_         = false;
    creating_binder_file_   = false;
    creating_binder_folder_ = false;
    moving_binder_file_     = false;
    confirming_delete_      = false;
    move_targets_.clear();
    home_new_row_     = false;
    outliner_new_row_ = false;
    from_homescreen_  = false;
    synopsis_draft_.clear();
    name_draft_.clear();
    mode_ = NavMode::None;
}

void NavController::flip_binder_to_outliner()
{
    std::string folder, scene;
    binder_.outliner_context(folder, scene);
    outliner_.load(project_root_, project_name_, folder, "");
    editing_synopsis_  = false;
    creating_scene_    = false;
    confirming_delete_ = false;
    moving_binder_file_ = false;
    outliner_new_row_  = outliner_.empty();
    mode_ = NavMode::Outliner;
}

void NavController::flip_outliner_to_binder()
{
    outliner_.flush();
    editing_synopsis_  = false;
    creating_scene_    = false;
    confirming_delete_ = false;
    moving_binder_file_ = false;
    outliner_new_row_  = false;
    binder_.load(project_root_, project_name_, "");
    mode_ = NavMode::Binder;
}

NavResult NavController::handle_key(const NavKey &key)
{
    if (mode_ == NavMode::None) return NavResult{NavAction::None, "", "", ""};
    if (editing_synopsis_) return handle_synopsis_edit_key(key);
    if (confirming_delete_) return handle_delete_confirm_key(key);
    if (moving_binder_file_) return handle_move_file_key(key);
    if (creating_project_ || creating_scene_ ||
        creating_binder_file_ || creating_binder_folder_) {
        return handle_name_create_key(key);
    }

    if (key.code == NavKeyCode::PageUp || key.code == NavKeyCode::PageDown) {
        int steps = (mode_ == NavMode::Binder) ? 8 : 5;
        NavKey step = key;
        step.code = (key.code == NavKeyCode::PageUp) ? NavKeyCode::Up : NavKeyCode::Down;
        step.ctrl = false;
        step.alt  = false;
        for (int i = 0; i < steps; i++) {
            switch (mode_) {
            case NavMode::Homescreen: handle_homescreen_key(step); break;
            case NavMode::Binder:     handle_binder_key(step);     break;
            case NavMode::Outliner:   handle_outliner_key(step);   break;
            case NavMode::None:       break;
            }
        }
        return NavResult{NavAction::Redraw, "", "", ""};
    }

    switch (mode_) {
    case NavMode::Homescreen: return handle_homescreen_key(key);
    case NavMode::Binder:     return handle_binder_key(key);
    case NavMode::Outliner:   return handle_outliner_key(key);
    case NavMode::None:       break;
    }
    return NavResult{NavAction::None, "", "", ""};
}

NavResult NavController::handle_homescreen_key(const NavKey &key)
{
    if (key.code == NavKeyCode::Escape) {
        if (has_active_editor_) {
            close();
            return NavResult{NavAction::Close, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (key.code == NavKeyCode::Up) {
        if (home_new_row_) {
            if (!home_.empty()) {
                home_new_row_ = false;
                /* cursor_ is already on the last project row */
            }
        } else if (!home_.empty()) {
            if (home_.cursor() == 0) {
                home_new_row_ = true;
                home_.move_cursor(-1); /* parks cursor_ on last project row */
            } else {
                home_.move_cursor(-1);
            }
        }
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Down) {
        if (home_.empty()) {
            home_new_row_ = true;
        } else if (home_new_row_) {
            home_new_row_ = false;
            home_.move_cursor(1); /* wraps from last project row to 0 */
        } else if (home_.cursor() + 1 >= home_.rows().size()) {
            home_new_row_ = true;
        } else {
            home_.move_cursor(1);
        }
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    uint8_t km_mod = (key.ctrl ? KEYMAP_MOD_CTRL : 0) | (key.alt ? KEYMAP_MOD_ALT : 0);
    uint8_t km_raw = (key.code == NavKeyCode::Tab) ? 0x2B
                   : (key.code == NavKeyCode::Enter) ? 0x28
                   : (key.code == NavKeyCode::Space) ? 0x2C
                   : 0;
    char km_sc = (key.code == NavKeyCode::Char) ? key.ch : 0;
    if (keymap_global().matches(KeyAction::NavNewFile, km_mod, km_raw, km_sc)) {
        creating_project_ = true;
        name_draft_.clear();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (keymap_global().matches(KeyAction::EditorBinder, km_mod, km_raw, km_sc)) {
        if (!home_new_row_) {
            if (const HomeProjectRow *sel = home_.selected()) {
                from_homescreen_ = true;
                open_binder(sel->root_path, sel->name, "");
                return NavResult{NavAction::Redraw, "", "", ""};
            }
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (key.code == NavKeyCode::Enter) {
        if (home_new_row_) {
            creating_project_ = true;
            name_draft_.clear();
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        if (const HomeProjectRow *sel = home_.selected()) {
            from_homescreen_ = true;
            open_binder(sel->root_path, sel->name, "");
            return NavResult{NavAction::Redraw, "", "", ""};
        }
    }
    return NavResult{NavAction::None, "", "", ""};
}

NavResult NavController::handle_binder_key(const NavKey &key)
{
    if (key.code == NavKeyCode::Escape) {
        if (from_homescreen_ || !has_active_editor_) {
            open_homescreen(sd_root_, project_name_);
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        close();
        return NavResult{NavAction::Close, "", "", ""};
    }
    uint8_t km_mod = (key.ctrl ? KEYMAP_MOD_CTRL : 0) | (key.alt ? KEYMAP_MOD_ALT : 0);
    uint8_t km_raw = (key.code == NavKeyCode::Tab) ? 0x2B
                   : (key.code == NavKeyCode::Enter) ? 0x28
                   : (key.code == NavKeyCode::Space) ? 0x2C
                   : 0;
    char km_sc = (key.code == NavKeyCode::Char) ? key.ch : 0;
    KeyAction nav_act = keymap_global().dispatch(KeyContext::Nav, km_mod, km_raw, km_sc);

    if (nav_act == KeyAction::NavSwitchView ||
        keymap_global().matches(KeyAction::EditorOutliner, km_mod, km_raw, km_sc)) {
        flip_binder_to_outliner();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Up) {
        binder_.move_cursor(-1);
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Down) {
        binder_.move_cursor(1);
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Right) {
        binder_.expand_selected();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Left) {
        binder_.collapse_selected();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (nav_act == KeyAction::NavNewFile) {
        creating_binder_file_ = true;
        name_draft_.clear();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (nav_act == KeyAction::NavNewFolder) {
        creating_binder_folder_ = true;
        name_draft_.clear();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (nav_act == KeyAction::NavMoveItem) {
        if (const BinderRow *sel = binder_.selected(); sel && !sel->is_dir) {
            move_targets_ = binder_.list_folders();
            move_cursor_ = 0;
            moving_binder_file_ = true;
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (nav_act == KeyAction::NavDeleteItem) {
        if (const BinderRow *sel = binder_.selected(); sel && !sel->is_dir) {
            confirming_delete_ = true;
            delete_target_label_ = sel->name;
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (key.code == NavKeyCode::Enter) {
        std::string rel_file;
        if (binder_.activate_selected(rel_file)) {
            NavResult res;
            res.action = NavAction::OpenFile;
            res.project_name = project_name_;
            res.rel_path = rel_file;
            res.abs_path = project_root_ + "/" + rel_file;
            close();
            return res;
        }
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    return NavResult{NavAction::None, "", "", ""};
}

NavResult NavController::handle_outliner_key(const NavKey &key)
{
    if (key.code == NavKeyCode::Escape) {
        if (from_homescreen_ || !has_active_editor_) {
            open_homescreen(sd_root_, project_name_);
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        close();
        return NavResult{NavAction::Close, "", "", ""};
    }
    uint8_t km_mod = (key.ctrl ? KEYMAP_MOD_CTRL : 0) | (key.alt ? KEYMAP_MOD_ALT : 0);
    uint8_t km_raw = (key.code == NavKeyCode::Tab) ? 0x2B
                   : (key.code == NavKeyCode::Up) ? 0x52
                   : (key.code == NavKeyCode::Down) ? 0x51
                   : (key.code == NavKeyCode::Enter) ? 0x28
                   : (key.code == NavKeyCode::Space) ? 0x2C
                   : 0;
    char km_sc = (key.code == NavKeyCode::Char) ? key.ch : 0;
    KeyAction nav_act = keymap_global().dispatch(KeyContext::Nav, km_mod, km_raw, km_sc);

    if (nav_act == KeyAction::NavSwitchView ||
        keymap_global().matches(KeyAction::EditorBinder, km_mod, km_raw, km_sc)) {
        flip_outliner_to_binder();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (nav_act == KeyAction::NavReorderUp ||
        (key.ctrl && !key.alt && key.code == NavKeyCode::Up) ||
        (!key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
         (key.ch == 'u' || key.ch == 'U'))) {
        if (!outliner_new_row_ && outliner_.reorder_selected(-1)) {
            outliner_.flush();
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (nav_act == KeyAction::NavReorderDown ||
        (key.ctrl && !key.alt && key.code == NavKeyCode::Down) ||
        (!key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
         (key.ch == 'd' || key.ch == 'D'))) {
        if (!outliner_new_row_ && outliner_.reorder_selected(1)) {
            outliner_.flush();
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (key.code == NavKeyCode::Up) {
        if (outliner_new_row_) {
            if (!outliner_.empty()) {
                outliner_new_row_ = false;
            }
        } else if (!outliner_.empty()) {
            if (outliner_.cursor() == 0) {
                outliner_new_row_ = true;
                outliner_.move_cursor(-1); /* parks cursor_ on last item */
            } else {
                outliner_.move_cursor(-1);
            }
        }
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Down) {
        if (outliner_.empty()) {
            outliner_new_row_ = true;
        } else if (outliner_new_row_) {
            outliner_new_row_ = false;
            outliner_.move_cursor(1); /* wraps from last item to 0 */
        } else if (outliner_.cursor() + 1 >= outliner_.items().size()) {
            outliner_new_row_ = true;
        } else {
            outliner_.move_cursor(1);
        }
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (nav_act == KeyAction::NavNewFile) {
        creating_scene_ = true;
        name_draft_.clear();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (nav_act == KeyAction::NavCycleFlag) {
        if (!outliner_new_row_ && !outliner_.empty()) {
            outliner_.cycle_selected_flag();
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (nav_act == KeyAction::NavEditItem) {
        if (!outliner_new_row_) {
            if (const OutlinerItem *sel = outliner_.selected()) {
                editing_synopsis_ = true;
                synopsis_draft_ = sel->synopsis;
                return NavResult{NavAction::Redraw, "", "", ""};
            }
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (nav_act == KeyAction::NavDeleteItem) {
        if (!outliner_new_row_) {
            if (const OutlinerItem *sel = outliner_.selected()) {
                confirming_delete_ = true;
                delete_target_label_ = sel->title;
                return NavResult{NavAction::Redraw, "", "", ""};
            }
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (key.code == NavKeyCode::Enter) {
        if (outliner_new_row_) {
            creating_scene_ = true;
            name_draft_.clear();
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        if (const OutlinerItem *sel = outliner_.selected()) {
            NavResult res;
            res.action = NavAction::OpenFile;
            res.project_name = project_name_;
            res.rel_path = sel->rel_path;
            res.abs_path = project_root_ + "/" + sel->rel_path;
            close();
            return res;
        }
    }
    return NavResult{NavAction::None, "", "", ""};
}

NavResult NavController::handle_synopsis_edit_key(const NavKey &key)
{
    if (key.code == NavKeyCode::Escape) {
        editing_synopsis_ = false;
        synopsis_draft_.clear();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Enter) {
        outliner_.set_selected_synopsis(synopsis_draft_);
        editing_synopsis_ = false;
        synopsis_draft_.clear();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Backspace) {
        if (!synopsis_draft_.empty()) synopsis_draft_.pop_back();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Space) {
        if (synopsis_draft_.size() < 240) synopsis_draft_.push_back(' ');
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (!key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
        key.ch >= 0x20 && key.ch < 0x7F) {
        if (synopsis_draft_.size() < 240) synopsis_draft_.push_back(key.ch);
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    return NavResult{NavAction::None, "", "", ""};
}

NavResult NavController::handle_name_create_key(const NavKey &key)
{
    if (key.code == NavKeyCode::Escape) {
        creating_project_       = false;
        creating_scene_         = false;
        creating_binder_file_   = false;
        creating_binder_folder_ = false;
        name_draft_.clear();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Enter) {
        NavResult open_res;
        bool open_new = false;
        if (!name_draft_.empty()) {
            if (creating_project_) {
                if (HomeScreenModel::create_project(sd_root_, name_draft_)) {
                    home_.refresh(sd_root_, name_draft_);
                    home_new_row_ = false;
                }
            } else if (creating_scene_) {
                if (outliner_.create_scene(name_draft_)) {
                    outliner_new_row_ = false;
                    if (const OutlinerItem *sel = outliner_.selected()) {
                        open_res.action       = NavAction::OpenFile;
                        open_res.project_name = project_name_;
                        open_res.rel_path     = sel->rel_path;
                        open_res.abs_path     = project_root_ + "/" + sel->rel_path;
                        open_new = true;
                    }
                }
            } else if (creating_binder_file_) {
                if (binder_.create_file(name_draft_)) {
                    if (const BinderRow *sel = binder_.selected(); sel && !sel->is_dir) {
                        open_res.action       = NavAction::OpenFile;
                        open_res.project_name = project_name_;
                        open_res.rel_path     = sel->rel_path;
                        open_res.abs_path     = project_root_ + "/" + sel->rel_path;
                        open_new = true;
                    }
                }
            } else if (creating_binder_folder_) {
                binder_.create_folder(name_draft_);
            }
        }
        creating_project_       = false;
        creating_scene_         = false;
        creating_binder_file_   = false;
        creating_binder_folder_ = false;
        name_draft_.clear();
        if (open_new) {
            close();
            return open_res;
        }
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Backspace) {
        if (!name_draft_.empty()) name_draft_.pop_back();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Space) {
        if (name_draft_.size() < 64) name_draft_.push_back(' ');
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (!key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
        key.ch >= 0x20 && key.ch < 0x7F) {
        if (name_draft_.size() < 64) name_draft_.push_back(key.ch);
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    return NavResult{NavAction::None, "", "", ""};
}

NavResult NavController::handle_delete_confirm_key(const NavKey &key)
{
    if (key.code == NavKeyCode::Escape ||
        (!key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
         (key.ch == 'n' || key.ch == 'N'))) {
        confirming_delete_ = false;
        delete_target_label_.clear();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Enter ||
        (!key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
         (key.ch == 'y' || key.ch == 'Y'))) {
        if (mode_ == NavMode::Binder) {
            binder_.delete_selected_file();
        } else if (mode_ == NavMode::Outliner) {
            outliner_.delete_selected();
        }
        confirming_delete_ = false;
        delete_target_label_.clear();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    return NavResult{NavAction::None, "", "", ""};
}

NavResult NavController::handle_move_file_key(const NavKey &key)
{
    if (key.code == NavKeyCode::Escape) {
        moving_binder_file_ = false;
        move_targets_.clear();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Up) {
        if (!move_targets_.empty()) {
            move_cursor_ = (move_cursor_ == 0) ? (move_targets_.size() - 1) : (move_cursor_ - 1);
        }
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Down) {
        if (!move_targets_.empty()) {
            move_cursor_ = (move_cursor_ + 1 >= move_targets_.size()) ? 0 : (move_cursor_ + 1);
        }
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Enter) {
        if (move_cursor_ < move_targets_.size()) {
            binder_.move_selected_file(move_targets_[move_cursor_]);
        }
        moving_binder_file_ = false;
        move_targets_.clear();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    return NavResult{NavAction::None, "", "", ""};
}

NavScreenBuffer NavController::render(int width_px, int height_px) const
{
    NavScreenBuffer buf;
    buf.portrait = (height_px > width_px);
    buf.cols = buf.portrait ? std::max(28, width_px / 14) : std::max(46, width_px / 13);
    int max_lines = buf.portrait ? std::max(16, (height_px - 100) / 24)
                                 : std::max(10, (height_px - 90) / 24);

    if (mode_ == NavMode::Homescreen) {
        buf.header = HomeScreenModel::format_header(home_.rows().size(), buf.cols);
        if (creating_project_) {
            buf.footer = "Create Project: [Enter]  Cancel: [Esc]";
            buf.body.push_back("New Project Name:");
            buf.body.push_back("> " + name_draft_ + "_");
            return buf;
        }
        buf.footer = HomeScreenModel::format_footer(buf.cols);
        size_t total = home_.rows().size();
        size_t start = (!home_new_row_ && home_.cursor() >= (size_t)max_lines)
                           ? (home_.cursor() - (size_t)max_lines + 1)
                           : 0;
        size_t end = std::min(total, start + (size_t)max_lines);
        for (size_t i = start; i < end; i++) {
            buf.body.push_back(HomeScreenModel::format_row(
                home_.rows()[i], (!home_new_row_ && i == home_.cursor()), buf.cols));
        }
        buf.body.push_back(std::string(home_new_row_ ? "> " : "  ") + "+ New project");
        return buf;
    }

    if (mode_ == NavMode::Binder) {
        buf.header = binder_.format_header(buf.cols);
        if (confirming_delete_) {
            buf.footer = "Delete \"" + delete_target_label_ + "\"? Yes: [Y/Ent]  Cancel: [N/Esc]";
            return buf;
        }
        if (moving_binder_file_) {
            buf.footer = "Folder: [Up/Dn]  Move Here: [Enter]  Cancel: [Esc]";
            for (size_t i = 0; i < move_targets_.size(); i++) {
                std::string lbl = move_targets_[i].empty()
                                      ? "(Project Root)"
                                      : (move_targets_[i] + "/");
                buf.body.push_back(std::string(i == move_cursor_ ? "> " : "  ") + lbl);
            }
            return buf;
        }
        if (creating_binder_file_ || creating_binder_folder_) {
            buf.footer = creating_binder_folder_
                             ? "Create Folder: [Enter]  Cancel: [Esc]"
                             : "Create File: [Enter]  Cancel: [Esc]";
            buf.body.push_back(creating_binder_folder_ ? "New Folder Name:" : "New File Title:");
            buf.body.push_back("> " + name_draft_ + "_");
            return buf;
        }
        buf.footer = BinderModel::format_footer(buf.cols);
        if (binder_.empty()) {
            buf.body.push_back("  (Project folder is empty)");
            return buf;
        }
        size_t total = binder_.rows().size();
        size_t start = (binder_.cursor() >= (size_t)max_lines)
                           ? (binder_.cursor() - (size_t)max_lines + 1)
                           : 0;
        size_t end = std::min(total, start + (size_t)max_lines);
        for (size_t i = start; i < end; i++) {
            buf.body.push_back(binder_.format_row(i, buf.cols));
        }
        return buf;
    }

    if (mode_ == NavMode::Outliner) {
        buf.header = outliner_.format_header(buf.cols);
        if (confirming_delete_) {
            buf.footer = "Delete \"" + delete_target_label_ + "\"? Yes: [Y/Ent]  Cancel: [N/Esc]";
            return buf;
        }
        if (editing_synopsis_) {
            buf.footer = "Save Synopsis: [Enter]  Cancel: [Esc]";
            buf.body.push_back("Edit Synopsis:");
            buf.body.push_back("> " + synopsis_draft_ + "_");
            return buf;
        }
        if (creating_scene_) {
            buf.footer = "Create Beat: [Enter]  Cancel: [Esc]";
            buf.body.push_back("New Beat Title:");
            buf.body.push_back("> " + name_draft_ + "_");
            return buf;
        }
        buf.footer = OutlinerModel::format_footer(buf.cols);
        size_t cards_per_page = std::max<size_t>(1, (size_t)(max_lines / 3));
        size_t start = (!outliner_new_row_ && outliner_.cursor() >= cards_per_page)
                           ? (outliner_.cursor() - cards_per_page + 1)
                           : 0;
        for (size_t i = start; i < outliner_.items().size(); i++) {
            std::vector<std::string> card = outliner_.format_card(i, buf.cols);
            if (!buf.body.empty() && (int)(buf.body.size() + card.size() + 1) > max_lines) {
                break;
            }
            for (const std::string &line : card) {
                buf.body.push_back(line);
            }
        }
        buf.body.push_back(std::string(outliner_new_row_ ? "> " : "  ") + "+ New scene");
        return buf;
    }

    return buf;
}

std::string NavController::active_project_name() const
{
    switch (mode_) {
    case NavMode::Homescreen: {
        if (home_new_row_) return "";
        const auto *sel = home_.selected();
        return sel ? sel->name : "";
    }
    case NavMode::Binder:
    case NavMode::Outliner:
        return project_name_;
    default:
        return "";
    }
}

bool NavController::on_project_synced(const std::string &project_root)
{
    if (project_root.empty()) return false;
    refresh_project_index_after_sync(project_root);
    if (!is_open()) return false;
    if (editing_synopsis_ || creating_project_ || creating_scene_ ||
        creating_binder_file_ || creating_binder_folder_ || moving_binder_file_ ||
        confirming_delete_) {
        return false;
    }

    switch (mode_) {
    case NavMode::Homescreen: {
        const auto *sel = home_.selected();
        std::string sel_name = sel ? sel->name : "";
        if (sel_name.empty()) {
            size_t sl = project_root.find_last_of('/');
            sel_name = (sl != std::string::npos) ? project_root.substr(sl + 1) : project_root;
        }
        if (!sd_root_.empty()) {
            bool keep_new = home_new_row_;
            home_.refresh(sd_root_, sel_name);
            home_new_row_ = keep_new && !home_.empty();
            return true;
        }
        return false;
    }
    case NavMode::Binder: {
        if (binder_.project_root() != project_root) return false;
        const auto *sel = binder_.selected();
        std::string sel_rel = sel ? sel->rel_path : "";
        binder_.load(project_root, project_name_, sel_rel);
        return true;
    }
    case NavMode::Outliner: {
        if (outliner_.project_root() != project_root) return false;
        if (outliner_.is_dirty()) return false;
        const auto *sel = outliner_.selected();
        std::string sel_rel = sel ? sel->rel_path : "";
        outliner_.load(project_root, project_name_, outliner_.folder_rel_path(), sel_rel);
        return true;
    }
    default:
        return false;
    }
}

bool refresh_project_index_after_sync(const std::string &project_root)
{
    if (project_root.empty()) return false;
    std::string proj_name;
    size_t slash = project_root.find_last_of('/');
    proj_name = (slash != std::string::npos) ? project_root.substr(slash + 1) : project_root;

    bool vault_wide = false;
    std::string ws_path = BinderModel::find_ws_structure(project_root, &vault_wide);
    WsStructureDoc ws;
    const WsStructureDoc *ws_ptr = nullptr;
    if (!ws_path.empty()) {
        ws = ws_load_file(ws_path);
        ws_ptr = &ws;
    }

    ProjectIndex idx = index_load(project_root);
    index_refresh(project_root, idx, ws_ptr, vault_wide ? proj_name : "");
    bool ok = index_save(project_root, idx);
    if (ok) {
        uint64_t total_words = 0;
        for (const auto &kv : idx.entries) total_words += kv.second.words;
        sleep_stats_reset_baseline(project_root, total_words);
    }
    return ok;
}

} /* namespace pocketscribe */

/* ---- LVGL 9.6 XType-Inspired 1-Bit Card UI & X4 Button Rail ---- */
#ifndef POCKETSCRIBE_HOST_TEST

namespace pocketscribe {
static std::string format_num_commas(uint64_t n)
{
    std::string raw = std::to_string(n);
    std::string out;
    int cnt = 0;
    for (int i = (int)raw.size() - 1; i >= 0; i--) {
        if (cnt > 0 && cnt % 3 == 0) out.push_back(',');
        out.push_back(raw[(size_t)i]);
        cnt++;
    }
    std::reverse(out.begin(), out.end());
    return out;
}

static std::string uppercase_ascii(const std::string &s)
{
    std::string out = s;
    for (char &c : out) {
        c = (char)toupper((unsigned char)c);
    }
    return out;
}
} /* namespace pocketscribe */

static pocketscribe::NavController     s_nav;
static lv_obj_t                       *s_overlay    = nullptr;
static lv_obj_t                       *s_lbl_ftr    = nullptr;
static lv_obj_t                       *s_lbl_prompt_val = nullptr;
static pocketscribe_open_file_cb_t     s_on_file    = nullptr;
static pocketscribe_open_project_cb_t  s_on_project = nullptr;

struct NavRowBar {
    size_t    idx;
    lv_obj_t *bar;
    lv_obj_t *card;
    bool      box_on_select;
};
static std::vector<NavRowBar>          s_row_bars;
static pocketscribe::NavMode           s_rendered_mode   = pocketscribe::NavMode::Homescreen;
static bool                            s_rendered_moving = false;
static bool                            s_rendered_prompt = false;
static size_t                          s_rendered_sel    = 0;
static std::string                     s_rendered_footer;
static std::string                     s_modal_status;
static int                             s_rendered_w      = 800;
static int                             s_rendered_h      = 480;

static void paint_overlay(void);
static void dispatch_nav_key(const pocketscribe::NavKey &k);

static void destroy_overlay(void)
{
    s_row_bars.clear();
    s_lbl_ftr = nullptr;
    s_lbl_prompt_val = nullptr;
    s_modal_status.clear();
    if (s_overlay) {
        lv_obj_delete(s_overlay);
        s_overlay = nullptr;
    }
}

static void on_overlay_delete(lv_event_t *e)
{
    (void)e;
    s_overlay = nullptr;
    s_row_bars.clear();
    s_lbl_ftr = nullptr;
    s_lbl_prompt_val = nullptr;
}

static void on_card_click(lv_event_t *e)
{
    intptr_t idx = (intptr_t)lv_event_get_user_data(e);
    if (!s_nav.is_open() || s_nav.confirming_delete()) return;
    if (s_nav.mode() == pocketscribe::NavMode::Homescreen) {
        size_t cur = s_nav.home_new_row_selected()
                         ? s_nav.homescreen().rows().size()
                         : s_nav.homescreen().cursor();
        int delta = (int)idx - (int)cur;
        while (delta < 0) {
            s_nav.handle_key({pocketscribe::NavKeyCode::Up, 0, false, false});
            delta++;
        }
        while (delta > 0) {
            s_nav.handle_key({pocketscribe::NavKeyCode::Down, 0, false, false});
            delta--;
        }
        dispatch_nav_key({pocketscribe::NavKeyCode::Enter, 0, false, false});
    } else if (s_nav.mode() == pocketscribe::NavMode::Binder) {
        int delta = (int)idx - (int)(s_nav.moving_binder_file() ? s_nav.move_cursor() : s_nav.binder().cursor());
        while (delta < 0) {
            s_nav.handle_key({pocketscribe::NavKeyCode::Up, 0, false, false});
            delta++;
        }
        while (delta > 0) {
            s_nav.handle_key({pocketscribe::NavKeyCode::Down, 0, false, false});
            delta--;
        }
        dispatch_nav_key({pocketscribe::NavKeyCode::Enter, 0, false, false});
    } else if (s_nav.mode() == pocketscribe::NavMode::Outliner) {
        size_t cur = s_nav.outliner_new_row_selected()
                         ? s_nav.outliner().items().size()
                         : s_nav.outliner().cursor();
        int delta = (int)idx - (int)cur;
        while (delta < 0) {
            s_nav.handle_key({pocketscribe::NavKeyCode::Up, 0, false, false});
            delta++;
        }
        while (delta > 0) {
            s_nav.handle_key({pocketscribe::NavKeyCode::Down, 0, false, false});
            delta--;
        }
        dispatch_nav_key({pocketscribe::NavKeyCode::Enter, 0, false, false});
    }
}

static lv_obj_t *make_1bit_box(lv_obj_t *parent, int x, int y, int w, int h)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_bg_color(obj, lv_color_white(), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

static void add_left_selection_bar(lv_obj_t *card, int h, size_t idx, bool selected,
                                   bool box_on_select = false)
{
    if (box_on_select) {
        lv_obj_set_style_border_color(card, lv_color_black(), 0);
        lv_obj_set_style_border_side(card, LV_BORDER_SIDE_FULL, 0);
        lv_obj_set_style_border_width(card, selected ? 2 : 0, 0);
    }
    lv_obj_t *bar = lv_obj_create(card);
    lv_obj_set_pos(bar, 0, 0);
    lv_obj_set_size(bar, 8, h);
    lv_obj_set_style_bg_color(bar, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(bar, LV_OBJ_FLAG_IGNORE_LAYOUT);
    if (!selected) {
        lv_obj_add_flag(bar, LV_OBJ_FLAG_HIDDEN);
    }
    if (idx != SIZE_MAX) {
        s_row_bars.push_back({idx, bar, card, box_on_select});
    }
}

static bool nav_prompt_active(void)
{
    return s_nav.editing_synopsis() || s_nav.creating_project() ||
           s_nav.creating_scene() || s_nav.creating_binder_file() ||
           s_nav.creating_binder_folder() || s_nav.confirming_delete();
}

static size_t current_nav_sel_idx(void)
{
    if (s_nav.mode() == pocketscribe::NavMode::Homescreen) {
        return s_nav.home_new_row_selected()
                   ? s_nav.homescreen().rows().size()
                   : s_nav.homescreen().cursor();
    }
    if (s_nav.mode() == pocketscribe::NavMode::Binder) {
        return s_nav.moving_binder_file()
                   ? s_nav.move_cursor()
                   : s_nav.binder().cursor();
    }
    return s_nav.outliner_new_row_selected()
               ? s_nav.outliner().items().size()
               : s_nav.outliner().cursor();
}

static bool try_fast_selection_update(void)
{
    if (!s_overlay || nav_prompt_active() || s_rendered_prompt) return false;
    if (s_nav.mode() != s_rendered_mode) return false;
    if (s_nav.moving_binder_file() != s_rendered_moving) return false;

    size_t new_sel = current_nav_sel_idx();
    const NavRowBar *old_rb = nullptr;
    const NavRowBar *new_rb = nullptr;
    for (const auto &rb : s_row_bars) {
        if (rb.idx == s_rendered_sel) old_rb = &rb;
        if (rb.idx == new_sel)        new_rb = &rb;
    }
    if (!new_rb || !new_rb->bar) return false;

    pocketscribe::NavScreenBuffer text_buf = s_nav.render(s_rendered_w, s_rendered_h);
    if (text_buf.footer != s_rendered_footer) return false;

    if (old_rb && old_rb != new_rb) {
        if (old_rb->bar) lv_obj_add_flag(old_rb->bar, LV_OBJ_FLAG_HIDDEN);
        if (old_rb->box_on_select && old_rb->card) {
            lv_obj_set_style_border_width(old_rb->card, 0, 0);
        }
    }
    lv_obj_remove_flag(new_rb->bar, LV_OBJ_FLAG_HIDDEN);
    if (new_rb->box_on_select && new_rb->card) {
        lv_obj_set_style_border_width(new_rb->card, 2, 0);
    }
    s_rendered_sel = new_sel;
    return true;
}

static bool try_fast_prompt_update(void)
{
    if (!s_overlay || !s_lbl_ftr) return false;
    if (!nav_prompt_active() || !s_rendered_prompt) return false;
    if (s_rendered_mode != s_nav.mode()) return false;
    if (s_rendered_moving != s_nav.moving_binder_file()) return false;

    lv_display_t *disp = lv_display_get_default();
    int w = disp ? lv_display_get_horizontal_resolution(disp) : 800;
    int h = disp ? lv_display_get_vertical_resolution(disp) : 480;
    if (w != s_rendered_w || h != s_rendered_h) return false;

    if (s_lbl_prompt_val) {
        std::string draft = s_nav.editing_synopsis() ? s_nav.synopsis_draft() : s_nav.name_draft();
        std::string line = "> " + draft + "_";
        lv_label_set_text(s_lbl_prompt_val, line.c_str());
    }
    pocketscribe::NavScreenBuffer text_buf = s_nav.render(w, h);
    if (text_buf.footer != s_rendered_footer) {
        lv_label_set_text(s_lbl_ftr, text_buf.footer.c_str());
        s_rendered_footer = text_buf.footer;
    }
    return true;
}

static const lv_font_t *ps_title_font(void)
{
    return &lv_font_montserrat_24;
}

static const lv_font_t *ps_meta_font(void)
{
    return &lv_font_montserrat_18;
}

static lv_obj_t *add_icon(lv_obj_t *parent, const lv_image_dsc_t *dsc)
{
    lv_obj_t *img = lv_image_create(parent);
    lv_image_set_src(img, dsc);
    return img;
}

static void add_h_rule(lv_obj_t *parent, int x, int y, int w)
{
    lv_obj_t *line = lv_obj_create(parent);
    lv_obj_set_pos(line, x, y);
    lv_obj_set_size(line, w, 2);
    lv_obj_set_style_bg_color(line, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(line, 0, 0);
    lv_obj_set_style_radius(line, 0, 0);
    lv_obj_remove_flag(line, LV_OBJ_FLAG_SCROLLABLE);
}

static std::string battery_badge_str(void)
{
#if defined(CONFIG_DRAFTLING_HAS_BATTERY)
    int pct = battery_read_percent();
    if (pct >= 0) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%d%%", pct);
        return std::string(buf);
    }
#endif
    return "";
}

static void paint_overlay(void)
{
    lv_display_t *disp = lv_display_get_default();
    int w = disp ? lv_display_get_horizontal_resolution(disp) : 800;
    int h = disp ? lv_display_get_vertical_resolution(disp) : 480;

    lv_obj_t *active_scr = lv_screen_active();
    if (!active_scr) return;
    if (s_overlay && lv_obj_get_parent(s_overlay) != active_scr) {
        lv_obj_delete(s_overlay);
        s_overlay = nullptr;
        s_row_bars.clear();
        s_lbl_ftr = nullptr;
        s_lbl_prompt_val = nullptr;
    }
    if (!s_overlay) {
        s_overlay = lv_obj_create(active_scr);
        lv_obj_add_event_cb(s_overlay, on_overlay_delete, LV_EVENT_DELETE, nullptr);
        lv_obj_set_pos(s_overlay, 0, 0);
        lv_obj_set_style_bg_color(s_overlay, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(s_overlay, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(s_overlay, 0, 0);
        lv_obj_set_style_radius(s_overlay, 0, 0);
        lv_obj_set_style_pad_all(s_overlay, 0, 0);
        lv_obj_remove_flag(s_overlay, LV_OBJ_FLAG_SCROLLABLE);
    }
    lv_obj_set_size(s_overlay, w, h);
    lv_obj_clean(s_overlay);
    s_row_bars.clear();
    s_lbl_ftr = nullptr;
    s_lbl_prompt_val = nullptr;

    const int content_w = w;
    const int header_h = 42;
    const int footer_h = 36;
    const int body_h   = std::max(40, h - header_h - footer_h);
    const bool compact = (content_w < 540);
    const lv_font_t *title_font = ps_title_font();
    const lv_font_t *meta_font  = ps_meta_font();

    /* ---- Top Breadcrumb Header ---- */
    lv_obj_t *hdr = make_1bit_box(s_overlay, 0, 0, content_w, header_h);
    add_h_rule(s_overlay, 0, header_h - 2, content_w);

    std::string left_crumb;
    std::string right_cue;
    std::string batt = battery_badge_str();
    bool kbd_on = ble_keyboard_is_connected();

    if (s_nav.mode() == pocketscribe::NavMode::Homescreen) {
        left_crumb = "PocketScribe > Projects";
    } else if (s_nav.mode() == pocketscribe::NavMode::Binder) {
        left_crumb = compact
            ? ("Binder > " + s_nav.binder().project_name())
            : ("Projects > " + s_nav.binder().project_name() + " > Binder");
        right_cue = pocketscribe::format_num_commas(s_nav.binder().total_words()) + "w";
    } else if (s_nav.mode() == pocketscribe::NavMode::Outliner) {
        const std::string &proj = s_nav.outliner().project_name();
        const std::string &folder = s_nav.outliner().folder_rel_path();
        if (compact) {
            left_crumb = "Outliner > " + (folder.empty() ? proj : folder);
        } else {
            left_crumb = folder.empty()
                             ? (proj + " > Outliner")
                             : (proj + " > " + folder + " > Outliner");
        }
        right_cue = pocketscribe::format_num_commas(s_nav.outliner().folder_words()) + "w";
    }

    int right_reserved = 10;
    if (!batt.empty()) {
        lv_obj_t *lbl_batt = lv_label_create(hdr);
        lv_label_set_text(lbl_batt, batt.c_str());
        lv_obj_set_style_text_font(lbl_batt, meta_font, 0);
        lv_obj_set_style_text_color(lbl_batt, lv_color_black(), 0);
        lv_obj_align(lbl_batt, LV_ALIGN_RIGHT_MID, -right_reserved, 0);
        right_reserved += (int)batt.size() * 10 + 4;

        lv_obj_t *ic_batt = add_icon(hdr, &ps_icon_battery);
        lv_obj_align(ic_batt, LV_ALIGN_RIGHT_MID, -right_reserved, 0);
        right_reserved += 22;
    }
    if (kbd_on) {
        lv_obj_t *ic_kbd = add_icon(hdr, &ps_icon_kbd);
        lv_obj_align(ic_kbd, LV_ALIGN_RIGHT_MID, -right_reserved, 0);
        right_reserved += 24;
    }

    lv_obj_t *lbl_hl = lv_label_create(hdr);
    lv_label_set_text(lbl_hl, left_crumb.c_str());
    lv_label_set_long_mode(lbl_hl, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_font(lbl_hl, meta_font, 0);
    lv_obj_set_style_text_color(lbl_hl, lv_color_black(), 0);
    lv_obj_set_width(lbl_hl, right_cue.empty()
                                 ? std::max(120, content_w - right_reserved - 14)
                                 : (compact ? std::max(100, content_w - right_reserved - 170)
                                            : content_w / 2 + 20));
    lv_obj_align(lbl_hl, LV_ALIGN_LEFT_MID, 10, 0);

    if (!right_cue.empty()) {
        lv_obj_t *lbl_hr = lv_label_create(hdr);
        lv_label_set_text(lbl_hr, right_cue.c_str());
        lv_obj_set_style_text_font(lbl_hr, meta_font, 0);
        lv_obj_set_style_text_color(lbl_hr, lv_color_black(), 0);
        lv_obj_align(lbl_hr, LV_ALIGN_RIGHT_MID, -right_reserved, 0);
    }

    /* ---- Body Container ---- */
    lv_obj_t *body = make_1bit_box(s_overlay, 0, header_h, content_w, body_h);
    lv_obj_set_style_pad_hor(body, 14, 0);
    lv_obj_set_style_pad_ver(body, 10, 0);

    const int inner_w = content_w - 28;

    if (s_nav.editing_synopsis() || s_nav.creating_project() || s_nav.creating_scene() ||
        s_nav.creating_binder_file() || s_nav.creating_binder_folder()) {
        lv_obj_t *box = make_1bit_box(body, 0, 8, inner_w, 104);
        lv_obj_set_style_border_width(box, 2, 0);
        lv_obj_set_style_border_color(box, lv_color_black(), 0);
        lv_obj_set_style_pad_all(box, 12, 0);
        add_left_selection_bar(box, 104, SIZE_MAX, true);

        const char *title = s_nav.editing_synopsis()
                                ? "Edit Beat Tag:"
                                : (s_nav.creating_project()
                                       ? "New Project Name:"
                                       : (s_nav.creating_binder_folder()
                                              ? "New Folder Name:"
                                              : (s_nav.creating_binder_file()
                                                     ? "New File Title:"
                                                     : "New Beat Title:")));
        std::string draft = s_nav.editing_synopsis() ? s_nav.synopsis_draft() : s_nav.name_draft();

        lv_obj_t *t = lv_label_create(box);
        lv_label_set_text(t, title);
        lv_obj_set_style_text_font(t, title_font, 0);
        lv_obj_set_style_text_color(t, lv_color_black(), 0);
        lv_obj_set_pos(t, 10, 0);

        lv_obj_t *inp = lv_label_create(box);
        s_lbl_prompt_val = inp;
        std::string line = "> " + draft + "_";
        lv_label_set_text(inp, line.c_str());
        lv_label_set_long_mode(inp, LV_LABEL_LONG_WRAP);
        lv_obj_set_width(inp, inner_w - 32);
        lv_obj_set_style_text_font(inp, meta_font, 0);
        lv_obj_set_style_text_color(inp, lv_color_black(), 0);
        lv_obj_set_pos(inp, 10, 32);
    } else if (s_nav.mode() == pocketscribe::NavMode::Homescreen) {
        const auto &rows = s_nav.homescreen().rows();
        const int card_h = 80;
        const int card_gap = 7;
        const int action_h = 48;
        int max_cards = std::max(1, (body_h - action_h - 20) / (card_h + card_gap));
        size_t active_idx = s_nav.home_new_row_selected()
                                ? (rows.empty() ? 0 : rows.size() - 1)
                                : s_nav.homescreen().cursor();
        size_t start = (active_idx / (size_t)max_cards) * (size_t)max_cards;
        size_t end = std::min(rows.size(), start + (size_t)max_cards);

        int y = 0;
        for (size_t i = start; i < end; i++) {
            const auto &r = rows[i];
            bool sel = (!s_nav.home_new_row_selected() && i == s_nav.homescreen().cursor());
            lv_obj_t *card = make_1bit_box(body, 0, y, inner_w, card_h);
            lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(card, on_card_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
            add_left_selection_bar(card, card_h, i, sel, true);

            lv_obj_t *ic_proj = add_icon(card, &ps_icon_project);
            lv_obj_set_pos(ic_proj, 17, 15);

            lv_obj_t *l1 = lv_label_create(card);
            lv_label_set_text(l1, r.label.c_str());
            lv_label_set_long_mode(l1, LV_LABEL_LONG_CLIP);
            lv_obj_set_width(l1, std::max(80, inner_w - 60));
            lv_obj_set_style_text_font(l1, title_font, 0);
            lv_obj_set_style_text_color(l1, lv_color_black(), 0);
            lv_obj_set_pos(l1, 42, 9);

            char meta[96];
            if (!r.last_file.empty() && !compact) {
                snprintf(meta, sizeof(meta), "%u docs  |  %s words  |  Last: %s",
                         (unsigned)r.doc_count,
                         pocketscribe::format_num_commas(r.total_words).c_str(),
                         r.last_file.c_str());
            } else {
                snprintf(meta, sizeof(meta), "%u docs  |  %s words",
                         (unsigned)r.doc_count,
                         pocketscribe::format_num_commas(r.total_words).c_str());
            }
            lv_obj_t *l2 = lv_label_create(card);
            lv_label_set_text(l2, meta);
            lv_label_set_long_mode(l2, LV_LABEL_LONG_CLIP);
            lv_obj_set_width(l2, inner_w - 34);
            lv_obj_set_style_text_font(l2, meta_font, 0);
            lv_obj_set_style_text_color(l2, lv_color_black(), 0);
            lv_obj_set_pos(l2, 17, 45);

            y += card_h + card_gap;
        }

        /* Rolodex + New project action row (shown on the last page) */
        if (end == rows.size()) {
            bool new_sel = s_nav.home_new_row_selected();
            lv_obj_t *new_row = make_1bit_box(body, 0, y, inner_w, action_h);
            lv_obj_add_flag(new_row, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(new_row, on_card_click, LV_EVENT_CLICKED, (void *)(intptr_t)rows.size());
            add_left_selection_bar(new_row, action_h, rows.size(), new_sel, true);

            lv_obj_t *nl = lv_label_create(new_row);
            lv_label_set_text(nl, "+ New project");
            lv_obj_set_style_text_font(nl, title_font, 0);
            lv_obj_set_style_text_color(nl, lv_color_black(), 0);
            lv_obj_align(nl, LV_ALIGN_LEFT_MID, 19, 0);
        }
    } else if (s_nav.mode() == pocketscribe::NavMode::Binder && s_nav.moving_binder_file()) {
        const auto &targets = s_nav.move_targets();
        const pocketscribe::BinderRow *sel_row = s_nav.binder().selected();
        std::string title = sel_row ? ("Move \"" + sel_row->name + "\" to:") : "Move file to:";
        lv_obj_t *tl = lv_label_create(body);
        lv_label_set_text(tl, title.c_str());
        lv_obj_set_style_text_font(tl, title_font, 0);
        lv_obj_set_style_text_color(tl, lv_color_black(), 0);
        lv_obj_set_pos(tl, 4, 2);

        const int row_h = 47;
        int max_rows = std::max(1, (body_h - 46) / (row_h + 3));
        size_t start = (s_nav.move_cursor() / (size_t)max_rows) * (size_t)max_rows;
        size_t end = std::min(targets.size(), start + (size_t)max_rows);
        int y = 38;
        for (size_t i = start; i < end; i++) {
            bool sel = (i == s_nav.move_cursor());
            lv_obj_t *row_obj = make_1bit_box(body, 0, y, inner_w, row_h);
            lv_obj_add_flag(row_obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(row_obj, on_card_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
            add_left_selection_bar(row_obj, row_h, i, sel, true);

            std::string lbl_txt = targets[i].empty()
                                      ? "(Project Root)"
                                      : (targets[i] + "/");
            if (sel_row && targets[i] == sel_row->parent_folder) {
                lbl_txt += "  (current)";
            }
            lv_obj_t *ic = add_icon(row_obj, &ps_icon_folder_closed);
            lv_obj_align(ic, LV_ALIGN_LEFT_MID, 17, 0);

            lv_obj_t *ll = lv_label_create(row_obj);
            lv_label_set_text(ll, lbl_txt.c_str());
            lv_label_set_long_mode(ll, LV_LABEL_LONG_CLIP);
            lv_obj_set_width(ll, inner_w - 54);
            lv_obj_set_style_text_font(ll, title_font, 0);
            lv_obj_set_style_text_color(ll, lv_color_black(), 0);
            lv_obj_align(ll, LV_ALIGN_LEFT_MID, 42, 0);
            y += row_h + 3;
        }
    } else if (s_nav.mode() == pocketscribe::NavMode::Binder) {
        const auto &rows = s_nav.binder().rows();
        if (rows.empty()) {
            lv_obj_t *emp = lv_label_create(body);
            lv_label_set_text(emp, "  (Project folder is empty)");
            lv_obj_set_style_text_font(emp, meta_font, 0);
            lv_obj_set_style_text_color(emp, lv_color_black(), 0);
        } else {
            const int row_h = 47;
            int max_rows = std::max(1, (body_h - 14) / (row_h + 3));
            size_t start = (s_nav.binder().cursor() / (size_t)max_rows) * (size_t)max_rows;
            size_t end = std::min(rows.size(), start + (size_t)max_rows);
            int y = 0;
            for (size_t i = start; i < end; i++) {
                const auto &r = rows[i];
                bool sel = (i == s_nav.binder().cursor());
                lv_obj_t *row_obj = make_1bit_box(body, 0, y, inner_w, row_h);
                lv_obj_add_flag(row_obj, LV_OBJ_FLAG_CLICKABLE);
                lv_obj_add_event_cb(row_obj, on_card_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
                add_left_selection_bar(row_obj, row_h, i, sel, true);

                int indent_px = 17 + r.depth * 19;
                const lv_image_dsc_t *ic_dsc = r.is_dir
                    ? (r.expanded ? &ps_icon_folder_open : &ps_icon_folder_closed)
                    : &ps_icon_scene;
                lv_obj_t *ic = add_icon(row_obj, ic_dsc);
                lv_obj_align(ic, LV_ALIGN_LEFT_MID, indent_px, 0);

                lv_obj_t *ll = lv_label_create(row_obj);
                lv_label_set_text(ll, r.name.c_str());
                lv_label_set_long_mode(ll, LV_LABEL_LONG_CLIP);
                lv_obj_set_width(ll, std::max(60, inner_w - (indent_px + 25) - 150));
                lv_obj_set_style_text_font(ll, title_font, 0);
                lv_obj_set_style_text_color(ll, lv_color_black(), 0);
                lv_obj_align(ll, LV_ALIGN_LEFT_MID, indent_px + 25, 0);

                std::string right_txt;
                if (!r.status.empty() && !r.is_dir) {
                    right_txt = "[" + pocketscribe::uppercase_ascii(r.status) + "] ";
                }
                if (r.words > 0 || !r.is_dir) {
                    right_txt += pocketscribe::format_num_commas(r.words) + "w";
                }
                if (!right_txt.empty()) {
                    lv_obj_t *rl = lv_label_create(row_obj);
                    lv_label_set_text(rl, right_txt.c_str());
                    lv_obj_set_style_text_font(rl, meta_font, 0);
                    lv_obj_set_style_text_color(rl, lv_color_black(), 0);
                    lv_obj_align(rl, LV_ALIGN_RIGHT_MID, -14, 0);
                }
                y += row_h + 3;
            }
        }
    } else if (s_nav.mode() == pocketscribe::NavMode::Outliner) {
        const auto &items = s_nav.outliner().items();
        const lv_font_t *out_title_font = &lv_font_montserrat_24;
        const lv_font_t *out_meta_font  = &lv_font_montserrat_18;
        const int card_h = 78;
        const int card_gap = 6;
        const int action_h = 48;
        int max_cards = std::max(1, (body_h - action_h - 12) / (card_h + card_gap));
        size_t active_idx = s_nav.outliner_new_row_selected()
                                ? (items.empty() ? 0 : items.size() - 1)
                                : s_nav.outliner().cursor();
        size_t start = (active_idx / (size_t)max_cards) * (size_t)max_cards;
        size_t end = std::min(items.size(), start + (size_t)max_cards);

        int y = 0;
        for (size_t i = start; i < end; i++) {
            const auto &it = items[i];
            bool sel = (!s_nav.outliner_new_row_selected() && i == s_nav.outliner().cursor());
            lv_obj_t *card = make_1bit_box(body, 0, y, inner_w, card_h);
            lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(card, on_card_click, LV_EVENT_CLICKED, (void *)(intptr_t)i);
            add_left_selection_bar(card, card_h, i, sel, true);

            std::string right_meta;
            if (!it.flag.empty()) {
                right_meta = "[" + pocketscribe::uppercase_ascii(it.flag) + "] ";
            }
            if (it.target > 0) {
                right_meta += pocketscribe::format_num_commas(it.words) + "/" +
                              pocketscribe::format_num_commas(it.target) + "w";
            } else {
                right_meta += pocketscribe::format_num_commas(it.words) + "w";
            }

            lv_obj_t *ic_scene = add_icon(card, &ps_icon_scene);
            lv_obj_set_pos(ic_scene, 17, 15);

            lv_obj_t *l1 = lv_label_create(card);
            lv_label_set_text(l1, it.title.c_str());
            lv_label_set_long_mode(l1, LV_LABEL_LONG_CLIP);
            lv_obj_set_width(l1, std::max(80, inner_w - 245));
            lv_obj_set_style_text_font(l1, out_title_font, 0);
            lv_obj_set_style_text_color(l1, lv_color_black(), 0);
            lv_obj_set_pos(l1, 42, 9);

            lv_obj_t *rm = lv_label_create(card);
            lv_label_set_text(rm, right_meta.c_str());
            lv_obj_set_style_text_font(rm, out_meta_font, 0);
            lv_obj_set_style_text_color(rm, lv_color_black(), 0);
            lv_obj_align(rm, LV_ALIGN_TOP_RIGHT, -14, 13);

            std::string syn = it.synopsis.empty()
                                  ? "(No synopsis - press E to add)"
                                  : ("\"" + it.synopsis + "\"");
            lv_obj_t *l2 = lv_label_create(card);
            lv_label_set_text(l2, syn.c_str());
            lv_label_set_long_mode(l2, LV_LABEL_LONG_CLIP);
            lv_obj_set_width(l2, inner_w - 34);
            lv_obj_set_style_text_font(l2, out_meta_font, 0);
            lv_obj_set_style_text_color(l2, lv_color_black(), 0);
            lv_obj_set_pos(l2, 17, 44);

            y += card_h + card_gap;
        }

        /* Rolodex + New scene action row (shown on the last page) */
        if (end == items.size()) {
            bool new_sel = s_nav.outliner_new_row_selected();
            lv_obj_t *new_row = make_1bit_box(body, 0, y, inner_w, action_h);
            lv_obj_add_flag(new_row, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(new_row, on_card_click, LV_EVENT_CLICKED, (void *)(intptr_t)items.size());
            add_left_selection_bar(new_row, action_h, items.size(), new_sel, true);

            lv_obj_t *nl = lv_label_create(new_row);
            lv_label_set_text(nl, "+ New beat");
            lv_obj_set_style_text_font(nl, out_title_font, 0);
            lv_obj_set_style_text_color(nl, lv_color_black(), 0);
            lv_obj_align(nl, LV_ALIGN_LEFT_MID, 19, 0);
        }
    }

    /* ---- Bottom Shortcut Footer Bar ---- */
    lv_obj_t *ftr = make_1bit_box(s_overlay, 0, h - footer_h, content_w, footer_h);
    add_h_rule(s_overlay, 0, h - footer_h, content_w);

    pocketscribe::NavScreenBuffer text_buf = s_nav.render(content_w, h);
    s_lbl_ftr = lv_label_create(ftr);
    lv_label_set_text(s_lbl_ftr, s_modal_status.empty() ? text_buf.footer.c_str() : s_modal_status.c_str());
    lv_label_set_long_mode(s_lbl_ftr, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(s_lbl_ftr, content_w - 20);
    lv_obj_set_style_text_font(s_lbl_ftr, meta_font, 0);
    lv_obj_set_style_text_color(s_lbl_ftr, lv_color_black(), 0);
    lv_obj_align(s_lbl_ftr, LV_ALIGN_LEFT_MID, 10, 0);

    s_rendered_mode   = s_nav.mode();
    s_rendered_moving = s_nav.moving_binder_file();
    s_rendered_prompt = nav_prompt_active();
    s_rendered_sel    = current_nav_sel_idx();
    s_rendered_footer = text_buf.footer;
    s_rendered_w      = content_w;
    s_rendered_h      = h;

    lv_obj_move_foreground(s_overlay);
}

static pocketscribe::NavKey translate_kb_event(const kb_event_t *ev)
{
    pocketscribe::NavKey k;
    uint8_t alt_mask = kb_layout_has_altgr() ? KB_MOD_LALT
                                             : (KB_MOD_LALT | KB_MOD_RALT);
    k.alt  = (ev->modifier & alt_mask) != 0;
    k.ctrl = (ev->modifier & (KB_MOD_LCTRL | KB_MOD_RCTRL)) != 0;

    switch (ev->keycode) {
    case KB_KEY_UP:        k.code = (k.ctrl && !k.alt) ? pocketscribe::NavKeyCode::PageUp   : pocketscribe::NavKeyCode::Up;   return k;
    case KB_KEY_DOWN:      k.code = (k.ctrl && !k.alt) ? pocketscribe::NavKeyCode::PageDown : pocketscribe::NavKeyCode::Down; return k;
    case KB_KEY_PAGEUP:    k.code = pocketscribe::NavKeyCode::PageUp;    return k;
    case KB_KEY_PAGEDOWN:  k.code = pocketscribe::NavKeyCode::PageDown;  return k;
    case KB_KEY_LEFT:      k.code = pocketscribe::NavKeyCode::Left;      return k;
    case KB_KEY_RIGHT:     k.code = pocketscribe::NavKeyCode::Right;     return k;
    case KB_KEY_ENTER:
    case KB_KEY_KP_ENTER:  k.code = pocketscribe::NavKeyCode::Enter;     return k;
    case KB_KEY_ESCAPE:    k.code = pocketscribe::NavKeyCode::Escape;    return k;
    case KB_KEY_TAB:       k.code = pocketscribe::NavKeyCode::Tab;       return k;
    case KB_KEY_SPACE:     k.code = pocketscribe::NavKeyCode::Space;     return k;
    case KB_KEY_BACKSPACE: k.code = pocketscribe::NavKeyCode::Backspace; return k;
    default: break;
    }

    char sc = kb_layout_shortcut_char(ev->keycode);
    if (k.alt && sc) {
        k.code = pocketscribe::NavKeyCode::Char;
        k.ch = sc;
        return k;
    }
    if (!k.alt && !k.ctrl) {
        const char *txt = kb_layout_translate(ev->keycode, ev->modifier);
        if (txt && txt[0] >= 0x20 && txt[0] < 0x7F && txt[1] == '\0') {
            k.code = pocketscribe::NavKeyCode::Char;
            k.ch = txt[0];
            return k;
        }
    }
    if (ev->character >= 0x20 && ev->character < 0x7F) {
        k.code = pocketscribe::NavKeyCode::Char;
        k.ch = ev->character;
        return k;
    }
    if (sc) {
        k.code = pocketscribe::NavKeyCode::Char;
        k.ch = sc;
    }
    return k;
}

static void dispatch_nav_key(const pocketscribe::NavKey &k)
{
    if (!s_nav.is_open()) return;
    pocketscribe::NavResult res = s_nav.handle_key(k);

    switch (res.action) {
    case pocketscribe::NavAction::Redraw:
        if ((k.code == pocketscribe::NavKeyCode::Up || k.code == pocketscribe::NavKeyCode::Down) &&
            try_fast_selection_update()) {
            break;
        }
        if (try_fast_prompt_update()) {
            break;
        }
        paint_overlay();
        break;
    case pocketscribe::NavAction::Close:
        destroy_overlay();
        break;
    case pocketscribe::NavAction::OpenFile:
        destroy_overlay();
        if (s_on_file) {
            s_on_file(res.abs_path.c_str(), res.project_name.c_str(), res.rel_path.c_str());
        }
        break;
    case pocketscribe::NavAction::OpenProject:
        destroy_overlay();
        if (s_on_project) {
            s_on_project(res.project_name.c_str(), res.rel_path.c_str());
        }
        break;
    case pocketscribe::NavAction::None:
        break;
    }
}

extern "C" bool pocketscribe_modal_is_open(void)
{
    return s_nav.is_open();
}

extern "C" void pocketscribe_modal_set_has_active_editor(bool has_editor)
{
    s_nav.set_has_active_editor(has_editor);
}

extern "C" void pocketscribe_modal_repaint(void)
{
    if (s_nav.is_open()) {
        paint_overlay();
    }
}

extern "C" void pocketscribe_modal_set_status(const char *msg)
{
    s_modal_status = (msg && msg[0]) ? msg : "";
    if (s_nav.is_open() && s_overlay && s_lbl_ftr) {
        lv_label_set_text(s_lbl_ftr,
                          s_modal_status.empty() ? s_rendered_footer.c_str()
                                                 : s_modal_status.c_str());
    }
}

extern "C" void pocketscribe_modal_open_homescreen(const char *sd_root,
                                                   const char *current_project,
                                                   pocketscribe_open_file_cb_t on_open_file,
                                                   pocketscribe_open_project_cb_t on_open_project)
{
    s_on_file = on_open_file;
    s_on_project = on_open_project;
    s_nav.open_homescreen(sd_root ? sd_root : "/sdcard",
                          current_project ? current_project : "");
    paint_overlay();
}

extern "C" void pocketscribe_modal_open_binder(const char *project_root,
                                               const char *project_name,
                                               const char *active_rel_file,
                                               pocketscribe_open_file_cb_t on_open_file,
                                               pocketscribe_open_project_cb_t on_open_project)
{
    s_on_file = on_open_file;
    s_on_project = on_open_project;
    s_nav.open_binder(project_root ? project_root : "",
                      project_name ? project_name : "",
                      active_rel_file ? active_rel_file : "");
    paint_overlay();
}

extern "C" void pocketscribe_modal_open_outliner(const char *project_root,
                                                 const char *project_name,
                                                 const char *folder_rel_path,
                                                 const char *active_rel_file,
                                                 pocketscribe_open_file_cb_t on_open_file,
                                                 pocketscribe_open_project_cb_t on_open_project)
{
    s_on_file = on_open_file;
    s_on_project = on_open_project;
    s_nav.open_outliner(project_root ? project_root : "",
                        project_name ? project_name : "",
                        folder_rel_path ? folder_rel_path : "",
                        active_rel_file ? active_rel_file : "");
    paint_overlay();
}

extern "C" void pocketscribe_modal_handle_key(const void *kb_event)
{
    if (!kb_event || !s_nav.is_open()) return;
    pocketscribe::NavKey k = translate_kb_event((const kb_event_t *)kb_event);
    dispatch_nav_key(k);
}

extern "C" void pocketscribe_modal_close(void)
{
    s_nav.close();
    destroy_overlay();
}

extern "C" void pocketscribe_modal_on_project_synced(const char *project_root)
{
    if (!project_root || !project_root[0]) return;
    if (s_nav.on_project_synced(project_root)) {
        paint_overlay();
    }
}

extern "C" bool pocketscribe_modal_get_project(char *out, size_t n)
{
    if (!out || n == 0 || !s_nav.is_open()) return false;
    std::string name = s_nav.active_project_name();
    if (name.empty()) return false;
    return snprintf(out, n, "%s", name.c_str()) < (int)n;
}

#endif /* !POCKETSCRIBE_HOST_TEST */
