/* pocketscribe_nav.cpp -- Phase 2 Modal Navigation & LVGL Overlay (US-008). */
#include "pocketscribe_nav.h"

#include <algorithm>
#include <cctype>
#include <cstring>

#ifndef POCKETSCRIBE_HOST_TEST
#include <lvgl.h>
#include "ble_keyboard.h"
#include "display.h"
#include "kb_layout.h"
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
    editing_synopsis_ = false;
    sd_root_ = sd_root;
    home_.refresh(sd_root, current_project);
    mode_ = NavMode::Homescreen;
}

void NavController::open_binder(const std::string &project_root,
                                const std::string &project_name,
                                const std::string &active_rel_file)
{
    if (mode_ == NavMode::Outliner) outliner_.flush();
    editing_synopsis_ = false;
    project_root_ = project_root;
    project_name_ = project_name;
    binder_.load(project_root, project_name, active_rel_file);
    mode_ = NavMode::Binder;
}

void NavController::open_outliner(const std::string &project_root,
                                  const std::string &project_name,
                                  const std::string &folder_rel_path,
                                  const std::string &active_rel_file)
{
    if (mode_ == NavMode::Outliner) outliner_.flush();
    editing_synopsis_ = false;
    project_root_ = project_root;
    project_name_ = project_name;
    std::string folder = folder_rel_path.empty()
                             ? parent_dir_of(active_rel_file)
                             : folder_rel_path;
    outliner_.load(project_root, project_name, folder, active_rel_file);
    mode_ = NavMode::Outliner;
}

void NavController::close()
{
    if (mode_ == NavMode::Outliner) {
        outliner_.flush();
    }
    editing_synopsis_ = false;
    synopsis_draft_.clear();
    mode_ = NavMode::None;
}

void NavController::flip_binder_to_outliner()
{
    std::string folder, scene;
    binder_.outliner_context(folder, scene);
    outliner_.load(project_root_, project_name_, folder, scene);
    editing_synopsis_ = false;
    mode_ = NavMode::Outliner;
}

void NavController::flip_outliner_to_binder()
{
    std::string scene;
    if (const OutlinerItem *sel = outliner_.selected()) {
        scene = sel->rel_path;
    }
    outliner_.flush();
    editing_synopsis_ = false;
    binder_.load(project_root_, project_name_, scene);
    if (!scene.empty()) binder_.select_path(scene);
    mode_ = NavMode::Binder;
}

NavResult NavController::handle_key(const NavKey &key)
{
    if (mode_ == NavMode::None) return NavResult{NavAction::None, "", "", ""};
    if (editing_synopsis_) return handle_synopsis_edit_key(key);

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
        close();
        return NavResult{NavAction::Close, "", "", ""};
    }
    if (key.code == NavKeyCode::Up) {
        home_.move_cursor(-1);
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Down) {
        home_.move_cursor(1);
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Space ||
        (!key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
         (key.ch == 's' || key.ch == 'S'))) {
        if (home_.toggle_selected_sync()) {
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
        (key.ch == 'b' || key.ch == 'B')) {
        if (const HomeProjectRow *sel = home_.selected()) {
            open_binder(sel->root_path, sel->name, sel->last_file);
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (key.code == NavKeyCode::Enter) {
        if (const HomeProjectRow *sel = home_.selected()) {
            NavResult res;
            res.action = NavAction::OpenProject;
            res.project_name = sel->name;
            res.rel_path = sel->last_file;
            res.abs_path = sel->last_file.empty()
                               ? sel->root_path
                               : (sel->root_path + "/" + sel->last_file);
            close();
            return res;
        }
    }
    return NavResult{NavAction::None, "", "", ""};
}

NavResult NavController::handle_binder_key(const NavKey &key)
{
    if (key.code == NavKeyCode::Escape) {
        close();
        return NavResult{NavAction::Close, "", "", ""};
    }
    if (key.code == NavKeyCode::Tab ||
        (key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
         (key.ch == 'o' || key.ch == 'O'))) {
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
        close();
        return NavResult{NavAction::Close, "", "", ""};
    }
    if (key.code == NavKeyCode::Tab ||
        (key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
         (key.ch == 'b' || key.ch == 'B'))) {
        flip_outliner_to_binder();
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.alt && !key.ctrl && key.code == NavKeyCode::Up) {
        if (outliner_.reorder_selected(-1)) {
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (key.alt && !key.ctrl && key.code == NavKeyCode::Down) {
        if (outliner_.reorder_selected(1)) {
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (key.code == NavKeyCode::Up) {
        outliner_.move_cursor(-1);
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (key.code == NavKeyCode::Down) {
        outliner_.move_cursor(1);
        return NavResult{NavAction::Redraw, "", "", ""};
    }
    if (!key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
        (key.ch == 's' || key.ch == 'S')) {
        if (!outliner_.empty()) {
            outliner_.cycle_selected_flag();
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (!key.alt && !key.ctrl && key.code == NavKeyCode::Char &&
        (key.ch == 'e' || key.ch == 'E')) {
        if (const OutlinerItem *sel = outliner_.selected()) {
            editing_synopsis_ = true;
            synopsis_draft_ = sel->synopsis;
            return NavResult{NavAction::Redraw, "", "", ""};
        }
        return NavResult{NavAction::None, "", "", ""};
    }
    if (key.code == NavKeyCode::Enter) {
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

NavScreenBuffer NavController::render(int width_px, int height_px) const
{
    NavScreenBuffer buf;
    buf.portrait = (height_px > width_px);
    /* Calibrated for 800x480 (~58 cols, 16 body lines) and 480x800 (~34 cols, 26 body lines). */
    buf.cols = buf.portrait ? std::max(28, width_px / 14) : std::max(46, width_px / 13);
    int max_lines = buf.portrait ? std::max(16, (height_px - 100) / 24)
                                 : std::max(10, (height_px - 90) / 24);

    if (mode_ == NavMode::Homescreen) {
        buf.header = HomeScreenModel::format_header(home_.rows().size(), buf.cols);
        buf.footer = HomeScreenModel::format_footer(buf.cols);
        if (home_.empty()) {
            buf.body.push_back("  (No Obsidian projects found on SD card)");
            return buf;
        }
        size_t total = home_.rows().size();
        size_t start = (home_.cursor() >= (size_t)max_lines)
                           ? (home_.cursor() - (size_t)max_lines + 1)
                           : 0;
        size_t end = std::min(total, start + (size_t)max_lines);
        for (size_t i = start; i < end; i++) {
            buf.body.push_back(HomeScreenModel::format_row(
                home_.rows()[i], i == home_.cursor(), buf.cols));
        }
        return buf;
    }

    if (mode_ == NavMode::Binder) {
        buf.header = binder_.format_header(buf.cols);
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
        if (editing_synopsis_) {
            buf.footer = "[Enter] Save Synopsis  [Esc] Cancel";
            buf.body.push_back("Edit Synopsis:");
            buf.body.push_back("> " + synopsis_draft_ + "_");
            return buf;
        }
        buf.footer = OutlinerModel::format_footer(buf.cols);
        if (outliner_.empty()) {
            buf.body.push_back("  (No scenes in this folder)");
            return buf;
        }
        /* Render cards around cursor fitting within max_lines. */
        size_t cards_per_page = std::max<size_t>(1, (size_t)(max_lines / 4));
        size_t start = (outliner_.cursor() >= cards_per_page)
                           ? (outliner_.cursor() - cards_per_page + 1)
                           : 0;
        std::string sep((size_t)buf.cols, '-');
        for (size_t i = start; i < outliner_.items().size(); i++) {
            std::vector<std::string> card = outliner_.format_card(i, buf.cols);
            if (!buf.body.empty() && (int)(buf.body.size() + card.size() + 1) > max_lines) {
                break;
            }
            if (!buf.body.empty()) buf.body.push_back(sep);
            for (const std::string &line : card) {
                buf.body.push_back(line);
            }
        }
        return buf;
    }

    return buf;
}

} /* namespace pocketscribe */

/* ---- LVGL 9.6 Overlay Adapter (compiled on ESP32 & Linux/WASM simulators) ---- */
#ifndef POCKETSCRIBE_HOST_TEST

static pocketscribe::NavController     s_nav;
static lv_obj_t                       *s_overlay    = nullptr;
static lv_obj_t                       *s_lbl_header = nullptr;
static lv_obj_t                       *s_lbl_body   = nullptr;
static lv_obj_t                       *s_lbl_footer = nullptr;
static pocketscribe_open_file_cb_t     s_on_file    = nullptr;
static pocketscribe_open_project_cb_t  s_on_project = nullptr;

static void destroy_overlay(void)
{
    if (s_overlay) {
        lv_obj_delete(s_overlay);
        s_overlay = nullptr;
        s_lbl_header = nullptr;
        s_lbl_body = nullptr;
        s_lbl_footer = nullptr;
    }
    display_request_full_refresh();
}

static void paint_overlay(void)
{
    lv_display_t *disp = lv_display_get_default();
    int w = disp ? lv_display_get_horizontal_resolution(disp) : 800;
    int h = disp ? lv_display_get_vertical_resolution(disp) : 480;

    if (!s_overlay) {
        s_overlay = lv_obj_create(lv_screen_active());
        lv_obj_set_size(s_overlay, w, h);
        lv_obj_set_pos(s_overlay, 0, 0);
        lv_obj_set_style_bg_color(s_overlay, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(s_overlay, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(s_overlay, 1, 0);
        lv_obj_set_style_border_color(s_overlay, lv_color_black(), 0);
        lv_obj_set_style_radius(s_overlay, 0, 0);
        lv_obj_set_style_pad_all(s_overlay, 10, 0);
        lv_obj_remove_flag(s_overlay, LV_OBJ_FLAG_SCROLLABLE);

        s_lbl_header = lv_label_create(s_overlay);
        lv_obj_set_width(s_lbl_header, w - 24);
        lv_obj_align(s_lbl_header, LV_ALIGN_TOP_LEFT, 0, 0);
        lv_obj_set_style_text_color(s_lbl_header, lv_color_black(), 0);

        s_lbl_body = lv_label_create(s_overlay);
        lv_obj_set_width(s_lbl_body, w - 24);
        lv_obj_align(s_lbl_body, LV_ALIGN_TOP_LEFT, 0, 28);
        lv_obj_set_style_text_color(s_lbl_body, lv_color_black(), 0);

        s_lbl_footer = lv_label_create(s_overlay);
        lv_obj_set_width(s_lbl_footer, w - 24);
        lv_obj_align(s_lbl_footer, LV_ALIGN_BOTTOM_LEFT, 0, 0);
        lv_obj_set_style_text_color(s_lbl_footer, lv_color_black(), 0);
    }

    pocketscribe::NavScreenBuffer screen = s_nav.render(w, h);
    lv_label_set_text(s_lbl_header, screen.header.c_str());

    std::string body_text;
    for (size_t i = 0; i < screen.body.size(); i++) {
        if (i > 0) body_text += '\n';
        body_text += screen.body[i];
    }
    lv_label_set_text(s_lbl_body, body_text.c_str());
    lv_label_set_text(s_lbl_footer, screen.footer.c_str());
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
    case KB_KEY_UP:        k.code = pocketscribe::NavKeyCode::Up;        return k;
    case KB_KEY_DOWN:      k.code = pocketscribe::NavKeyCode::Down;      return k;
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

extern "C" bool pocketscribe_modal_is_open(void)
{
    return s_nav.is_open();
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
    display_request_full_refresh();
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
    display_request_full_refresh();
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
    display_request_full_refresh();
}

extern "C" void pocketscribe_modal_handle_key(const void *kb_event)
{
    if (!kb_event || !s_nav.is_open()) return;
    pocketscribe::NavKey k = translate_kb_event((const kb_event_t *)kb_event);
    pocketscribe::NavResult res = s_nav.handle_key(k);

    switch (res.action) {
    case pocketscribe::NavAction::Redraw:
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

extern "C" void pocketscribe_modal_close(void)
{
    s_nav.close();
    destroy_overlay();
}

#endif /* !POCKETSCRIBE_HOST_TEST */
