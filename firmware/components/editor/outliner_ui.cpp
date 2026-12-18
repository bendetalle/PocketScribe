/* outliner_ui.cpp -- Scene Outliner (Alt+O) model & atomic reordering (US-007). */
#include "outliner_ui.h"
#include "binder_ui.h"
#include "frontmatter.h"
#include "project_config.h"
#include "keymap.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <map>
#include <strings.h>
#include <sys/stat.h>

namespace pocketscribe {

static bool dir_exists_stat(const std::string &p)
{
    struct stat st;
    return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

static bool ends_with_md(const char *name)
{
    size_t n = strlen(name);
    return n >= 3 && strcasecmp(name + n - 3, ".md") == 0;
}

static std::string strip_md_ext(const std::string &name)
{
    if (name.size() >= 3 && strcasecmp(name.c_str() + name.size() - 3, ".md") == 0) {
        return name.substr(0, name.size() - 3);
    }
    return name;
}

static std::string basename_of(const std::string &path)
{
    size_t slash = path.rfind('/');
    return (slash == std::string::npos) ? path : path.substr(slash + 1);
}

static std::string format_num_commas(uint64_t n)
{
    char buf[32];
    if (n >= 1000000) {
        snprintf(buf, sizeof(buf), "%llu,%03llu,%03llu",
                 (unsigned long long)(n / 1000000),
                 (unsigned long long)((n / 1000) % 1000),
                 (unsigned long long)(n % 1000));
    } else if (n >= 1000) {
        snprintf(buf, sizeof(buf), "%llu,%03llu",
                 (unsigned long long)(n / 1000),
                 (unsigned long long)(n % 1000));
    } else {
        snprintf(buf, sizeof(buf), "%llu", (unsigned long long)n);
    }
    return buf;
}

static std::string format_goal_short(uint32_t target)
{
    if (target == 0) return "";
    if (target >= 1000 && (target % 1000) == 0) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%uk w", (unsigned)(target / 1000));
        return buf;
    }
    return format_num_commas(target) + "w";
}

static std::string format_flag_badge(const std::string &flag, bool compact)
{
    if (flag.empty()) return "";
    if (compact) {
        if (strcasecmp(flag.c_str(), "revise") == 0) return "[Rev]";
        if (strcasecmp(flag.c_str(), "draft") == 0) return "[Drf]";
        if (strcasecmp(flag.c_str(), "outline") == 0) return "[Out]";
        if (strcasecmp(flag.c_str(), "done") == 0) return "[Don]";
        if (strcasecmp(flag.c_str(), "blocked") == 0) return "[Blk]";
        std::string s = flag.substr(0, 3);
        s[0] = (char)std::toupper((unsigned char)s[0]);
        return "[" + s + "]";
    }
    std::string s = flag;
    s[0] = (char)std::toupper((unsigned char)s[0]);
    return "[" + s + "]";
}

static std::vector<std::string> wrap_text(const std::string &text, int width, size_t max_lines)
{
    std::vector<std::string> lines;
    if (text.empty() || width < 8 || max_lines == 0) return lines;

    size_t i = 0;
    while (i < text.size() && lines.size() < max_lines) {
        while (i < text.size() && text[i] == ' ') i++;
        if (i >= text.size()) break;

        size_t rem = text.size() - i;
        if ((int)rem <= width) {
            lines.push_back(text.substr(i));
            break;
        }
        size_t cut = i + (size_t)width;
        size_t space = text.rfind(' ', cut);
        if (space != std::string::npos && space > i) {
            cut = space;
        }
        std::string line = text.substr(i, cut - i);
        i = (cut < text.size() && text[cut] == ' ') ? (cut + 1) : cut;

        if (lines.size() + 1 == max_lines && i < text.size()) {
            if ((int)line.size() >= width) {
                line = line.substr(0, (size_t)(width - 1)) + "~";
            } else {
                line += "~";
            }
        }
        lines.push_back(std::move(line));
    }
    return lines;
}

std::string OutlinerModel::resolve_folder(const std::string &project_root,
                                          const std::string &requested) const
{
    if (!requested.empty()) {
        if (dir_exists_stat(project_root + "/" + requested)) return requested;
    }
    ProjectConfig cfg = project_config_load(project_root);
    if (!cfg.manuscript_folder.empty() &&
        dir_exists_stat(project_root + "/" + cfg.manuscript_folder)) {
        return cfg.manuscript_folder;
    }
    if (dir_exists_stat(project_root + "/Manuscript")) return "Manuscript";
    return "";
}

std::string OutlinerModel::to_ws_path(const std::string &rel_path) const
{
    if (vault_wide_ws_ && !project_name_.empty()) {
        return rel_path.empty() ? project_name_ : (project_name_ + "/" + rel_path);
    }
    /* If ws-structure.md already uses project_name_ as a scope prefix, honor it. */
    if (!project_name_.empty() &&
        order_scope_.compare(0, project_name_.size(), project_name_) == 0) {
        return rel_path.empty() ? project_name_ : (project_name_ + "/" + rel_path);
    }
    return rel_path;
}

std::string OutlinerModel::to_ws_scope(const std::string &folder_rel) const
{
    if (vault_wide_ws_ && !project_name_.empty()) {
        return folder_rel.empty() ? project_name_ : (project_name_ + "/" + folder_rel);
    }
    /* Check if ws-structure.md has an order section using vault prefix. */
    if (!project_name_.empty()) {
        std::string prefixed = folder_rel.empty()
                                   ? project_name_
                                   : (project_name_ + "/" + folder_rel);
        if (!ws_get_order(ws_doc_, prefixed).empty()) return prefixed;
    }
    return folder_rel;
}

static void collect_md_in_dir(const std::string &abs_dir, const std::string &rel_dir,
                              bool recursive, std::vector<std::string> &out, int depth)
{
    if (depth > 16) return;
    DIR *d = opendir(abs_dir.c_str());
    if (!d) return;
    while (struct dirent *de = readdir(d)) {
        if (de->d_name[0] == '.') continue;
        std::string name(de->d_name);
        std::string abs_child = abs_dir + "/" + name;
        std::string rel_child = rel_dir.empty() ? name : (rel_dir + "/" + name);
        struct stat st;
        if (stat(abs_child.c_str(), &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            if (recursive) collect_md_in_dir(abs_child, rel_child, true, out, depth + 1);
        } else if (S_ISREG(st.st_mode)) {
            if (strcasecmp(name.c_str(), "ws-structure.md") == 0) continue;
            if (ends_with_md(name.c_str())) out.push_back(rel_child);
        }
    }
    closedir(d);
}

void OutlinerModel::load(const std::string &project_root,
                         const std::string &project_name,
                         const std::string &folder_rel_path,
                         const std::string &select_scene)
{
    project_root_ = project_root;
    project_name_ = project_name;
    ws_dirty_ = false;
    index_dirty_ = false;
    items_.clear();
    cursor_ = 0;
    folder_words_ = 0;

    ws_path_ = BinderModel::find_ws_structure(project_root, &vault_wide_ws_);
    ws_doc_ = ws_load_file(ws_path_);
    index_ = index_load(project_root);
    if (index_.entries.empty()) {
        index_refresh(project_root, index_, &ws_doc_,
                      vault_wide_ws_ ? project_name : "");
        index_save(project_root, index_);
    }

    folder_rel_ = resolve_folder(project_root, folder_rel_path);
    order_scope_ = to_ws_scope(folder_rel_);
    folder_target_ = ws_get_folder_target(ws_doc_, order_scope_);
    if (folder_target_ == 0 && order_scope_ != folder_rel_) {
        folder_target_ = ws_get_folder_target(ws_doc_, folder_rel_);
    }

    std::string abs_folder = folder_rel_.empty()
                                 ? project_root_
                                 : (project_root_ + "/" + folder_rel_);
    std::vector<std::string> files;
    collect_md_in_dir(abs_folder, folder_rel_, false, files, 0);
    if (files.empty()) {
        /* If the selected folder only contains chapter subfolders (e.g.
         * Manuscript/01_Act_One/), collect nested scenes so the Outliner
         * still shows the manuscript arc. */
        collect_md_in_dir(abs_folder, folder_rel_, true, files, 0);
    }

    std::vector<std::string> order = ws_get_order(ws_doc_, order_scope_);
    std::map<std::string, size_t> rank;
    for (size_t i = 0; i < order.size(); i++) {
        const std::string &p = order[i];
        rank[p] = i;
        if (!project_name_.empty()) {
            std::string prefix = project_name_ + "/";
            if (p.compare(0, prefix.size(), prefix) == 0) {
                std::string stripped = p.substr(prefix.size());
                if (rank.find(stripped) == rank.end()) rank[stripped] = i;
            }
        }
    }

    auto get_rank = [&](const std::string &rel) -> size_t {
        auto it = rank.find(rel);
        if (it != rank.end()) return it->second;
        if (!project_name_.empty()) {
            it = rank.find(project_name_ + "/" + rel);
            if (it != rank.end()) return it->second;
        }
        it = rank.find(basename_of(rel));
        if (it != rank.end()) return it->second;
        return SIZE_MAX;
    };

    std::sort(files.begin(), files.end(),
              [&](const std::string &a, const std::string &b) {
                  size_t ra = get_rank(a);
                  size_t rb = get_rank(b);
                  if (ra != rb) return ra < rb;
                  return strcasecmp(a.c_str(), b.c_str()) < 0;
              });

    for (const std::string &rel : files) {
        OutlinerItem item;
        item.rel_path = rel;
        item.ws_path = to_ws_path(rel);

        auto it = index_.entries.find(rel);
        item.title = strip_md_ext(basename_of(rel));
        if (it != index_.entries.end()) {
            item.synopsis = it->second.synopsis;
            item.flag = it->second.status;
            item.words = it->second.words;
            item.target = it->second.target;
        }

        WsNoteGoal g = ws_get_note_goal(ws_doc_, item.ws_path);
        if (g.target == 0 && g.flag.empty() && item.ws_path != rel) {
            g = ws_get_note_goal(ws_doc_, rel);
        }
        if (g.target > 0) item.target = g.target;
        if (!g.flag.empty()) item.flag = g.flag;

        folder_words_ += item.words;
        items_.push_back(std::move(item));
    }

    if (!select_scene.empty()) {
        for (size_t i = 0; i < items_.size(); i++) {
            if (items_[i].rel_path == select_scene) {
                cursor_ = i;
                break;
            }
        }
    }
}

const OutlinerItem *OutlinerModel::selected() const
{
    if (cursor_ >= items_.size()) return nullptr;
    return &items_[cursor_];
}

void OutlinerModel::move_cursor(int delta)
{
    if (items_.empty()) {
        cursor_ = 0;
        return;
    }
    int n = (int)items_.size();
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

bool OutlinerModel::reorder_selected(int delta)
{
    if (delta == 0 || items_.size() < 2 || cursor_ >= items_.size()) return false;
    int target = (int)cursor_ + delta;
    if (target < 0 || target >= (int)items_.size()) return false;

    std::swap(items_[cursor_], items_[(size_t)target]);
    cursor_ = (size_t)target;

    /* Preserve any non-scene entries (e.g. subfolders) that were already listed
     * in ws-structure.md's order section, while updating the scene order. */
    std::vector<std::string> existing = ws_get_order(ws_doc_, order_scope_);
    std::map<std::string, bool> is_our_scene;
    for (const OutlinerItem &it : items_) {
        is_our_scene[it.ws_path] = true;
        is_our_scene[it.rel_path] = true;
    }

    std::vector<std::string> merged;
    merged.reserve(items_.size() + existing.size());
    for (const OutlinerItem &it : items_) {
        merged.push_back(it.ws_path);
    }
    for (const std::string &p : existing) {
        if (is_our_scene.find(p) == is_our_scene.end()) {
            merged.push_back(p);
        }
    }

    ws_set_order(ws_doc_, order_scope_, merged);
    ws_dirty_ = true;
    return true;
}

std::string OutlinerModel::cycle_selected_flag()
{
    if (cursor_ >= items_.size()) return "";
    static const char *kFlags[] = {"", "outline", "draft", "revise", "done", "blocked"};
    constexpr size_t kCount = sizeof(kFlags) / sizeof(kFlags[0]);

    OutlinerItem &item = items_[cursor_];
    size_t idx = 0;
    for (size_t i = 0; i < kCount; i++) {
        if (strcasecmp(item.flag.c_str(), kFlags[i]) == 0) {
            idx = (i + 1) % kCount;
            break;
        }
    }
    item.flag = kFlags[idx];
    ws_set_note_goal(ws_doc_, item.ws_path, item.target, item.flag);
    ws_dirty_ = true;

    auto it = index_.entries.find(item.rel_path);
    if (it != index_.entries.end()) {
        it->second.status = item.flag;
        index_dirty_ = true;
    }
    return item.flag;
}

bool OutlinerModel::set_selected_synopsis(const std::string &new_synopsis)
{
    if (cursor_ >= items_.size()) return false;
    OutlinerItem &item = items_[cursor_];
    std::string abs_path = project_root_ + "/" + item.rel_path;

    FILE *f = fopen(abs_path.c_str(), "rb");
    if (!f) return false;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return false; }
    long sz = ftell(f);
    if (sz < 0) { fclose(f); return false; }
    rewind(f);
    std::string raw((size_t)sz, '\0');
    size_t nr = sz > 0 ? fread(&raw[0], 1, (size_t)sz, f) : 0;
    fclose(f);
    raw.resize(nr);

    FrontmatterDoc fm = fm_parse(raw.data(), raw.size());
    fm_set(fm, "synopsis", new_synopsis);
    std::string out = fm_write_document(fm, raw.data(), raw.size());

    std::string tmp = abs_path + ".tmp";
    FILE *wf = fopen(tmp.c_str(), "wb");
    if (!wf) return false;
    bool ok = out.empty() || fwrite(out.data(), 1, out.size(), wf) == out.size();
    if (ok && fflush(wf) != 0) ok = false;
    if (fclose(wf) != 0) ok = false;
    if (!ok) {
        remove(tmp.c_str());
        return false;
    }
    if (rename(tmp.c_str(), abs_path.c_str()) != 0) {
        remove(abs_path.c_str());
        if (rename(tmp.c_str(), abs_path.c_str()) != 0) {
            remove(tmp.c_str());
            return false;
        }
    }

    item.synopsis = new_synopsis;
    index_update_file(project_root_, item.rel_path, index_, &ws_doc_,
                      vault_wide_ws_ ? project_name_ : "");
    index_save(project_root_, index_);
    index_dirty_ = false;
    return true;
}

bool OutlinerModel::flush()
{
    bool ok = true;
    if (ws_dirty_) {
        if (ws_save_file_atomic(ws_doc_, ws_path_)) {
            ws_dirty_ = false;
        } else {
            ok = false;
        }
    }
    if (index_dirty_) {
        if (index_save(project_root_, index_)) {
            index_dirty_ = false;
        } else {
            ok = false;
        }
    }
    return ok;
}

bool OutlinerModel::create_scene(const std::string &title)
{
    if (project_root_.empty() || title.empty()) return false;
    /* Reject path separators / traversal */
    if (title == "." || title == ".." ||
        title.find('/') != std::string::npos ||
        title.find('\\') != std::string::npos) {
        return false;
    }

    std::string fname = title;
    if (!ends_with_md(fname.c_str())) {
        fname += ".md";
    }
    std::string rel = folder_rel_.empty() ? fname : (folder_rel_ + "/" + fname);
    std::string abs_path = project_root_ + "/" + rel;

    struct stat st{};
    if (stat(abs_path.c_str(), &st) == 0) {
        return false; /* already exists */
    }

    std::string clean_title = strip_md_ext(fname);
    std::string content = "---\ntitle: " + clean_title + "\n---\n\n";
    FILE *f = fopen(abs_path.c_str(), "wb");
    if (!f) return false;
    size_t nw = fwrite(content.data(), 1, content.size(), f);
    fclose(f);
    if (nw != content.size()) return false;

    /* Reload and select the newly created scene. */
    load(project_root_, project_name_, folder_rel_, rel);
    return true;
}

bool OutlinerModel::delete_selected()
{
    const OutlinerItem *sel = selected();
    if (!sel || project_root_.empty()) return false;
    std::string abs_path = project_root_ + "/" + sel->rel_path;
    if (std::remove(abs_path.c_str()) != 0) return false;

    index_.entries.erase(sel->rel_path);
    index_save(project_root_, index_);

    size_t prev_cursor = cursor_;
    load(project_root_, project_name_, folder_rel_, "");
    if (!items_.empty()) {
        cursor_ = std::min(prev_cursor, items_.size() - 1);
    }
    return true;
}

std::string OutlinerModel::format_header(int cols) const
{
    if (cols < 24) cols = 24;
    bool compact = (cols < 46);
    std::string scope_lbl = folder_rel_.empty() ? project_name_ : folder_rel_;
    if (compact) {
        scope_lbl = basename_of(scope_lbl);
    }

    std::string right;
    std::string tab_cue = compact ? "[Tab:Bind]" : "[Tab: Binder]";
    if (folder_target_ > 0) {
        right = tab_cue + " " + (compact ? ("[" + format_goal_short(folder_target_) + "]")
                                         : ("[Goal: " + format_goal_short(folder_target_) + "]"));
    } else {
        right = tab_cue + " [" + format_num_commas(folder_words_) + "w]";
    }

    std::string left = "OUTLINER > " + scope_lbl;
    int max_left = cols - (int)right.size() - 1;
    if (max_left < 6) max_left = 6;
    if ((int)left.size() > max_left) {
        left = left.substr(0, (size_t)(max_left - 1)) + "~";
    }
    int pad = cols - (int)left.size() - (int)right.size();
    if (pad < 1) pad = 1;
    return left + std::string((size_t)pad, ' ') + right;
}

std::vector<std::string> OutlinerModel::format_card(size_t idx, int cols) const
{
    std::vector<std::string> out;
    if (idx >= items_.size()) return out;
    if (cols < 24) cols = 24;
    bool compact = (cols < 46);
    const OutlinerItem &it = items_[idx];

    std::string prefix = (idx == cursor_) ? "> " : "  ";
    std::string badge = format_flag_badge(it.flag, compact);
    std::string progress = it.target > 0
                               ? (format_num_commas(it.words) + "/" +
                                  format_num_commas(it.target) + "w")
                               : (format_num_commas(it.words) + "w");
    std::string right = badge.empty() ? progress : (badge + " " + progress);

    int max_title = cols - (int)prefix.size() - (int)right.size() - 1;
    if (max_title < 4) max_title = 4;
    std::string title = it.title;
    if ((int)title.size() > max_title) {
        title = title.substr(0, (size_t)(max_title - 1)) + "~";
    }
    int pad = cols - (int)prefix.size() - (int)title.size() - (int)right.size();
    if (pad < 1) pad = 1;
    out.push_back(prefix + title + std::string((size_t)pad, ' ') + right);

    std::string syn_indent = compact ? "  " : "   ";
    int syn_width = cols - (int)syn_indent.size();
    size_t max_syn_lines = compact ? 3 : 2;
    std::vector<std::string> wrapped = wrap_text(it.synopsis, syn_width, max_syn_lines);
    for (const std::string &line : wrapped) {
        out.push_back(syn_indent + line);
    }
    return out;
}

std::string OutlinerModel::format_footer(int cols)
{
    std::string k_sw   = keymap_global().get_str(KeyAction::NavSwitchView);
    std::string k_edit = keymap_global().get_str(KeyAction::NavEditItem);
    std::string k_flag = keymap_global().get_str(KeyAction::NavCycleFlag);
    std::string k_new  = keymap_global().get_str(KeyAction::NavNewFile);
    std::string k_del  = keymap_global().get_str(KeyAction::NavDeleteItem);
    if (cols >= 46) {
        return "Open: [Ent]  Binder: [" + k_sw + "]  Move: [U/D]  Tag: [" + k_edit +
               "]  Flag: [" + k_flag + "]  New: [" + k_new + "]  Del: [" + k_del + "]";
    }
    return "Open: [Ent] Bind: [" + k_sw + "] Move: [U/D] New: [" + k_new + "] Del: [" + k_del + "]";
}

} /* namespace pocketscribe */
