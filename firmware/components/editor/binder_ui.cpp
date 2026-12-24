/* binder_ui.cpp -- Modal Folder/File Binder (Alt+B) model & formatting (US-006). */
#include "binder_ui.h"
#include "project_config.h"
#include "keymap.h"
#include "ps_fs.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <map>
#include <strings.h>
#include <sys/stat.h>

namespace pocketscribe {

static bool file_exists_stat(const std::string &p)
{
    struct stat st;
    return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

static bool ends_with_md(const char *name)
{
    size_t n = strlen(name);
    return n >= 3 && strcasecmp(name + n - 3, ".md") == 0;
}

static std::string parent_dir_of(const std::string &path)
{
    size_t slash = path.rfind('/');
    return (slash == std::string::npos) ? "" : path.substr(0, slash);
}

static std::string strip_md_ext(const std::string &name)
{
    if (name.size() >= 3 && strcasecmp(name.c_str() + name.size() - 3, ".md") == 0) {
        return name.substr(0, name.size() - 3);
    }
    return name;
}

static std::string format_words_commas(uint64_t w)
{
    char buf[32];
    if (w >= 1000000) {
        snprintf(buf, sizeof(buf), "%llu,%03llu,%03llu",
                 (unsigned long long)(w / 1000000),
                 (unsigned long long)((w / 1000) % 1000),
                 (unsigned long long)(w % 1000));
    } else if (w >= 1000) {
        snprintf(buf, sizeof(buf), "%llu,%03llu",
                 (unsigned long long)(w / 1000),
                 (unsigned long long)(w % 1000));
    } else {
        snprintf(buf, sizeof(buf), "%llu", (unsigned long long)w);
    }
    return std::string(buf) + "w";
}

static std::string abbrev_status(const std::string &status, bool compact)
{
    if (status.empty()) return "";
    std::string s = status;
    s[0] = (char)std::toupper((unsigned char)s[0]);
    if (!compact) return "[" + s + "]";
    if (s.size() > 3) s = s.substr(0, 3);
    return "[" + s + "]";
}

std::string BinderModel::find_ws_structure(const std::string &project_root,
                                           bool *out_vault_wide)
{
    return ws_find_structure_file(project_root, out_vault_wide, nullptr);
}

void BinderModel::scan_dirs(const std::string &abs_dir, const std::string &rel_dir,
                            TreeNode &parent, int depth)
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
            if (strcasecmp(name.c_str(), "Word-Smith") == 0) continue;
            TreeNode child;
            child.rel_path = rel_child;
            child.raw_name = name;
            child.display_name = name + "/";
            child.parent_folder = rel_dir;
            child.is_dir = true;
            child.mtime = (int64_t)st.st_mtime;
            scan_dirs(abs_child, rel_child, child, depth + 1);
            parent.children.push_back(std::move(child));
        } else if (S_ISREG(st.st_mode)) {
            if (strcasecmp(name.c_str(), "ws-structure.md") == 0 ||
                strcasecmp(name.c_str(), "ws-settings.md") == 0) {
                continue;
            }
            if (!ends_with_md(name.c_str())) continue;

            TreeNode child;
            child.rel_path = rel_child;
            child.raw_name = name;
            child.parent_folder = rel_dir;
            child.is_dir = false;
            child.mtime = (int64_t)st.st_mtime;

            auto it = index_.entries.find(rel_child);
            child.display_name = strip_md_ext(name);
            if (it != index_.entries.end()) {
                child.words = it->second.words;
                child.status = it->second.status;
            }

            /* Overlay flag from ws-structure.md if not cached in index. */
            if (child.status.empty()) {
                WsNoteGoal g = ws_get_note_goal(ws_doc_, rel_child);
                if (g.flag.empty() && !project_name_.empty()) {
                    g = ws_get_note_goal(ws_doc_, project_name_ + "/" + rel_child);
                }
                child.status = g.flag;
            }

            parent.children.push_back(std::move(child));
        }
    }
    closedir(d);
}

void BinderModel::sort_tree(TreeNode &node)
{
    /* Query ws-structure.md order for this folder: try project-relative scope
     * first, then vault-prefixed scope (e.g. "Sample Novel/Manuscript"). */
    std::vector<std::string> order = ws_get_order(ws_doc_, node.rel_path);
    if (order.empty() && !project_name_.empty()) {
        std::string vault_scope = node.rel_path.empty()
                                      ? project_name_
                                      : (project_name_ + "/" + node.rel_path);
        order = ws_get_order(ws_doc_, vault_scope);
    }

    std::map<std::string, size_t> rank;
    for (size_t i = 0; i < order.size(); i++) {
        const std::string &p = order[i];
        rank[p] = i;
        /* Also index project-relative form when order uses vault prefix. */
        if (!project_name_.empty()) {
            std::string prefix = project_name_ + "/";
            if (p.compare(0, prefix.size(), prefix) == 0) {
                std::string stripped = p.substr(prefix.size());
                if (rank.find(stripped) == rank.end()) rank[stripped] = i;
            }
        }
    }

    auto get_rank = [&](const TreeNode &c) -> size_t {
        auto it = rank.find(c.rel_path);
        if (it != rank.end()) return it->second;
        if (!project_name_.empty()) {
            it = rank.find(project_name_ + "/" + c.rel_path);
            if (it != rank.end()) return it->second;
        }
        it = rank.find(c.raw_name);
        if (it != rank.end()) return it->second;
        return SIZE_MAX;
    };

    std::sort(node.children.begin(), node.children.end(),
              [&](const TreeNode &a, const TreeNode &b) {
                  size_t ra = get_rank(a);
                  size_t rb = get_rank(b);
                  if (ra != rb) return ra < rb;
                  if (a.is_dir != b.is_dir) return a.is_dir;
                  if (!a.is_dir && a.mtime != b.mtime) return a.mtime > b.mtime;
                  return strcasecmp(a.raw_name.c_str(), b.raw_name.c_str()) < 0;
              });

    for (TreeNode &c : node.children) {
        if (c.is_dir) sort_tree(c);
    }
}

uint64_t BinderModel::rollup_words(TreeNode &node)
{
    if (!node.is_dir) return node.words;
    uint64_t sum = 0;
    for (TreeNode &c : node.children) {
        sum += rollup_words(c);
    }
    node.words = sum;
    return sum;
}

void BinderModel::expand_ancestors(const std::string &rel_path)
{
    std::string cur = parent_dir_of(rel_path);
    while (!cur.empty()) {
        expanded_.insert(cur);
        cur = parent_dir_of(cur);
    }
}

void BinderModel::flatten(const TreeNode &node, int depth)
{
    for (const TreeNode &c : node.children) {
        BinderRow r;
        r.rel_path = c.rel_path;
        r.name = c.display_name;
        r.parent_folder = c.parent_folder;
        r.is_dir = c.is_dir;
        r.expanded = c.is_dir && (expanded_.count(c.rel_path) > 0);
        r.depth = depth;
        r.words = c.words;
        r.status = c.status;
        rows_.push_back(std::move(r));

        if (c.is_dir && expanded_.count(c.rel_path) > 0) {
            flatten(c, depth + 1);
        }
    }
}

void BinderModel::rebuild_rows(const std::string &keep_path)
{
    std::string target = keep_path;
    if (target.empty() && cursor_ < rows_.size()) {
        target = rows_[cursor_].rel_path;
    }

    rows_.clear();
    flatten(root_, 0);

    if (rows_.empty()) {
        cursor_ = 0;
        return;
    }
    if (!target.empty()) {
        for (size_t i = 0; i < rows_.size(); i++) {
            if (rows_[i].rel_path == target) {
                cursor_ = i;
                return;
            }
        }
    }
    if (cursor_ >= rows_.size()) cursor_ = rows_.size() - 1;
}

void BinderModel::load(const std::string &project_root,
                       const std::string &project_name,
                       const std::string &active_file)
{
    project_root_ = project_root;
    project_name_ = project_name;
    ws_path_ = find_ws_structure(project_root, &vault_wide_ws_);
    ws_doc_ = ws_load_file(ws_path_);
    index_ = index_load(project_root);

    /* If index.json hasn't been built yet, build it once so word counts and
     * synopses are immediately available without scanning on future opens. */
    if (index_.entries.empty()) {
        index_refresh(project_root, index_, &ws_doc_,
                      vault_wide_ws_ ? project_name : "");
        index_save(project_root, index_);
    }

    root_ = TreeNode{};
    root_.is_dir = true;
    root_.rel_path = "";
    scan_dirs(project_root, "", root_, 0);
    sort_tree(root_);
    total_words_ = rollup_words(root_);

    expanded_.clear();
    /* Expand configured manuscript folder (or first top-level dir) by default. */
    ProjectConfig cfg = project_config_load(project_root);
    if (!cfg.manuscript_folder.empty()) {
        expanded_.insert(cfg.manuscript_folder);
    } else if (!root_.children.empty() && root_.children[0].is_dir) {
        expanded_.insert(root_.children[0].rel_path);
    }
    if (!active_file.empty()) {
        expand_ancestors(active_file);
    }

    cursor_ = 0;
    rebuild_rows(active_file);
}

const BinderRow *BinderModel::selected() const
{
    if (cursor_ >= rows_.size()) return nullptr;
    return &rows_[cursor_];
}

void BinderModel::move_cursor(int delta)
{
    if (rows_.empty()) {
        cursor_ = 0;
        return;
    }
    int n = (int)rows_.size();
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

void BinderModel::expand_selected()
{
    const BinderRow *sel = selected();
    if (!sel || !sel->is_dir) return;
    if (!sel->expanded) {
        std::string p = sel->rel_path;
        expanded_.insert(p);
        rebuild_rows(p);
    } else if (cursor_ + 1 < rows_.size() && rows_[cursor_ + 1].depth > sel->depth) {
        cursor_++;
    }
}

void BinderModel::collapse_selected()
{
    const BinderRow *sel = selected();
    if (!sel) return;
    if (sel->is_dir && sel->expanded) {
        std::string p = sel->rel_path;
        expanded_.erase(p);
        rebuild_rows(p);
    } else if (!sel->parent_folder.empty()) {
        std::string parent = sel->parent_folder;
        for (size_t i = 0; i < rows_.size(); i++) {
            if (rows_[i].rel_path == parent) {
                cursor_ = i;
                return;
            }
        }
    }
}

bool BinderModel::activate_selected(std::string &out_file)
{
    const BinderRow *sel = selected();
    if (!sel) return false;
    if (sel->is_dir) {
        std::string p = sel->rel_path;
        if (sel->expanded) expanded_.erase(p);
        else expanded_.insert(p);
        rebuild_rows(p);
        return false;
    }
    out_file = sel->rel_path;
    return true;
}

bool BinderModel::select_path(const std::string &rel_path)
{
    if (rel_path.empty()) return false;
    expand_ancestors(rel_path);
    rebuild_rows(rel_path);
    return cursor_ < rows_.size() && rows_[cursor_].rel_path == rel_path;
}

void BinderModel::outliner_context(std::string &out_folder, std::string &out_scene) const
{
    const BinderRow *sel = selected();
    if (!sel) {
        out_folder.clear();
        out_scene.clear();
        return;
    }
    if (sel->is_dir) {
        out_folder = sel->rel_path;
        out_scene.clear();
    } else {
        out_folder = sel->parent_folder;
        out_scene = sel->rel_path;
    }
}

std::string BinderModel::format_header(int cols) const
{
    if (cols < 24) cols = 24;
    std::string right = (cols >= 46)
        ? ("[Tab: Outliner] [" + format_words_commas(total_words_) + "]")
        : ("[Tab:Out] [" + format_words_commas(total_words_) + "]");
    std::string prefix = (cols >= 46) ? ("BINDER: " + project_name_) : project_name_;
    int max_left = cols - (int)right.size() - 1;
    if (max_left < 4) max_left = 4;
    if ((int)prefix.size() > max_left) {
        prefix = prefix.substr(0, (size_t)(max_left - 1)) + "~";
    }
    int pad = cols - (int)prefix.size() - (int)right.size();
    if (pad < 1) pad = 1;
    return prefix + std::string((size_t)pad, ' ') + right;
}

std::string BinderModel::format_row(size_t idx, int cols) const
{
    if (idx >= rows_.size()) return "";
    if (cols < 24) cols = 24;
    const BinderRow &r = rows_[idx];
    bool sel = (idx == cursor_);
    bool compact = (cols < 46);

    std::string indent((size_t)(r.depth * 2), ' ');
    std::string marker;
    if (r.is_dir) {
        marker = sel ? (r.expanded ? ">v " : ">> ") : (r.expanded ? "v " : "> ");
    } else {
        marker = sel ? "> " : "  ";
    }

    std::string right;
    std::string badge = abbrev_status(r.status, compact);
    std::string wc = "[" + format_words_commas(r.words) + "]";
    if (!badge.empty() && !r.is_dir) {
        right = badge + " " + wc;
    } else if (r.words > 0 || !r.is_dir) {
        right = wc;
    }

    std::string left = indent + marker + r.name;
    int max_left = cols - (int)right.size() - (right.empty() ? 0 : 1);
    if (max_left < 4) max_left = 4;
    if ((int)left.size() > max_left) {
        left = left.substr(0, (size_t)(max_left - 1)) + "~";
    }

    if (right.empty()) return left;
    int pad = cols - (int)left.size() - (int)right.size();
    if (pad < 1) pad = 1;
    return left + std::string((size_t)pad, ' ') + right;
}

std::string BinderModel::format_footer(int cols)
{
    std::string k_new  = keymap_global().get_str(KeyAction::NavNewFile);
    std::string k_dir  = keymap_global().get_str(KeyAction::NavNewFolder);
    std::string k_move = keymap_global().get_str(KeyAction::NavMoveItem);
    std::string k_sw   = keymap_global().get_str(KeyAction::NavSwitchView);
    std::string k_del  = keymap_global().get_str(KeyAction::NavDeleteItem);
    if (cols >= 46) {
        return "Open: [Ent]  File: [" + k_new + "]  Dir: [" + k_dir +
               "]  Move: [" + k_move + "]  Outliner: [" + k_sw + "]  Del: [" + k_del + "]";
    }
    return "Open: [Ent] New: [" + k_new + "/" + k_dir +
           "] Move: [" + k_move + "] Del: [" + k_del + "]";
}

static bool valid_single_segment_name(const std::string &name)
{
    if (name.empty() || name == "." || name == "..") return false;
    return name.find('/') == std::string::npos && name.find('\\') == std::string::npos;
}

bool BinderModel::create_file(const std::string &title)
{
    if (project_root_.empty() || !valid_single_segment_name(title)) return false;

    std::string target_dir;
    if (const BinderRow *sel = selected()) {
        target_dir = sel->is_dir ? sel->rel_path : sel->parent_folder;
    }

    std::string fname = title;
    size_t n = fname.size();
    bool has_md = (n >= 3 && strcasecmp(fname.c_str() + n - 3, ".md") == 0);
    if (!has_md) fname += ".md";

    std::string rel = target_dir.empty() ? fname : (target_dir + "/" + fname);
    std::string abs_path = project_root_ + "/" + rel;

    struct stat st{};
    if (stat(abs_path.c_str(), &st) == 0) return false;

    std::string clean_title = has_md ? fname.substr(0, fname.size() - 3) : title;
    std::string content = "---\ntitle: " + clean_title + "\n---\n\n";
    FILE *f = fopen(abs_path.c_str(), "wb");
    if (!f) return false;
    size_t nw = fwrite(content.data(), 1, content.size(), f);
    fclose(f);
    if (nw != content.size()) return false;

    if (!target_dir.empty()) expanded_.insert(target_dir);
    load(project_root_, project_name_, rel);
    select_path(rel);
    return true;
}

bool BinderModel::create_folder(const std::string &name)
{
    if (project_root_.empty() || !valid_single_segment_name(name)) return false;

    std::string target_dir;
    if (const BinderRow *sel = selected()) {
        target_dir = sel->is_dir ? sel->rel_path : sel->parent_folder;
    }

    std::string rel = target_dir.empty() ? name : (target_dir + "/" + name);
    std::string abs_path = project_root_ + "/" + rel;

    struct stat st{};
    if (stat(abs_path.c_str(), &st) == 0) return false;
    if (mkdir(abs_path.c_str(), 0755) != 0) return false;

    if (!target_dir.empty()) expanded_.insert(target_dir);
    load(project_root_, project_name_, "");
    select_path(rel);
    return true;
}

static void collect_dirs_rec(const std::string &abs_dir,
                             const std::string &rel_dir,
                             std::vector<std::string> &out,
                             int depth = 0)
{
    if (depth > ps_fs::kMaxTreeDepth) return;
    DIR *dp = opendir(abs_dir.c_str());
    if (!dp) return;
    std::vector<std::string> subdirs;
    struct dirent *ent;
    while ((ent = readdir(dp)) != nullptr) {
        if (ent->d_name[0] == '.') continue;
        std::string name(ent->d_name);
        if (strcasecmp(name.c_str(), "Word-Smith") == 0) continue;
        std::string abs_child = abs_dir + "/" + name;
        struct stat st{};
        if (stat(abs_child.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) {
            subdirs.push_back(name);
        }
    }
    closedir(dp);
    std::sort(subdirs.begin(), subdirs.end(), [](const std::string &a, const std::string &b) {
        return strcasecmp(a.c_str(), b.c_str()) < 0;
    });
    for (const std::string &sub : subdirs) {
        std::string rel_child = rel_dir.empty() ? sub : (rel_dir + "/" + sub);
        out.push_back(rel_child);
        collect_dirs_rec(abs_dir + "/" + sub, rel_child, out, depth + 1);
    }
}

std::vector<std::string> BinderModel::list_folders() const
{
    std::vector<std::string> out;
    out.push_back(""); /* Project root */
    if (!project_root_.empty()) {
        collect_dirs_rec(project_root_, "", out);
    }
    return out;
}

bool BinderModel::move_selected_file(const std::string &dest_folder_rel)
{
    const BinderRow *sel = selected();
    if (!sel || sel->is_dir || project_root_.empty()) return false;
    if (dest_folder_rel == sel->parent_folder) return false;
    if (!dest_folder_rel.empty() &&
        (dest_folder_rel.find("..") != std::string::npos || dest_folder_rel[0] == '/')) {
        return false;
    }

    size_t slash = sel->rel_path.rfind('/');
    std::string fname = (slash == std::string::npos) ? sel->rel_path : sel->rel_path.substr(slash + 1);
    std::string new_rel = dest_folder_rel.empty() ? fname : (dest_folder_rel + "/" + fname);
    std::string old_abs = project_root_ + "/" + sel->rel_path;
    std::string new_abs = project_root_ + "/" + new_rel;

    if (file_exists_stat(new_abs)) return false;
    if (rename(old_abs.c_str(), new_abs.c_str()) != 0) return false;

    auto it = index_.entries.find(sel->rel_path);
    if (it != index_.entries.end()) {
        IndexEntry entry = it->second;
        index_.entries.erase(it);
        index_.entries[new_rel] = entry;
        index_save(project_root_, index_);
    }

    if (!dest_folder_rel.empty()) expanded_.insert(dest_folder_rel);
    load(project_root_, project_name_, new_rel);
    select_path(new_rel);
    return true;
}

bool BinderModel::delete_selected_file()
{
    const BinderRow *sel = selected();
    if (!sel || sel->is_dir || project_root_.empty()) return false;
    std::string abs_path = project_root_ + "/" + sel->rel_path;
    if (std::remove(abs_path.c_str()) != 0) return false;

    index_.entries.erase(sel->rel_path);
    index_save(project_root_, index_);

    size_t prev_cursor = cursor_;
    load(project_root_, project_name_, "");
    if (!rows_.empty()) {
        cursor_ = std::min(prev_cursor, rows_.size() - 1);
    }
    return true;
}

} /* namespace pocketscribe */
