/* inspector_ui.cpp -- Phase 3 Split-Pane Frontmatter Inspector & Pinned
 * Research Reference (US-009, US-010, US-011, US-012).
 *
 * Strictly isolated from editor.cpp's keystroke path (0 ms typing overhead).
 */
#include "inspector_ui.h"
#include "ps_fs.h"
#include "ps_path.h"
#include "keymap.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>

#ifndef POCKETSCRIBE_HOST_TEST
#include <lvgl.h>
#include "ble_keyboard.h"
#include "display.h"
#include "kb_layout.h"
#endif

namespace pocketscribe {

/* ---- SplitRatio conversions ---- */

std::string split_ratio_to_string(SplitRatio r)
{
    switch (r) {
    case SplitRatio::Half:     return "50/50";
    case SplitRatio::TwoThirds:return "2/3";
    case SplitRatio::OneThird: return "1/3";
    }
    return "2/3";
}

SplitRatio split_ratio_from_string(const std::string &s)
{
    if (s == "50/50" || s == "1/2") return SplitRatio::Half;
    if (s == "1/3")                 return SplitRatio::OneThird;
    return SplitRatio::TwoThirds;
}

int split_ratio_to_draftling_mode(SplitRatio r)
{
    /* Matches editor_ui.cpp split_mode_t:
     * SPLIT_NONE=0, SPLIT_HALF=1, SPLIT_LEFT_2_3=2, SPLIT_LEFT_1_3=3 */
    switch (r) {
    case SplitRatio::Half:     return 1;
    case SplitRatio::TwoThirds:return 2;
    case SplitRatio::OneThird: return 3;
    }
    return 2;
}

SplitRatio split_ratio_from_draftling_mode(int mode)
{
    if (mode == 1) return SplitRatio::Half;
    if (mode == 3) return SplitRatio::OneThird;
    return SplitRatio::TwoThirds;
}

/* ---- Path & File Helpers ---- */

bool inspector_is_safe_rel_path(const std::string &rel_path)
{
    if (rel_path.find('\0') != std::string::npos) return false;
    return ps_is_safe_md_rel_path(rel_path.c_str());
}

static std::string parent_dir_of(const std::string &path)
{
    if (path.empty()) return "";
    size_t end = path.size();
    while (end > 1 && path[end - 1] == '/') end--;
    size_t slash = path.find_last_of('/', end - 1);
    if (slash == std::string::npos || slash == 0) return "";
    return path.substr(0, slash);
}

static std::string basename_dir_of(const std::string &path)
{
    if (path.empty()) return "";
    size_t end = path.size();
    while (end > 1 && path[end - 1] == '/') end--;
    size_t slash = path.find_last_of('/', end - 1);
    if (slash == std::string::npos) return path.substr(0, end);
    return path.substr(slash + 1, end - slash - 1);
}

static std::string resolve_pin_abs_path(const std::string &project_root,
                                        const std::string &pin_ref)
{
    if (project_root.empty() || pin_ref.empty()) return "";
    if (pin_ref.find('\0') != std::string::npos) return "";
    char abs_buf[512];
    if (pin_ref.size() > 1 && pin_ref[0] == '@') {
        std::string sub = pin_ref.substr(1);
        std::string sd_root = parent_dir_of(project_root);
        if (!ps_join_safe_cross_project_path(sd_root.c_str(), sub.c_str(),
                                             abs_buf, sizeof(abs_buf)))
            return "";
        return std::string(abs_buf);
    }
    if (!ps_join_safe_path(project_root.c_str(), pin_ref.c_str(),
                           abs_buf, sizeof(abs_buf)))
        return "";
    return std::string(abs_buf);
}

static bool file_exists_regular(const std::string &path)
{
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return false;
    return S_ISREG(st.st_mode);
}

static bool read_file_bytes(const std::string &path, std::string &out)
{
    return ps_fs::read_file(path, out);
}

static bool write_file_atomic(const std::string &path, const std::string &content)
{
    return ps_fs::write_atomic(path, content);
}

static bool has_md_ext(const std::string &name)
{
    if (name.size() < 4) return false;
    size_t n = name.size();
    return name[n - 3] == '.' &&
           (name[n - 2] == 'm' || name[n - 2] == 'M') &&
           (name[n - 1] == 'd' || name[n - 1] == 'D');
}

static std::string strip_md_stem(const std::string &rel_path)
{
    size_t slash = rel_path.rfind('/');
    std::string base = (slash == std::string::npos) ? rel_path : rel_path.substr(slash + 1);
    if (has_md_ext(base)) base.resize(base.size() - 3);
    return base;
}

static std::string trim_ws(const std::string &s)
{
    size_t a = 0;
    while (a < s.size() && std::isspace((unsigned char)s[a])) a++;
    size_t b = s.size();
    while (b > a && std::isspace((unsigned char)s[b - 1])) b--;
    return s.substr(a, b - a);
}

static std::string lower_ascii(const std::string &s)
{
    std::string out = s;
    for (char &c : out) c = (char)std::tolower((unsigned char)c);
    return out;
}

static std::string clamp_text(const std::string &s, int max_cols)
{
    if (max_cols <= 0) return "";
    if ((int)s.size() <= max_cols) return s;
    if (max_cols <= 3) return s.substr(0, (size_t)max_cols);
    return s.substr(0, (size_t)(max_cols - 3)) + "...";
}

static void collect_md_files_rec(const std::string &root,
                                 const std::string &rel_dir,
                                 std::vector<std::string> &out,
                                 int depth)
{
    if (depth > 16) return;
    std::string dir_path = rel_dir.empty() ? root : (root + "/" + rel_dir);
    DIR *d = opendir(dir_path.c_str());
    if (!d) return;
    struct dirent *ent;
    while ((ent = readdir(d)) != nullptr) {
        const char *name = ent->d_name;
        if (!name || name[0] == '.') continue; /* skip ., .., .git, .pocketscribe, hidden */
        std::string rel = rel_dir.empty() ? std::string(name) : (rel_dir + "/" + name);
        std::string full = root + "/" + rel;
        struct stat st;
        if (stat(full.c_str(), &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            collect_md_files_rec(root, rel, out, depth + 1);
        } else if (S_ISREG(st.st_mode)) {
            if (rel == "ws-structure.md" ||
                rel == "Word-Smith/ws-structure.md" ||
                rel == "Word-Smith/ws-settings.md") {
                continue;
            }
            if (has_md_ext(name)) out.push_back(rel);
        }
    }
    closedir(d);
}

static std::string find_ws_structure_path(const std::string &project_root)
{
    bool exists = false;
    std::string p = ws_find_structure_file(project_root, nullptr, &exists);
    return exists ? p : std::string();
}

static std::string vault_path_for(const std::string &project_name,
                                  const std::string &rel_path)
{
    if (project_name.empty()) return rel_path;
    return project_name + "/" + rel_path;
}

/* Format a comma-separated tag list into a YAML inline list entry.
 * If empty after trimming, deletes the key instead of writing empty string. */
static void fm_set_tags_list(FrontmatterDoc &doc, const std::string &csv)
{
    std::vector<std::string> tags;
    size_t pos = 0;
    while (pos < csv.size()) {
        size_t comma = csv.find(',', pos);
        if (comma == std::string::npos) comma = csv.size();
        std::string t = trim_ws(csv.substr(pos, comma - pos));
        if (!t.empty()) tags.push_back(t);
        pos = comma + 1;
    }
    if (tags.empty()) {
        fm_delete(doc, "tags");
        return;
    }
    std::string line = "tags: [";
    for (size_t i = 0; i < tags.size(); i++) {
        if (i > 0) line += ", ";
        bool need_q = false;
        for (char c : tags[i]) {
            if (c == ':' || c == '#' || c == '[' || c == ']' || c == ',' || c == '"') {
                need_q = true;
                break;
            }
        }
        if (need_q) {
            line.push_back('"');
            for (char c : tags[i]) {
                if (c == '"' || c == '\\') line.push_back('\\');
                line.push_back(c);
            }
            line.push_back('"');
        } else {
            line += tags[i];
        }
    }
    line.push_back(']');

    for (auto &e : doc.entries) {
        if (e.is_kv && e.key == "tags") {
            e.raw_lines = line;
            doc.has_frontmatter = true;
            return;
        }
    }
    FmEntry ne;
    ne.key = "tags";
    ne.raw_lines = line;
    ne.is_kv = true;
    doc.entries.push_back(ne);
    doc.has_frontmatter = true;
}

/* ---- FrontmatterInspectorModel ---- */

void FrontmatterInspectorModel::clear()
{
    project_root_.clear();
    project_name_.clear();
    rel_path_.clear();
    abs_path_.clear();
    ws_path_.clear();
    has_ws_file_ = false;
    loaded_      = false;
    word_count_  = 0;
    word_target_ = 0;
    fields_.clear();
    cursor_      = 0;
    editing_     = false;
    edit_draft_.clear();
}

bool FrontmatterInspectorModel::load_scene(const std::string &project_root,
                                           const std::string &project_name,
                                           const std::string &rel_path)
{
    editing_ = false;
    edit_draft_.clear();
    fields_.clear();
    project_root_ = project_root;
    project_name_ = project_name;
    rel_path_     = rel_path;
    abs_path_.clear();
    loaded_       = false;
    word_count_   = 0;
    word_target_  = 0;

    if (project_root.empty() || !inspector_is_safe_rel_path(rel_path)) {
        cursor_ = 0;
        return false;
    }

    abs_path_ = project_root + "/" + rel_path;
    std::string raw;
    if (!read_file_bytes(abs_path_, raw)) {
        cursor_ = 0;
        return false;
    }

    FrontmatterDoc fm = fm_parse(raw.data(), raw.size());
    word_count_ = fm_count_prose_words(raw.data(), raw.size());

    ws_path_ = find_ws_structure_path(project_root);
    has_ws_file_ = !ws_path_.empty();
    WsNoteGoal goal;
    if (has_ws_file_) {
        WsStructureDoc ws = ws_load_file(ws_path_);
        goal = ws_get_note_goal(ws, vault_path_for(project_name, rel_path));
        if (goal.flag.empty() && goal.target == 0) {
            goal = ws_get_note_goal(ws, rel_path);
        }
    }
    word_target_ = goal.target;

    /* 1. Title */
    std::string title_val;
    fm_get(fm, "title", title_val);
    if (title_val.empty()) title_val = strip_md_stem(rel_path);
    fields_.push_back(InspectorField{"title", "Title", title_val, true, false, false});

    /* 2. Synopsis */
    std::string syn_val;
    fm_get(fm, "synopsis", syn_val);
    fields_.push_back(InspectorField{"synopsis", "Synopsis", syn_val, true, false, false});

    /* 3. Flag / Status (Word-Smith flag takes precedence if ws-structure.md exists) */
    std::string flag_val = goal.flag;
    if (flag_val.empty()) {
        fm_get(fm, "status", flag_val);
    }
    fields_.push_back(InspectorField{"status", "Flag", flag_val, true, true, false});

    /* 4. Words / Target (read-only) */
    char wbuf[64];
    if (word_target_ > 0) {
        snprintf(wbuf, sizeof(wbuf), "%u / %u", (unsigned)word_count_, (unsigned)word_target_);
    } else {
        snprintf(wbuf, sizeof(wbuf), "%u", (unsigned)word_count_);
    }
    fields_.push_back(InspectorField{"__words__", "Words", wbuf, false, false, false});

    /* 5. Tags */
    std::vector<std::string> tags = fm_get_list(fm, "tags");
    std::string tags_str;
    for (size_t i = 0; i < tags.size(); i++) {
        if (i > 0) tags_str += ", ";
        tags_str += tags[i];
    }
    fields_.push_back(InspectorField{"tags", "Tags", tags_str, true, false, true});

    /* 6. Custom YAML frontmatter keys (preserving original order) */
    for (const auto &e : fm.entries) {
        if (!e.is_kv || e.key.empty()) continue;
        if (e.key == "title" || e.key == "synopsis" || e.key == "status" || e.key == "tags")
            continue;
        std::string val;
        fm_get(fm, e.key, val);
        fields_.push_back(InspectorField{e.key, e.key, val, true, false, false});
    }

    if (cursor_ >= fields_.size()) cursor_ = 0;
    loaded_ = true;
    return true;
}

const InspectorField *FrontmatterInspectorModel::selected() const
{
    if (fields_.empty() || cursor_ >= fields_.size()) return nullptr;
    return &fields_[cursor_];
}

void FrontmatterInspectorModel::move_cursor(int delta)
{
    if (fields_.empty()) {
        cursor_ = 0;
        return;
    }
    int n = (int)fields_.size();
    if (delta == -1) {
        cursor_ = (cursor_ == 0) ? (size_t)(n - 1) : (cursor_ - 1);
        return;
    }
    if (delta == 1) {
        cursor_ = (cursor_ + 1 >= (size_t)n) ? 0 : (cursor_ + 1);
        return;
    }
    int next = (int)cursor_ + delta;
    if (next < 0) next = 0;
    if (next >= n) next = n - 1;
    cursor_ = (size_t)next;
}

bool FrontmatterInspectorModel::begin_edit()
{
    const InspectorField *f = selected();
    if (!f || !f->editable || !loaded_) return false;
    editing_ = true;
    edit_draft_ = f->value;
    return true;
}

void FrontmatterInspectorModel::edit_insert_char(char c)
{
    if (!editing_) return;
    if ((unsigned char)c >= 0x20 && (unsigned char)c < 0x7F && edit_draft_.size() < 240) {
        edit_draft_.push_back(c);
    }
}

void FrontmatterInspectorModel::edit_backspace()
{
    if (!editing_ || edit_draft_.empty()) return;
    edit_draft_.pop_back();
}

void FrontmatterInspectorModel::cancel_edit()
{
    editing_ = false;
    edit_draft_.clear();
}

bool FrontmatterInspectorModel::commit_edit(std::string *out_new_fm_raw)
{
    if (!editing_ || !loaded_ || cursor_ >= fields_.size()) return false;
    InspectorField &f = fields_[cursor_];
    if (!f.editable) {
        cancel_edit();
        return false;
    }

    std::string raw;
    if (!read_file_bytes(abs_path_, raw)) {
        cancel_edit();
        return false;
    }

    FrontmatterDoc fm = fm_parse(raw.data(), raw.size());
    std::string clean_val = trim_ws(edit_draft_);

    if (f.is_tags) {
        fm_set_tags_list(fm, clean_val);
    } else {
        fm_set(fm, f.key, clean_val);
    }

    std::string updated_doc = fm_write_document(fm, raw.data(), raw.size());
    if (!write_file_atomic(abs_path_, updated_doc)) {
        cancel_edit();
        return false;
    }

    if (out_new_fm_raw) {
        *out_new_fm_raw = fm_serialize(fm);
    }

    /* If editing Flag/status and ws-structure.md exists, mirror to ws-structure.md */
    if (f.is_ws_flag && has_ws_file_) {
        WsStructureDoc ws = ws_load_file(ws_path_);
        ws_set_note_goal(ws, vault_path_for(project_name_, rel_path_), word_target_, clean_val);
        ws_save_file_atomic(ws, ws_path_);
    }

    /* Incrementally refresh .pocketscribe/index.json */
    ProjectIndex idx = index_load(project_root_);
    WsStructureDoc ws;
    const WsStructureDoc *ws_ptr = nullptr;
    if (has_ws_file_) {
        ws = ws_load_file(ws_path_);
        ws_ptr = &ws;
    }
    index_update_file(project_root_, rel_path_, idx, ws_ptr, project_name_);
    index_save(project_root_, idx);

    size_t saved_cursor = cursor_;
    editing_ = false;
    edit_draft_.clear();
    load_scene(project_root_, project_name_, rel_path_);
    if (saved_cursor < fields_.size()) cursor_ = saved_cursor;
    return true;
}

bool FrontmatterInspectorModel::cycle_flag(std::string *out_new_fm_raw, bool *out_fm_changed)
{
    if (out_fm_changed) *out_fm_changed = false;
    if (!loaded_) return false;
    static const char *const kFlags[] = { "", "outline", "draft", "revise", "done", "blocked" };
    static const size_t kNumFlags = sizeof(kFlags) / sizeof(kFlags[0]);

    std::string cur;
    for (const auto &f : fields_) {
        if (f.is_ws_flag) { cur = lower_ascii(f.value); break; }
    }
    size_t next_idx = 1; /* default to "outline" */
    for (size_t i = 0; i < kNumFlags; i++) {
        if (cur == kFlags[i]) {
            next_idx = (i + 1) % kNumFlags;
            break;
        }
    }
    std::string next_flag = kFlags[next_idx];

    if (has_ws_file_) {
        WsStructureDoc ws = ws_load_file(ws_path_);
        ws_set_note_goal(ws, vault_path_for(project_name_, rel_path_), word_target_, next_flag);
        if (!ws_save_file_atomic(ws, ws_path_)) return false;

        ProjectIndex idx = index_load(project_root_);
        index_update_file(project_root_, rel_path_, idx, &ws, project_name_);
        index_save(project_root_, idx);
    } else {
        std::string raw;
        if (!read_file_bytes(abs_path_, raw)) return false;
        FrontmatterDoc fm = fm_parse(raw.data(), raw.size());
        fm_set(fm, "status", next_flag);
        std::string updated = fm_write_document(fm, raw.data(), raw.size());
        if (!write_file_atomic(abs_path_, updated)) return false;
        if (out_new_fm_raw) *out_new_fm_raw = fm_serialize(fm);
        if (out_fm_changed) *out_fm_changed = true;

        ProjectIndex idx = index_load(project_root_);
        index_update_file(project_root_, rel_path_, idx, nullptr, project_name_);
        index_save(project_root_, idx);
    }

    size_t saved_cursor = cursor_;
    load_scene(project_root_, project_name_, rel_path_);
    if (saved_cursor < fields_.size()) cursor_ = saved_cursor;
    return true;
}

InspectorScreenBuffer FrontmatterInspectorModel::render(int width_px, int height_px, bool focused) const
{
    InspectorScreenBuffer buf;
    buf.portrait = (height_px > width_px);
    int cols = (width_px > 0) ? (width_px / 9) : 30;
    if (cols < 18) cols = 18;
    if (cols > 64) cols = 64;
    buf.cols = cols;

    std::string tag = focused ? "[INSPECTOR *] " : "[INSPECTOR] ";
    std::string title = loaded_ ? strip_md_stem(rel_path_) : "No active scene";
    buf.header = clamp_text(tag + title, cols);

    int max_rows = (height_px > 80) ? ((height_px - 56) / 18) : 6;
    if (max_rows < 3) max_rows = 3;

    if (!loaded_ || fields_.empty()) {
        buf.body.push_back(clamp_text("Open a .md scene in Pane 0", cols));
        buf.body.push_back(clamp_text("or press " + keymap_global().get_str(KeyAction::EditorPinPicker) + " to pin a note.", cols));
    } else {
        size_t start = 0;
        if ((int)cursor_ >= max_rows) {
            start = cursor_ - (size_t)max_rows + 1;
        }
        for (size_t i = start; i < fields_.size() && (int)buf.body.size() < max_rows; i++) {
            const auto &f = fields_[i];
            bool sel = (i == cursor_);
            std::string prefix = (sel && focused) ? "> " : "  ";
            std::string val = (sel && editing_) ? (edit_draft_ + "_")
                                                : (f.value.empty() ? "-" : f.value);
            std::string line = prefix + f.label + ": " + val;
            buf.body.push_back(clamp_text(line, cols));
        }
    }

    if (editing_) {
        buf.footer = clamp_text("Save: [Enter]  Cancel: [Esc]", cols);
    } else if (focused) {
        buf.footer = clamp_text(
            "Edit: [" + keymap_global().get_str(KeyAction::InspectorEdit) +
            "]  Flag: [" + keymap_global().get_str(KeyAction::NavCycleFlag) +
            "]  Pin: [" + keymap_global().get_str(KeyAction::InspectorPinPicker) +
            "]  Prose: [" + keymap_global().get_str(KeyAction::EditorSwitchPane) + "]", cols);
    } else {
        buf.footer = clamp_text(
            "Focus: [" + keymap_global().get_str(KeyAction::EditorSwitchPane) +
            "]  Pin Note: [" + keymap_global().get_str(KeyAction::InspectorPinPicker) +
            "]  Close: [" + keymap_global().get_str(KeyAction::EditorSplitNone) + "]", cols);
    }
    return buf;
}

/* ---- QuickPinPickerModel (Alt+P) ---- */

static inline char ascii_lo(char ch)
{
    return (ch >= 'A' && ch <= 'Z') ? (char)(ch + ('a' - 'A')) : ch;
}

int QuickPinPickerModel::fuzzy_score(const std::string &query, const std::string &candidate)
{
    if (query.empty()) return 1;
    const size_t qn = query.size();
    const size_t cn = candidate.size();

    /* Exact basename match gets highest priority (allocation-free). */
    size_t slash = candidate.rfind('/');
    size_t bstart = (slash == std::string::npos) ? 0 : (slash + 1);
    size_t bn = cn - bstart;
    if (bn == qn || (bn == qn + 3 &&
                     ascii_lo(candidate[cn - 3]) == '.' &&
                     ascii_lo(candidate[cn - 2]) == 'm' &&
                     ascii_lo(candidate[cn - 1]) == 'd')) {
        bool match = true;
        for (size_t i = 0; i < qn; i++) {
            if (ascii_lo(candidate[bstart + i]) != ascii_lo(query[i])) {
                match = false;
                break;
            }
        }
        if (match) return 1000;
    }

    /* Case-insensitive substring match (allocation-free). */
    if (qn <= cn) {
        for (size_t pos = 0; pos + qn <= cn; pos++) {
            bool match = true;
            for (size_t i = 0; i < qn; i++) {
                if (ascii_lo(candidate[pos + i]) != ascii_lo(query[i])) {
                    match = false;
                    break;
                }
            }
            if (match) {
                int score = 500;
                if (pos == 0 || candidate[pos - 1] == '/' || candidate[pos - 1] == '_' ||
                    candidate[pos - 1] == '-' || candidate[pos - 1] == ' ')
                    score += 120;
                if (slash != std::string::npos && pos > slash)
                    score += 80; /* match inside basename */
                score -= (int)cn;
                return score > 10 ? score : 10;
            }
        }
    }

    /* Ordered subsequence fuzzy match (allocation-free). */
    size_t qi = 0;
    int score = 0;
    int streak = 0;
    for (size_t ci = 0; ci < cn && qi < qn; ci++) {
        if (ascii_lo(candidate[ci]) == ascii_lo(query[qi])) {
            qi++;
            streak++;
            score += 10 + streak * 5;
            if (ci == 0 || candidate[ci - 1] == '/' || candidate[ci - 1] == '_' ||
                candidate[ci - 1] == '-' || candidate[ci - 1] == ' ')
                score += 15;
            if (slash != std::string::npos && ci > slash)
                score += 8;
        } else {
            streak = 0;
        }
    }
    if (qi < qn) return 0; /* not all query chars matched */
    score -= (int)(cn / 2);
    return score > 1 ? score : 1;
}

void QuickPinPickerModel::open(const std::string &project_root,
                               const std::string &project_name,
                               const std::vector<std::string> &recent_files,
                               const std::string &active_scene_rel,
                               const std::string &current_pinned_rel)
{
    project_root_       = project_root;
    project_name_       = project_name;
    recent_files_       = recent_files;
    active_scene_rel_   = active_scene_rel;
    current_pinned_rel_ = current_pinned_rel;
    query_.clear();
    all_files_.clear();
    cursor_ = 0;
    open_   = true;

    if (!project_root_.empty()) {
        collect_md_files_rec(project_root_, "", all_files_, 0);

        /* Also scan sibling projects on the same SD root for cross-project pinning. */
        std::string sd_root = parent_dir_of(project_root_);
        std::string cur_dir = basename_dir_of(project_root_);
        if (!sd_root.empty()) {
            DIR *dp = opendir(sd_root.c_str());
            if (dp) {
                struct dirent *ent;
                while ((ent = readdir(dp)) != nullptr) {
                    if (ent->d_name[0] == '.') continue;
                    std::string dname(ent->d_name);
                    if (dname == "Word-Smith" || dname == cur_dir) continue;
                    std::string sib_root = sd_root + "/" + dname;
                    struct stat st{};
                    if (stat(sib_root.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) continue;
                    std::vector<std::string> sib_files;
                    collect_md_files_rec(sib_root, "", sib_files, 0);
                    for (const auto &rel : sib_files) {
                        all_files_.push_back("@" + dname + "/" + rel);
                    }
                }
                closedir(dp);
            }
        }

        std::sort(all_files_.begin(), all_files_.end(),
                  [](const std::string &a, const std::string &b) {
                      return lower_ascii(a) < lower_ascii(b);
                  });
    }
    rebuild_filtered();
}

void QuickPinPickerModel::close()
{
    open_ = false;
    query_.clear();
    filtered_.clear();
    cursor_ = 0;
}

const QuickPinItem *QuickPinPickerModel::selected() const
{
    if (filtered_.empty() || cursor_ >= filtered_.size()) return nullptr;
    return &filtered_[cursor_];
}

void QuickPinPickerModel::type_char(char c)
{
    if (!open_) return;
    if ((unsigned char)c >= 0x20 && (unsigned char)c < 0x7F && query_.size() < 64) {
        query_.push_back(c);
        rebuild_filtered();
    }
}

void QuickPinPickerModel::backspace()
{
    if (!open_ || query_.empty()) return;
    query_.pop_back();
    rebuild_filtered();
}

void QuickPinPickerModel::move_cursor(int delta)
{
    if (filtered_.empty()) {
        cursor_ = 0;
        return;
    }
    int n = (int)filtered_.size();
    if (delta == -1) {
        cursor_ = (cursor_ == 0) ? (size_t)(n - 1) : (cursor_ - 1);
        return;
    }
    if (delta == 1) {
        cursor_ = (cursor_ + 1 >= (size_t)n) ? 0 : (cursor_ + 1);
        return;
    }
    int next = (int)cursor_ + delta;
    if (next < 0) next = 0;
    if (next >= n) next = n - 1;
    cursor_ = (size_t)next;
}

void QuickPinPickerModel::rebuild_filtered()
{
    filtered_.clear();

    /* Synthetic unpin action: returns Pane 1 to Linked Frontmatter Inspector. */
    const std::string insp_label = "[Inspector: Active Scene]";
    int insp_score = query_.empty() ? (current_pinned_rel_.empty() ? 0 : 2000)
                                    : fuzzy_score(query_, "inspector active scene unpin");
    if (insp_score > 0 || (!current_pinned_rel_.empty() && query_.empty())) {
        QuickPinItem cmd;
        cmd.display_name     = insp_label;
        cmd.is_inspector_cmd = true;
        cmd.score            = insp_score;
        filtered_.push_back(cmd);
    }

    auto find_recent_rank = [&](const std::string &rel) -> int {
        for (size_t i = 0; i < recent_files_.size(); i++) {
            if (recent_files_[i] == rel) return (int)i;
        }
        return -1;
    };

    std::vector<QuickPinItem> matches;
    for (const auto &rel : all_files_) {
        int rec = find_recent_rank(rel);
        int sc = fuzzy_score(query_, rel);
        if (sc <= 0) continue;

        QuickPinItem item;
        item.rel_path      = rel;
        if (rel.size() > 1 && rel[0] == '@') {
            size_t sl = rel.find('/', 1);
            if (sl != std::string::npos) {
                item.display_name = "[" + rel.substr(1, sl - 1) + "] " + rel.substr(sl + 1);
            } else {
                item.display_name = rel;
            }
        } else {
            item.display_name = rel;
        }
        item.is_recent     = (rec >= 0);
        item.is_pinned_now = (!current_pinned_rel_.empty() && rel == current_pinned_rel_);

        if (query_.empty()) {
            /* Recents first in exact recency order, then alphabetical */
            item.score = (rec >= 0) ? (1000 - rec) : 1;
        } else {
            /* Fuzzy quality + gentle recency boost */
            item.score = sc + ((rec >= 0) ? (30 - std::min(rec, 25)) : 0);
        }
        matches.push_back(item);
    }

    std::stable_sort(matches.begin(), matches.end(),
                     [](const QuickPinItem &a, const QuickPinItem &b) {
                         if (a.score != b.score) return a.score > b.score;
                         return lower_ascii(a.rel_path) < lower_ascii(b.rel_path);
                     });

    for (auto &m : matches) filtered_.push_back(std::move(m));

    /* If query is non-empty, sort everything (including synthetic inspector item) by score. */
    if (!query_.empty()) {
        std::stable_sort(filtered_.begin(), filtered_.end(),
                         [](const QuickPinItem &a, const QuickPinItem &b) {
                             if (a.score != b.score) return a.score > b.score;
                             return lower_ascii(a.display_name) < lower_ascii(b.display_name);
                         });
    }

    cursor_ = 0;
}

InspectorScreenBuffer QuickPinPickerModel::render(int width_px, int height_px) const
{
    InspectorScreenBuffer buf;
    buf.portrait = (height_px > width_px);
    int cols = buf.portrait ? 34 : 58;
    buf.cols = cols;

    buf.header = clamp_text("PIN REFERENCE (" + keymap_global().get_str(KeyAction::InspectorPinPicker) + ") > " + query_ + "_", cols);

    int max_rows = buf.portrait ? 16 : 12;
    if (filtered_.empty()) {
        buf.body.push_back("  (no matching .md files)");
    } else {
        size_t start = 0;
        if ((int)cursor_ >= max_rows) {
            start = cursor_ - (size_t)max_rows + 1;
        }
        for (size_t i = start; i < filtered_.size() && (int)buf.body.size() < max_rows; i++) {
            const auto &it = filtered_[i];
            std::string line = (i == cursor_) ? "> " : "  ";
            if (it.is_inspector_cmd) {
                line += it.display_name;
            } else {
                if (it.is_pinned_now)      line += "[PIN] ";
                else if (it.is_recent)     line += "[REC] ";
                line += it.display_name;
            }
            buf.body.push_back(clamp_text(line, cols));
        }
    }

    buf.footer = clamp_text("Filter: [Type]  Move: [Up/Dn]  Pin: [Enter]  Cancel: [Esc]", cols);
    return buf;
}

/* ---- InspectorController ---- */

std::string InspectorController::pinned_abs_path() const
{
    return resolve_pin_abs_path(project_root_, pinned_rel_);
}

void InspectorController::push_recent(const std::string &rel_path)
{
    std::string check = (rel_path.size() > 1 && rel_path[0] == '@')
                            ? rel_path.substr(1) : rel_path;
    if (!inspector_is_safe_rel_path(check)) return;
    recent_pins_.erase(
        std::remove(recent_pins_.begin(), recent_pins_.end(), rel_path),
        recent_pins_.end());
    recent_pins_.insert(recent_pins_.begin(), rel_path);
    if (recent_pins_.size() > kMaxRecentPins) {
        recent_pins_.resize(kMaxRecentPins);
    }
}

void InspectorController::persist_config_fields(bool save_ratio, bool save_pinned)
{
    if (project_root_.empty()) return;
    ProjectConfig cfg = project_config_load(project_root_);
    if (save_ratio)  cfg.split_ratio = split_ratio_to_string(split_ratio_);
    if (save_pinned) cfg.last_pinned_file = pinned_rel_;
    project_config_save(project_root_, cfg);
}

bool InspectorController::on_project_scene_changed(const std::string &project_root,
                                                   const std::string &project_name,
                                                   const std::string &active_scene_rel)
{
    bool project_changed = (project_root != project_root_ || project_name != project_name_);
    project_root_     = project_root;
    project_name_     = project_name;
    active_scene_rel_ = active_scene_rel;

    if (project_changed) {
        recent_pins_.clear();
        pinned_rel_.clear();
        mode_ = SecondaryPaneMode::LinkedInspector;
        split_ratio_ = SplitRatio::TwoThirds;

        if (!project_root_.empty()) {
            ProjectConfig cfg = project_config_load(project_root_);
            split_ratio_ = split_ratio_from_string(cfg.split_ratio);

            if (!cfg.last_pinned_file.empty()) {
                std::string resolved = resolve_pin_abs_path(project_root_, cfg.last_pinned_file);
                if (!resolved.empty() && file_exists_regular(resolved)) {
                    pinned_rel_ = cfg.last_pinned_file;
                    mode_ = SecondaryPaneMode::PinnedReference;
                    push_recent(pinned_rel_);
                }
            }
        }
    }

    if (mode_ == SecondaryPaneMode::LinkedInspector && split_open_) {
        inspector_.load_scene(project_root_, project_name_, active_scene_rel_);
    } else if (project_changed) {
        inspector_.clear();
    }
    return project_changed;
}

void InspectorController::on_split_changed(bool split_open, SplitRatio ratio)
{
    split_open_ = split_open;
    if (split_open) {
        split_ratio_ = ratio;
        persist_config_fields(true, false);
        if (mode_ == SecondaryPaneMode::LinkedInspector) {
            inspector_.load_scene(project_root_, project_name_, active_scene_rel_);
        }
    }
}

void InspectorController::open_picker()
{
    picker_.open(project_root_, project_name_, recent_pins_, active_scene_rel_, pinned_rel_);
}

void InspectorController::close_picker()
{
    picker_.close();
}

bool InspectorController::pin_file(const std::string &rel_path)
{
    std::string abs = resolve_pin_abs_path(project_root_, rel_path);
    if (abs.empty() || !file_exists_regular(abs)) return false;

    mode_       = SecondaryPaneMode::PinnedReference;
    pinned_rel_ = rel_path;
    push_recent(rel_path);
    persist_config_fields(false, true);
    return true;
}

void InspectorController::unpin_to_inspector()
{
    mode_ = SecondaryPaneMode::LinkedInspector;
    pinned_rel_.clear();
    persist_config_fields(false, true);
    if (!project_root_.empty() && !active_scene_rel_.empty()) {
        inspector_.load_scene(project_root_, project_name_, active_scene_rel_);
    } else {
        inspector_.clear();
    }
}

InspectorResult InspectorController::handle_picker_key(const InspectorKey &key)
{
    InspectorResult res;
    if (!picker_.is_open()) return res;

    if (key.code == InspectorKeyCode::Escape) {
        picker_.close();
        res.action = InspectorAction::ClosePicker;
        return res;
    }
    if (key.code == InspectorKeyCode::Up) {
        picker_.move_cursor(-1);
        res.action = InspectorAction::Redraw;
        return res;
    }
    if (key.code == InspectorKeyCode::Down) {
        picker_.move_cursor(1);
        res.action = InspectorAction::Redraw;
        return res;
    }
    if (key.code == InspectorKeyCode::PageUp) {
        picker_.move_cursor(-6);
        res.action = InspectorAction::Redraw;
        return res;
    }
    if (key.code == InspectorKeyCode::PageDown) {
        picker_.move_cursor(6);
        res.action = InspectorAction::Redraw;
        return res;
    }
    if (key.code == InspectorKeyCode::Backspace) {
        picker_.backspace();
        res.action = InspectorAction::Redraw;
        return res;
    }
    if (key.code == InspectorKeyCode::Space) {
        picker_.type_char(' ');
        res.action = InspectorAction::Redraw;
        return res;
    }
    if (key.code == InspectorKeyCode::Char && !key.alt && !key.ctrl) {
        picker_.type_char(key.ch);
        res.action = InspectorAction::Redraw;
        return res;
    }
    if (key.code == InspectorKeyCode::Enter) {
        const QuickPinItem *sel = picker_.selected();
        if (!sel) {
            picker_.close();
            res.action = InspectorAction::ClosePicker;
            return res;
        }
        bool is_cmd = sel->is_inspector_cmd;
        std::string rel = sel->rel_path;
        picker_.close();
        if (is_cmd) {
            unpin_to_inspector();
            res.action = InspectorAction::UnpinToInspector;
            return res;
        }
        if (pin_file(rel)) {
            res.action   = InspectorAction::PinFile;
            res.rel_path = rel;
            res.abs_path = pinned_abs_path();
            return res;
        }
        res.action = InspectorAction::ClosePicker;
        return res;
    }
    return res;
}

InspectorResult InspectorController::handle_pane_key(const InspectorKey &key)
{
    InspectorResult res;
    if (!is_linked_active()) return res;

    if (inspector_.editing()) {
        if (key.code == InspectorKeyCode::Escape) {
            inspector_.cancel_edit();
            res.action = InspectorAction::Redraw;
            return res;
        }
        if (key.code == InspectorKeyCode::Enter) {
            std::string fm_raw;
            if (inspector_.commit_edit(&fm_raw)) {
                res.action         = InspectorAction::FrontmatterSaved;
                res.rel_path       = inspector_.scene_rel_path();
                res.abs_path       = inspector_.scene_abs_path();
                res.new_fm_raw     = fm_raw;
                res.fm_raw_changed = true;
            } else {
                res.action = InspectorAction::Redraw;
            }
            return res;
        }
        if (key.code == InspectorKeyCode::Backspace) {
            inspector_.edit_backspace();
            res.action = InspectorAction::Redraw;
            return res;
        }
        if (key.code == InspectorKeyCode::Space) {
            inspector_.edit_insert_char(' ');
            res.action = InspectorAction::Redraw;
            return res;
        }
        if (key.code == InspectorKeyCode::Char && !key.alt && !key.ctrl) {
            inspector_.edit_insert_char(key.ch);
            res.action = InspectorAction::Redraw;
            return res;
        }
        return res;
    }

    uint8_t km_mod = (key.ctrl ? KEYMAP_MOD_CTRL : 0) | (key.alt ? KEYMAP_MOD_ALT : 0);
    uint8_t km_raw = (key.code == InspectorKeyCode::Enter) ? 0x28 : 0;
    char km_sc = (key.code == InspectorKeyCode::Char) ? key.ch : 0;
    KeyAction insp_act = keymap_global().dispatch(KeyContext::Inspector, km_mod, km_raw, km_sc);

    if (insp_act == KeyAction::InspectorPinPicker ||
        keymap_global().matches(KeyAction::EditorPinPicker, km_mod, km_raw, km_sc)) {
        open_picker();
        res.action = InspectorAction::OpenPicker;
        return res;
    }
    if (key.code == InspectorKeyCode::Up) {
        inspector_.move_cursor(-1);
        res.action = InspectorAction::Redraw;
        return res;
    }
    if (key.code == InspectorKeyCode::Down) {
        inspector_.move_cursor(1);
        res.action = InspectorAction::Redraw;
        return res;
    }
    if (keymap_global().matches(KeyAction::NavCycleFlag, km_mod, km_raw, km_sc)) {
        std::string fm_raw;
        bool fm_changed = false;
        if (inspector_.cycle_flag(&fm_raw, &fm_changed)) {
            res.action         = InspectorAction::FrontmatterSaved;
            res.rel_path       = inspector_.scene_rel_path();
            res.abs_path       = inspector_.scene_abs_path();
            res.new_fm_raw     = fm_raw;
            res.fm_raw_changed = fm_changed;
            return res;
        }
        return res;
    }
    if (insp_act == KeyAction::InspectorEdit ||
        (key.code == InspectorKeyCode::Char && !key.alt && !key.ctrl &&
         (key.ch == 'e' || key.ch == 'E'))) {
        if (inspector_.begin_edit()) {
            res.action = InspectorAction::Redraw;
        }
        return res;
    }
    return res;
}

} /* namespace pocketscribe */

/* ---- LVGL 9.6 & C Integration Layer (compiled in firmware & WebAssembly) ---- */
#ifndef POCKETSCRIBE_HOST_TEST

static pocketscribe::InspectorController s_insp_ctrl;
static pocketscribe_pin_file_cb_t        s_on_pin   = nullptr;
static pocketscribe_unpin_cb_t           s_on_unpin = nullptr;

/* Pane 1 Linked Frontmatter Inspector LVGL widgets (child of s_panes[1].cont) */
static lv_obj_t *s_insp_panel  = nullptr;
static lv_obj_t *s_insp_header = nullptr;
static lv_obj_t *s_insp_body   = nullptr;
static lv_obj_t *s_insp_footer = nullptr;

/* Alt+P Fuzzy Quick Picker modal overlay (child of lv_scr_act()) */
static lv_obj_t *s_pick_overlay = nullptr;
static lv_obj_t *s_pick_header  = nullptr;
static lv_obj_t *s_pick_body    = nullptr;
static lv_obj_t *s_pick_footer  = nullptr;

static int         s_insp_cached_w = 0;
static int         s_insp_cached_h = 0;
static std::string s_insp_cached_hdr;
static std::string s_insp_cached_body;
static std::string s_insp_cached_ftr;

static void reset_insp_cache(void)
{
    s_insp_cached_w = 0;
    s_insp_cached_h = 0;
    s_insp_cached_hdr.clear();
    s_insp_cached_body.clear();
    s_insp_cached_ftr.clear();
}

static void on_insp_panel_deleted(lv_event_t *e)
{
    (void)e;
    s_insp_panel  = nullptr;
    s_insp_header = nullptr;
    s_insp_body   = nullptr;
    s_insp_footer = nullptr;
    reset_insp_cache();
}

static void on_pick_overlay_deleted(lv_event_t *e)
{
    (void)e;
    s_pick_overlay = nullptr;
    s_pick_header  = nullptr;
    s_pick_body    = nullptr;
    s_pick_footer  = nullptr;
}

static void destroy_picker_overlay(void)
{
    if (s_pick_overlay) {
        lv_obj_t *ov = s_pick_overlay;
        s_pick_overlay = nullptr;
        s_pick_header  = nullptr;
        s_pick_body    = nullptr;
        s_pick_footer  = nullptr;
        lv_obj_delete(ov);
    }
}

static void hide_inspector_panel(void)
{
    if (s_insp_panel) {
        lv_obj_add_flag(s_insp_panel, LV_OBJ_FLAG_HIDDEN);
    }
    reset_insp_cache();
}

static void paint_inspector_panel(lv_obj_t *pane1_cont, int w, int h, bool focused)
{
    if (!pane1_cont || w <= 0 || h <= 0 || !s_insp_ctrl.is_linked_active()) {
        hide_inspector_panel();
        return;
    }

    if (s_insp_panel && lv_obj_get_parent(s_insp_panel) != pane1_cont) {
        lv_obj_delete(s_insp_panel);
        s_insp_panel  = nullptr;
        s_insp_header = nullptr;
        s_insp_body   = nullptr;
        s_insp_footer = nullptr;
        reset_insp_cache();
    }

    const int content_w = w;
    pocketscribe::InspectorScreenBuffer screen =
        s_insp_ctrl.inspector().render(content_w, h, focused);
    std::string body_text;
    for (size_t i = 0; i < screen.body.size(); i++) {
        if (i > 0) body_text += '\n';
        body_text += screen.body[i];
    }

    bool was_hidden = !s_insp_panel || lv_obj_has_flag(s_insp_panel, LV_OBJ_FLAG_HIDDEN);
    if (!was_hidden && s_insp_header && s_insp_body && s_insp_footer &&
        w == s_insp_cached_w && h == s_insp_cached_h) {
        if (screen.header == s_insp_cached_hdr &&
            body_text == s_insp_cached_body &&
            screen.footer == s_insp_cached_ftr) {
            return;
        }
        if (screen.header != s_insp_cached_hdr) {
            lv_label_set_text(s_insp_header, screen.header.c_str());
            s_insp_cached_hdr = screen.header;
        }
        if (body_text != s_insp_cached_body) {
            lv_label_set_text(s_insp_body, body_text.c_str());
            s_insp_cached_body = body_text;
        }
        if (screen.footer != s_insp_cached_ftr) {
            lv_label_set_text(s_insp_footer, screen.footer.c_str());
            s_insp_cached_ftr = screen.footer;
        }
        return;
    }

    if (!s_insp_panel) {
        s_insp_panel = lv_obj_create(pane1_cont);
        lv_obj_add_event_cb(s_insp_panel, on_insp_panel_deleted, LV_EVENT_DELETE, nullptr);
        lv_obj_set_style_bg_color(s_insp_panel, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(s_insp_panel, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(s_insp_panel, 0, 0);
        lv_obj_set_style_radius(s_insp_panel, 0, 0);
        lv_obj_set_style_pad_all(s_insp_panel, 0, 0);
        lv_obj_clear_flag(s_insp_panel, LV_OBJ_FLAG_SCROLLABLE);
    }

    lv_obj_set_pos(s_insp_panel, 0, 0);
    lv_obj_set_size(s_insp_panel, w, h);
    lv_obj_clean(s_insp_panel);
    s_insp_header = nullptr;
    s_insp_body   = nullptr;
    s_insp_footer = nullptr;

    const int inner_w = (content_w > 16) ? (content_w - 16) : content_w;

    s_insp_header = lv_label_create(s_insp_panel);
    lv_obj_set_style_text_color(s_insp_header, lv_color_black(), 0);
    lv_obj_set_width(s_insp_header, inner_w);
    lv_obj_set_pos(s_insp_header, 8, 4);

    lv_obj_t *hdr_rule = lv_obj_create(s_insp_panel);
    lv_obj_set_pos(hdr_rule, 0, 22);
    lv_obj_set_size(hdr_rule, content_w, 1);
    lv_obj_set_style_bg_color(hdr_rule, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(hdr_rule, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(hdr_rule, 0, 0);
    lv_obj_set_style_radius(hdr_rule, 0, 0);

    s_insp_body = lv_label_create(s_insp_panel);
    lv_obj_set_style_text_color(s_insp_body, lv_color_black(), 0);
    lv_obj_set_width(s_insp_body, inner_w);
    lv_obj_set_pos(s_insp_body, 8, 28);

    lv_obj_t *ftr_rule = lv_obj_create(s_insp_panel);
    lv_obj_set_pos(ftr_rule, 0, h - 22);
    lv_obj_set_size(ftr_rule, content_w, 1);
    lv_obj_set_style_bg_color(ftr_rule, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(ftr_rule, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(ftr_rule, 0, 0);
    lv_obj_set_style_radius(ftr_rule, 0, 0);

    s_insp_footer = lv_label_create(s_insp_panel);
    lv_obj_set_style_text_color(s_insp_footer, lv_color_black(), 0);
    lv_obj_set_width(s_insp_footer, inner_w);
    lv_obj_set_pos(s_insp_footer, 8, h - 18);

    lv_label_set_text(s_insp_header, screen.header.c_str());
    lv_label_set_text(s_insp_body, body_text.c_str());
    lv_label_set_text(s_insp_footer, screen.footer.c_str());

    s_insp_cached_w    = w;
    s_insp_cached_h    = h;
    s_insp_cached_hdr  = screen.header;
    s_insp_cached_body = body_text;
    s_insp_cached_ftr  = screen.footer;

    lv_obj_remove_flag(s_insp_panel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(s_insp_panel);
}

static void paint_picker_overlay(void)
{
    lv_obj_t *scr = lv_scr_act();
    if (!scr) return;
    int w = (int)lv_obj_get_width(scr);
    int h = (int)lv_obj_get_height(scr);
    if (w <= 0) w = 800;
    if (h <= 0) h = 480;

    if (!s_pick_overlay) {
        s_pick_overlay = lv_obj_create(scr);
        lv_obj_add_event_cb(s_pick_overlay, on_pick_overlay_deleted, LV_EVENT_DELETE, nullptr);
        lv_obj_set_size(s_pick_overlay, w, h);
        lv_obj_set_pos(s_pick_overlay, 0, 0);
        lv_obj_set_style_bg_color(s_pick_overlay, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(s_pick_overlay, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(s_pick_overlay, 0, 0);
        lv_obj_set_style_radius(s_pick_overlay, 0, 0);
        lv_obj_set_style_pad_all(s_pick_overlay, 12, 0);
        lv_obj_clear_flag(s_pick_overlay, LV_OBJ_FLAG_SCROLLABLE);

        s_pick_header = lv_label_create(s_pick_overlay);
        lv_obj_set_width(s_pick_header, w - 24);
        lv_obj_align(s_pick_header, LV_ALIGN_TOP_LEFT, 0, 0);
        lv_obj_set_style_text_color(s_pick_header, lv_color_black(), 0);

        s_pick_body = lv_label_create(s_pick_overlay);
        lv_obj_set_width(s_pick_body, w - 24);
        lv_obj_align(s_pick_body, LV_ALIGN_TOP_LEFT, 0, 28);
        lv_obj_set_style_text_color(s_pick_body, lv_color_black(), 0);

        s_pick_footer = lv_label_create(s_pick_overlay);
        lv_obj_set_width(s_pick_footer, w - 24);
        lv_obj_align(s_pick_footer, LV_ALIGN_BOTTOM_LEFT, 0, 0);
        lv_obj_set_style_text_color(s_pick_footer, lv_color_black(), 0);
    }

    pocketscribe::InspectorScreenBuffer screen = s_insp_ctrl.picker().render(w, h);
    lv_label_set_text(s_pick_header, screen.header.c_str());

    std::string body_text;
    for (size_t i = 0; i < screen.body.size(); i++) {
        if (i > 0) body_text += '\n';
        body_text += screen.body[i];
    }
    lv_label_set_text(s_pick_body, body_text.c_str());
    lv_label_set_text(s_pick_footer, screen.footer.c_str());
    lv_obj_move_foreground(s_pick_overlay);
}

static pocketscribe::InspectorKey translate_kb_event(const kb_event_t *ev)
{
    pocketscribe::InspectorKey k;
    uint8_t alt_mask = kb_layout_has_altgr() ? KB_MOD_LALT
                                             : (KB_MOD_LALT | KB_MOD_RALT);
    k.alt  = (ev->modifier & alt_mask) != 0;
    k.ctrl = (ev->modifier & (KB_MOD_LCTRL | KB_MOD_RCTRL)) != 0;

    switch (ev->keycode) {
    case KB_KEY_UP:        k.code = (k.ctrl && !k.alt) ? pocketscribe::InspectorKeyCode::PageUp   : pocketscribe::InspectorKeyCode::Up;   return k;
    case KB_KEY_DOWN:      k.code = (k.ctrl && !k.alt) ? pocketscribe::InspectorKeyCode::PageDown : pocketscribe::InspectorKeyCode::Down; return k;
    case KB_KEY_PAGEUP:    k.code = pocketscribe::InspectorKeyCode::PageUp;    return k;
    case KB_KEY_PAGEDOWN:  k.code = pocketscribe::InspectorKeyCode::PageDown;  return k;
    case KB_KEY_ENTER:
    case KB_KEY_KP_ENTER:  k.code = pocketscribe::InspectorKeyCode::Enter;     return k;
    case KB_KEY_ESCAPE:    k.code = pocketscribe::InspectorKeyCode::Escape;    return k;
    case KB_KEY_SPACE:     k.code = pocketscribe::InspectorKeyCode::Space;     return k;
    case KB_KEY_BACKSPACE: k.code = pocketscribe::InspectorKeyCode::Backspace; return k;
    default: break;
    }

    char sc = kb_layout_shortcut_char(ev->keycode);
    if ((k.alt || k.ctrl) && sc) {
        k.code = pocketscribe::InspectorKeyCode::Char;
        k.ch = sc;
        return k;
    }
    if (ev->character >= 0x20 && ev->character < 0x7F) {
        k.code = pocketscribe::InspectorKeyCode::Char;
        k.ch = ev->character;
        return k;
    }
    if (sc) {
        k.code = pocketscribe::InspectorKeyCode::Char;
        k.ch = sc;
    }
    return k;
}

extern "C" bool pocketscribe_inspector_is_picker_open(void)
{
    return s_insp_ctrl.is_picker_open();
}

extern "C" bool pocketscribe_inspector_is_linked_active(void)
{
    return s_insp_ctrl.is_linked_active();
}

extern "C" int pocketscribe_inspector_saved_split_mode(void)
{
    return pocketscribe::split_ratio_to_draftling_mode(s_insp_ctrl.split_ratio());
}

extern "C" bool pocketscribe_inspector_get_pinned_abs(char *out_abs, size_t cap)
{
    if (out_abs && cap > 0) out_abs[0] = '\0';
    if (s_insp_ctrl.mode() != pocketscribe::SecondaryPaneMode::PinnedReference) return false;
    std::string p = s_insp_ctrl.pinned_abs_path();
    if (p.empty()) return false;
    if (out_abs && cap > 0) snprintf(out_abs, cap, "%s", p.c_str());
    return true;
}

extern "C" bool pocketscribe_inspector_sync_scene(const char *project_root,
                                                  const char *project_name,
                                                  const char *active_rel_path,
                                                  char *out_pinned_abs,
                                                  size_t pinned_cap)
{
    if (out_pinned_abs && pinned_cap > 0) out_pinned_abs[0] = '\0';
    bool proj_changed = s_insp_ctrl.on_project_scene_changed(
        project_root ? project_root : "",
        project_name ? project_name : "",
        active_rel_path ? active_rel_path : "");

    if (proj_changed && out_pinned_abs && pinned_cap > 0 &&
        s_insp_ctrl.mode() == pocketscribe::SecondaryPaneMode::PinnedReference) {
        std::string p = s_insp_ctrl.pinned_abs_path();
        if (!p.empty()) {
            snprintf(out_pinned_abs, pinned_cap, "%s", p.c_str());
        }
    }
    return proj_changed;
}

extern "C" void pocketscribe_inspector_on_split_changed(int draftling_split_mode,
                                                        void *pane1_lv_cont,
                                                        int pane1_w,
                                                        int pane1_h,
                                                        bool pane1_focused)
{
    bool open = (draftling_split_mode != 0);
    pocketscribe::SplitRatio r = pocketscribe::split_ratio_from_draftling_mode(draftling_split_mode);
    s_insp_ctrl.on_split_changed(open, r);
    paint_inspector_panel((lv_obj_t *)pane1_lv_cont, pane1_w, pane1_h, pane1_focused);
}

extern "C" void pocketscribe_inspector_refresh_pane(void *pane1_lv_cont,
                                                    int pane1_w,
                                                    int pane1_h,
                                                    bool pane1_focused)
{
    paint_inspector_panel((lv_obj_t *)pane1_lv_cont, pane1_w, pane1_h, pane1_focused);
}

extern "C" void pocketscribe_inspector_open_picker(const char *project_root,
                                                   const char *project_name,
                                                   const char *active_rel_path,
                                                   pocketscribe_pin_file_cb_t on_pin,
                                                   pocketscribe_unpin_cb_t on_unpin)
{
    s_on_pin   = on_pin;
    s_on_unpin = on_unpin;
    if (project_root && project_root[0]) {
        s_insp_ctrl.on_project_scene_changed(
            project_root,
            project_name ? project_name : "",
            active_rel_path ? active_rel_path : "");
    }
    s_insp_ctrl.open_picker();
    paint_picker_overlay();
}

extern "C" void pocketscribe_inspector_handle_picker_key(const void *kb_event)
{
    if (!kb_event || !s_insp_ctrl.is_picker_open()) return;
    pocketscribe::InspectorKey k = translate_kb_event((const kb_event_t *)kb_event);
    pocketscribe::InspectorResult res = s_insp_ctrl.handle_picker_key(k);

    switch (res.action) {
    case pocketscribe::InspectorAction::Redraw:
        paint_picker_overlay();
        break;
    case pocketscribe::InspectorAction::ClosePicker:
        destroy_picker_overlay();
        break;
    case pocketscribe::InspectorAction::PinFile:
        destroy_picker_overlay();
        hide_inspector_panel();
        if (s_on_pin) {
            int desired = pocketscribe::split_ratio_to_draftling_mode(s_insp_ctrl.split_ratio());
            s_on_pin(res.abs_path.c_str(), res.rel_path.c_str(), desired);
        }
        break;
    case pocketscribe::InspectorAction::UnpinToInspector:
        destroy_picker_overlay();
        if (s_on_unpin) s_on_unpin();
        break;
    default:
        break;
    }
}

extern "C" void pocketscribe_inspector_handle_pane_key(const void *kb_event,
                                                       void *pane1_lv_cont,
                                                       int pane1_w,
                                                       int pane1_h,
                                                       pocketscribe_before_fm_write_cb_t before_write,
                                                       pocketscribe_fm_saved_cb_t on_fm_saved,
                                                       pocketscribe_pin_file_cb_t on_pin,
                                                       pocketscribe_unpin_cb_t on_unpin)
{
    if (!kb_event || !s_insp_ctrl.is_linked_active()) return;
    pocketscribe::InspectorKey k = translate_kb_event((const kb_event_t *)kb_event);

    /* If this key will write the active scene file on disk (Enter while editing,
     * or 'S' to cycle flag), flush any unsaved Pane 0 prose first so disk has
     * the latest prose before atomic YAML rewrite. */
    uint8_t km_mod = (k.ctrl ? pocketscribe::KEYMAP_MOD_CTRL : 0) |
                     (k.alt ? pocketscribe::KEYMAP_MOD_ALT : 0);
    uint8_t km_raw = (k.code == pocketscribe::InspectorKeyCode::Enter) ? 0x28 : 0;
    char km_sc = (k.code == pocketscribe::InspectorKeyCode::Char) ? k.ch : 0;
    bool will_write = (s_insp_ctrl.inspector().editing() &&
                       k.code == pocketscribe::InspectorKeyCode::Enter) ||
                      (!s_insp_ctrl.inspector().editing() &&
                       pocketscribe::keymap_global().matches(
                           pocketscribe::KeyAction::NavCycleFlag, km_mod, km_raw, km_sc));
    if (will_write && before_write && s_insp_ctrl.inspector().loaded()) {
        before_write(s_insp_ctrl.inspector().scene_abs_path().c_str());
    }

    pocketscribe::InspectorResult res = s_insp_ctrl.handle_pane_key(k);

    switch (res.action) {
    case pocketscribe::InspectorAction::Redraw:
        paint_inspector_panel((lv_obj_t *)pane1_lv_cont, pane1_w, pane1_h, true);
        break;
    case pocketscribe::InspectorAction::FrontmatterSaved:
        if (on_fm_saved && res.fm_raw_changed) {
            on_fm_saved(res.abs_path.c_str(), res.new_fm_raw.data(), res.new_fm_raw.size());
        }
        paint_inspector_panel((lv_obj_t *)pane1_lv_cont, pane1_w, pane1_h, true);
        break;
    case pocketscribe::InspectorAction::OpenPicker:
        s_on_pin   = on_pin;
        s_on_unpin = on_unpin;
        paint_picker_overlay();
        break;
    default:
        break;
    }
}

extern "C" void pocketscribe_inspector_close_all(void)
{
    s_insp_ctrl.close_picker();
    destroy_picker_overlay();
    hide_inspector_panel();
}

#endif /* !POCKETSCRIBE_HOST_TEST */
