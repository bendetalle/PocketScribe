/* project_config.cpp -- .pocketscribe/config.json & Project Homescreen model (US-005). */
#include "project_config.h"
#include "ws_structure.h"
#include "keymap.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>

namespace pocketscribe {

/* ---- Minimal self-contained JSON helpers (no external JSON lib needed) ---- */

static bool read_file_bytes(const std::string &path, std::string &out)
{
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return false;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return false; }
    long sz = ftell(f);
    if (sz < 0 || sz > 256 * 1024) { fclose(f); return false; }
    rewind(f);
    out.resize((size_t)sz);
    size_t n = sz > 0 ? fread(&out[0], 1, (size_t)sz, f) : 0;
    fclose(f);
    out.resize(n);
    return true;
}

static bool write_file_atomic(const std::string &path, const std::string &content)
{
    std::string tmp = path + ".tmp";
    FILE *f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = content.empty() ||
              fwrite(content.data(), 1, content.size(), f) == content.size();
    if (ok && fflush(f) != 0) ok = false;
    if (fclose(f) != 0) ok = false;
    if (!ok) {
        remove(tmp.c_str());
        return false;
    }
    if (rename(tmp.c_str(), path.c_str()) != 0) {
        /* ESP-IDF FATFS does not overwrite an existing destination on rename(). */
        remove(path.c_str());
        if (rename(tmp.c_str(), path.c_str()) != 0) {
            remove(tmp.c_str());
            return false;
        }
    }
    return true;
}

static std::string json_escape(const std::string &s)
{
    std::string out;
    out.reserve(s.size() + 4);
    for (unsigned char c : s) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (c < 0x20) {
                char buf[8];
                snprintf(buf, sizeof(buf), "\\u%04x", (unsigned)c);
                out += buf;
            } else {
                out.push_back((char)c);
            }
            break;
        }
    }
    return out;
}

static void skip_ws(const std::string &s, size_t &i)
{
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n'))
        i++;
}

static bool parse_json_string(const std::string &s, size_t &i, std::string &out)
{
    skip_ws(s, i);
    if (i >= s.size() || s[i] != '"') return false;
    i++;
    out.clear();
    while (i < s.size()) {
        char c = s[i++];
        if (c == '"') return true;
        if (c == '\\') {
            if (i >= s.size()) return false;
            char e = s[i++];
            switch (e) {
            case '"':  out.push_back('"');  break;
            case '\\': out.push_back('\\'); break;
            case '/':  out.push_back('/');  break;
            case 'n':  out.push_back('\n'); break;
            case 'r':  out.push_back('\r'); break;
            case 't':  out.push_back('\t'); break;
            default:   out.push_back(e);    break;
            }
        } else {
            out.push_back(c);
        }
    }
    return false;
}

static bool skip_json_value(const std::string &s, size_t &i)
{
    skip_ws(s, i);
    if (i >= s.size()) return false;
    if (s[i] == '"') {
        std::string tmp;
        return parse_json_string(s, i, tmp);
    }
    if (s[i] == '{' || s[i] == '[') {
        char open = s[i];
        char close = (open == '{') ? '}' : ']';
        int depth = 0;
        bool in_str = false;
        while (i < s.size()) {
            char c = s[i++];
            if (in_str) {
                if (c == '\\' && i < s.size()) { i++; continue; }
                if (c == '"') in_str = false;
            } else {
                if (c == '"') in_str = true;
                else if (c == open) depth++;
                else if (c == close) {
                    depth--;
                    if (depth == 0) return true;
                }
            }
        }
        return false;
    }
    size_t start = i;
    while (i < s.size() && s[i] != ',' && s[i] != '}' && s[i] != ']' &&
           !std::isspace((unsigned char)s[i])) {
        i++;
    }
    return i > start;
}

static std::string config_path_for(const std::string &project_root)
{
    return project_root + "/.pocketscribe/config.json";
}

ProjectConfig project_config_load(const std::string &project_root)
{
    ProjectConfig cfg;
    std::string raw;
    if (!read_file_bytes(config_path_for(project_root), raw)) return cfg;

    size_t i = 0;
    skip_ws(raw, i);
    if (i >= raw.size() || raw[i] != '{') return cfg;
    i++;

    ProjectConfig parsed;
    while (i < raw.size()) {
        skip_ws(raw, i);
        if (i < raw.size() && raw[i] == '}') return parsed;

        std::string key;
        if (!parse_json_string(raw, i, key)) return cfg;
        skip_ws(raw, i);
        if (i >= raw.size() || raw[i] != ':') return cfg;
        i++;
        skip_ws(raw, i);

        if (key == "sync_enabled") {
            if (raw.compare(i, 4, "true") == 0) {
                parsed.sync_enabled = true;
                i += 4;
            } else if (raw.compare(i, 5, "false") == 0) {
                parsed.sync_enabled = false;
                i += 5;
            } else {
                return cfg;
            }
        } else if (key == "label") {
            if (!parse_json_string(raw, i, parsed.label)) return cfg;
        } else if (key == "manuscript_folder") {
            if (!parse_json_string(raw, i, parsed.manuscript_folder)) return cfg;
        } else if (key == "split_ratio") {
            if (!parse_json_string(raw, i, parsed.split_ratio)) return cfg;
        } else if (key == "last_pinned_file") {
            if (!parse_json_string(raw, i, parsed.last_pinned_file)) return cfg;
        } else {
            if (!skip_json_value(raw, i)) return cfg;
        }

        skip_ws(raw, i);
        if (i < raw.size() && raw[i] == ',') {
            i++;
        } else if (i < raw.size() && raw[i] == '}') {
            return parsed;
        } else {
            return cfg;
        }
    }
    return cfg;
}

bool project_config_save(const std::string &project_root, const ProjectConfig &cfg)
{
    std::string dir = project_root + "/.pocketscribe";
    struct stat st;
    if (stat(dir.c_str(), &st) != 0) {
        if (mkdir(dir.c_str(), 0755) != 0) return false;
    }

    std::string json;
    json.reserve(256);
    json += "{\n";
    json += "  \"sync_enabled\": ";
    json += cfg.sync_enabled ? "true" : "false";
    json += ",\n";
    json += "  \"label\": \"" + json_escape(cfg.label) + "\",\n";
    json += "  \"manuscript_folder\": \"" + json_escape(cfg.manuscript_folder) + "\",\n";
    json += "  \"split_ratio\": \"" + json_escape(cfg.split_ratio) + "\",\n";
    json += "  \"last_pinned_file\": \"" + json_escape(cfg.last_pinned_file) + "\"\n";
    json += "}\n";

    return write_file_atomic(config_path_for(project_root), json);
}

/* ---- Project Homescreen model ---- */

static bool valid_project_dir_name(const char *name)
{
    if (!name || !name[0] || name[0] == '.') return false;
    if (strcasecmp(name, "System Volume Information") == 0) return false;
    size_t n = strlen(name);
    if (n > 32 || name[0] == ' ' || name[n - 1] == ' ') return false;
    for (size_t i = 0; i < n; i++) {
        char c = name[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '-' || c == '_' || c == ' ';
        if (!ok) return false;
    }
    return true;
}

static bool ends_with_md(const char *name)
{
    size_t n = strlen(name);
    return n >= 3 && strcasecmp(name + n - 3, ".md") == 0;
}

static uint32_t count_md_recursive(const std::string &dir, int depth)
{
    if (depth > 16) return 0;
    DIR *d = opendir(dir.c_str());
    if (!d) return 0;
    uint32_t total = 0;
    while (struct dirent *de = readdir(d)) {
        if (de->d_name[0] == '.') continue;
        std::string full = dir + "/" + de->d_name;
        struct stat st;
        if (stat(full.c_str(), &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            if (strcasecmp(de->d_name, "Word-Smith") == 0) continue;
            total += count_md_recursive(full, depth + 1);
        } else if (S_ISREG(st.st_mode)) {
            if (strcasecmp(de->d_name, "ws-structure.md") == 0 ||
                strcasecmp(de->d_name, "ws-settings.md") == 0) {
                continue;
            }
            if (ends_with_md(de->d_name)) total++;
        }
    }
    closedir(d);
    return total;
}

static std::string read_last_file_meta(const std::string &project_root)
{
    std::string raw;
    if (!read_file_bytes(project_root + "/.project.meta", raw)) return "";
    size_t pos = raw.find("last=");
    if (pos == std::string::npos) return "";
    size_t start = pos + 5;
    size_t end = raw.find('\n', start);
    std::string val = (end == std::string::npos) ? raw.substr(start) : raw.substr(start, end - start);
    while (!val.empty() && val.back() == '\r') val.pop_back();
    if (!val.empty() && (val[0] == '/' || val.find("..") != std::string::npos)) return "";
    return val;
}

static std::string format_word_count(uint64_t words)
{
    char buf[32];
    if (words >= 1000) {
        snprintf(buf, sizeof(buf), "%llu,%03llu",
                 (unsigned long long)(words / 1000),
                 (unsigned long long)(words % 1000));
        /* Support >= 1,000,000 cleanly too */
        if (words >= 1000000) {
            snprintf(buf, sizeof(buf), "%llu,%03llu,%03llu",
                     (unsigned long long)(words / 1000000),
                     (unsigned long long)((words / 1000) % 1000),
                     (unsigned long long)(words % 1000));
        }
    } else {
        snprintf(buf, sizeof(buf), "%llu", (unsigned long long)words);
    }
    return std::string(buf) + "w";
}

static bool has_git_cfg_repo_url(const std::string &project_root)
{
    FILE *f = fopen((project_root + "/git.cfg").c_str(), "r");
    if (!f) return false;
    char line[400];
    bool found = false;
    while (fgets(line, sizeof(line), f)) {
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        const char *k = line;
        while (*k == ' ' || *k == '\t') k++;
        if (*k == '#') continue;
        size_t kl = strlen(k);
        while (kl && (k[kl - 1] == ' ' || k[kl - 1] == '\t')) kl--;
        if (kl != 8 || strncmp(k, "repo_url", 8) != 0) continue;
        const char *v = eq + 1;
        while (*v == ' ' || *v == '\t') v++;
        size_t vl = strlen(v);
        while (vl && (v[vl - 1] == '\r' || v[vl - 1] == '\n' ||
                      v[vl - 1] == ' ' || v[vl - 1] == '\t'))
            vl--;
        if (vl >= 2 && ((v[0] == '"' && v[vl - 1] == '"') ||
                        (v[0] == '\'' && v[vl - 1] == '\''))) {
            v++;
            vl -= 2;
        }
        found = (vl > 0);
    }
    fclose(f);
    return found;
}

void HomeScreenModel::refresh(const std::string &sd_root, const std::string &select_name)
{
    sd_root_ = sd_root;
    rows_.clear();
    cursor_ = 0;

    DIR *d = opendir(sd_root.c_str());
    if (!d) return;

    std::vector<std::string> names;
    while (struct dirent *de = readdir(d)) {
        if (!valid_project_dir_name(de->d_name)) continue;
        if (strcasecmp(de->d_name, "Word-Smith") == 0) continue;
        std::string full = sd_root + "/" + de->d_name;
        struct stat st;
        if (stat(full.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) {
            names.emplace_back(de->d_name);
        }
    }
    closedir(d);

    std::sort(names.begin(), names.end(), [](const std::string &a, const std::string &b) {
        return strcasecmp(a.c_str(), b.c_str()) < 0;
    });

    for (const std::string &name : names) {
        HomeProjectRow row;
        row.name = name;
        row.root_path = sd_root + "/" + name;

        ProjectConfig cfg = project_config_load(row.root_path);
        row.label = cfg.label.empty() ? name : cfg.label;
        row.sync_enabled = cfg.sync_enabled;
        row.git_configured = has_git_cfg_repo_url(row.root_path);
        row.manuscript_folder = cfg.manuscript_folder;
        row.last_file = read_last_file_meta(row.root_path);

        ProjectIndex idx = index_load(row.root_path);
        if (!idx.entries.empty()) {
            row.doc_count = (uint32_t)idx.entries.size();
            uint64_t words = 0;
            for (const auto &kv : idx.entries) words += kv.second.words;
            row.total_words = words;
        } else {
            row.doc_count = count_md_recursive(row.root_path, 0);
            row.total_words = 0;
        }

        rows_.push_back(std::move(row));
    }

    if (!select_name.empty()) {
        for (size_t i = 0; i < rows_.size(); i++) {
            if (strcasecmp(rows_[i].name.c_str(), select_name.c_str()) == 0) {
                cursor_ = i;
                break;
            }
        }
    }
}

const HomeProjectRow *HomeScreenModel::selected() const
{
    if (cursor_ >= rows_.size()) return nullptr;
    return &rows_[cursor_];
}

void HomeScreenModel::move_cursor(int delta)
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

bool HomeScreenModel::toggle_selected_sync()
{
    if (cursor_ >= rows_.size()) return false;
    HomeProjectRow &row = rows_[cursor_];
    ProjectConfig cfg = project_config_load(row.root_path);
    cfg.sync_enabled = !row.sync_enabled;
    if (!project_config_save(row.root_path, cfg)) return false;
    row.sync_enabled = cfg.sync_enabled;
    return true;
}

bool HomeScreenModel::create_project(const std::string &sd_root, const std::string &name)
{
    if (sd_root.empty() || name.empty()) return false;
    if (name == "." || name == "..") return false;
    if (name.find('/') != std::string::npos || name.find('\\') != std::string::npos) {
        return false;
    }
    std::string proj_dir = sd_root + "/" + name;
    struct stat st{};
    if (stat(proj_dir.c_str(), &st) == 0) {
        return false; /* already exists */
    }
    if (mkdir(proj_dir.c_str(), 0755) != 0) {
        return false;
    }
    ProjectConfig cfg;
    cfg.sync_enabled = true;
    cfg.label = name;
    return project_config_save(proj_dir, cfg);
}

std::string HomeScreenModel::format_row(const HomeProjectRow &row, bool selected, int cols)
{
    if (cols < 24) cols = 24;
    std::string prefix = selected ? "> " : "  ";
    std::string sync_tag = (cols >= 46)
        ? (row.sync_enabled ? "[SYNC: ON]" : "[SYNC: OFF]")
        : (row.sync_enabled ? "[ON]" : "[OFF]");

    char meta[48];
    if (cols >= 46) {
        snprintf(meta, sizeof(meta), "%ud %s %s",
                 (unsigned)row.doc_count,
                 format_word_count(row.total_words).c_str(),
                 sync_tag.c_str());
    } else {
        snprintf(meta, sizeof(meta), "%s %s",
                 format_word_count(row.total_words).c_str(),
                 sync_tag.c_str());
    }

    std::string right(meta);
    int max_label = cols - (int)prefix.size() - (int)right.size() - 1;
    if (max_label < 4) max_label = 4;

    std::string lbl = row.label;
    if ((int)lbl.size() > max_label) {
        lbl = lbl.substr(0, (size_t)(max_label - 1)) + "~";
    }

    int pad = cols - (int)prefix.size() - (int)lbl.size() - (int)right.size();
    if (pad < 1) pad = 1;

    return prefix + lbl + std::string((size_t)pad, ' ') + right;
}

std::string HomeScreenModel::format_header(size_t project_count, int cols)
{
    char right[32];
    snprintf(right, sizeof(right), "[%zu %s]",
             project_count, project_count == 1 ? "project" : "projects");
    std::string left = (cols >= 46) ? "POCKETSCRIBE > Projects" : "PROJECTS";
    int pad = cols - (int)left.size() - (int)strlen(right);
    if (pad < 1) pad = 1;
    return left + std::string((size_t)pad, ' ') + right;
}

std::string HomeScreenModel::format_footer(int cols)
{
    std::string k_new  = keymap_global().get_str(KeyAction::NavNewFile);
    std::string k_menu = keymap_global().get_str(KeyAction::GlobalMenu);
    if (cols >= 46) {
        return "Binder: [Ent]  New: [" + k_new + "]  Menu: [" + k_menu + "]";
    }
    return "Bind: [Ent] New: [" + k_new + "]";
}

} /* namespace pocketscribe */
