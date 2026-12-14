/* ws_structure.cpp -- Word-Smith ws-structure.md parser/writer & index.json cache. */

#include "ws_structure.h"
#include "frontmatter.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <set>
#include <sys/stat.h>
#include <unistd.h>

namespace pocketscribe {

namespace {

static const char *const STRUCT_MARK_START = "<!-- wordsmith:structure:start -->";
static const char *const STRUCT_MARK_END   = "<!-- wordsmith:structure:end -->";
static const char *const EXPORT_MARK_START = "<!-- wordsmith:export:start -->";
static const char *const EXPORT_MARK_END   = "<!-- wordsmith:export:end -->";
static const char *const EM_DASH_UTF8      = "\xE2\x80\x94"; /* U+2014 — */
static const char *const EN_DASH_UTF8      = "\xE2\x80\x93"; /* U+2013 – */
static const char *const MID_DOT_UTF8      = "\xC2\xB7";     /* U+00B7 · */

static std::string trim(const std::string &s)
{
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) b--;
    return s.substr(a, b - a);
}

static bool starts_with(const std::string &s, const char *prefix)
{
    size_t pl = strlen(prefix);
    return s.size() >= pl && s.compare(0, pl, prefix) == 0;
}

static bool ends_with_ci(const std::string &s, const char *sfx)
{
    size_t sl = strlen(sfx);
    if (s.size() <= sl) return false;
    size_t off = s.size() - sl;
    for (size_t i = 0; i < sl; i++) {
        if (std::tolower((unsigned char)s[off + i]) != std::tolower((unsigned char)sfx[i]))
            return false;
    }
    return true;
}

/* Find a " <sep> " separator surrounded by spaces/tabs.
 * If find_last is true, returns the LAST match (for goals/targets/deadlines);
 * otherwise returns the FIRST match (for props/colors/columns). */
static bool split_dash_sep(const std::string &text, bool find_last, bool allow_ascii,
                           std::string &left_out, std::string &right_out)
{
    size_t best_pos = std::string::npos;
    size_t best_len = 0;

    auto scan_sep = [&](const char *sep) {
        size_t sl = strlen(sep);
        size_t pos = 0;
        while ((pos = text.find(sep, pos)) != std::string::npos) {
            bool left_ws  = (pos > 0 && (text[pos - 1] == ' ' || text[pos - 1] == '\t'));
            bool right_ws = (pos + sl < text.size() &&
                             (text[pos + sl] == ' ' || text[pos + sl] == '\t'));
            if (left_ws && right_ws) {
                if (best_pos == std::string::npos ||
                    (find_last ? (pos > best_pos) : (pos < best_pos))) {
                    best_pos = pos;
                    best_len = sl;
                }
            }
            pos += sl;
        }
    };

    scan_sep(EM_DASH_UTF8);
    scan_sep(EN_DASH_UTF8);
    if (best_pos == std::string::npos && allow_ascii) {
        scan_sep("-");
        scan_sep(":");
    }

    if (best_pos == std::string::npos) return false;
    left_out  = trim(text.substr(0, best_pos));
    right_out = trim(text.substr(best_pos + best_len));
    return !left_out.empty() && !right_out.empty();
}

static bool is_valid_flag(const std::string &w)
{
    return w == "draft" || w == "revise" || w == "done" ||
           w == "outline" || w == "blocked";
}

static WsNoteGoal parse_goal_note(const std::string &note)
{
    WsNoteGoal g;
    /* First run of digits (allowing commas/spaces inside number) */
    size_t i = 0;
    while (i < note.size() && !std::isdigit((unsigned char)note[i])) i++;
    if (i < note.size()) {
        uint64_t val = 0;
        while (i < note.size() && (std::isdigit((unsigned char)note[i]) || note[i] == ',')) {
            if (std::isdigit((unsigned char)note[i])) {
                val = val * 10 + (uint64_t)(note[i] - '0');
                if (val > 10000000ULL) val = 10000000ULL;
            }
            i++;
        }
        g.target = (uint32_t)val;
    }
    /* First ASCII word matching a known Word-Smith flag */
    size_t p = 0;
    while (p < note.size()) {
        while (p < note.size() && !std::isalpha((unsigned char)note[p])) p++;
        size_t s = p;
        while (p < note.size() && std::isalpha((unsigned char)note[p])) p++;
        if (p > s) {
            std::string w = note.substr(s, p - s);
            for (char &c : w) c = (char)std::tolower((unsigned char)c);
            if (is_valid_flag(w)) {
                g.flag = w;
                break;
            }
        }
    }
    return g;
}

static bool read_file_to_string(const std::string &path, std::string &out)
{
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) {
        fclose(f);
        return false;
    }
    out.resize((size_t)sz);
    if (sz > 0) {
        size_t n = fread(&out[0], 1, (size_t)sz, f);
        out.resize(n);
    }
    fclose(f);
    return true;
}

static bool write_file_atomic(const std::string &path, const std::string &data)
{
    std::string tmp = path + ".tmp";
    FILE *f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = true;
    if (!data.empty()) {
        ok = (fwrite(data.data(), 1, data.size(), f) == data.size());
    }
    if (fflush(f) != 0) ok = false;
    if (fclose(f) != 0) ok = false;
    if (!ok) {
        unlink(tmp.c_str());
        return false;
    }
    if (rename(tmp.c_str(), path.c_str()) != 0) {
        /* ESP-IDF FATFS does not overwrite an existing destination on rename(). */
        unlink(path.c_str());
        if (rename(tmp.c_str(), path.c_str()) != 0) {
            unlink(tmp.c_str());
            return false;
        }
    }
    return true;
}

static std::string json_escape(const std::string &s)
{
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b";  break;
        case '\f': out += "\\f";  break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (c < 0x20) {
                char buf[8];
                snprintf(buf, sizeof(buf), "\\u%04x", c);
                out += buf;
            } else {
                out.push_back((char)c);
            }
        }
    }
    return out;
}

/* Minimal recursive-descent JSON reader tailored for .pocketscribe/index.json. */
struct JsonReader {
    const char *p;
    const char *end;

    void skip_ws()
    {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
    }

    bool consume(char c)
    {
        skip_ws();
        if (p < end && *p == c) { p++; return true; }
        return false;
    }

    bool parse_string(std::string &out)
    {
        skip_ws();
        if (p >= end || *p != '"') return false;
        p++;
        out.clear();
        while (p < end && *p != '"') {
            if (*p == '\\') {
                p++;
                if (p >= end) return false;
                char c = *p++;
                switch (c) {
                case '"':  out.push_back('"');  break;
                case '\\': out.push_back('\\'); break;
                case '/':  out.push_back('/');  break;
                case 'b':  out.push_back('\b'); break;
                case 'f':  out.push_back('\f'); break;
                case 'n':  out.push_back('\n'); break;
                case 'r':  out.push_back('\r'); break;
                case 't':  out.push_back('\t'); break;
                case 'u': {
                    if (p + 4 > end) return false;
                    unsigned int cp = 0;
                    for (int i = 0; i < 4; i++) {
                        char h = p[i];
                        cp <<= 4;
                        if (h >= '0' && h <= '9') cp |= (unsigned int)(h - '0');
                        else if (h >= 'a' && h <= 'f') cp |= (unsigned int)(h - 'a' + 10);
                        else if (h >= 'A' && h <= 'F') cp |= (unsigned int)(h - 'A' + 10);
                        else return false;
                    }
                    p += 4;
                    if (cp < 0x80) out.push_back((char)cp);
                    else if (cp < 0x800) {
                        out.push_back((char)(0xC0 | (cp >> 6)));
                        out.push_back((char)(0x80 | (cp & 0x3F)));
                    } else {
                        out.push_back((char)(0xE0 | (cp >> 12)));
                        out.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
                        out.push_back((char)(0x80 | (cp & 0x3F)));
                    }
                    break;
                }
                default: out.push_back(c); break;
                }
            } else {
                out.push_back(*p++);
            }
        }
        if (p >= end || *p != '"') return false;
        p++;
        return true;
    }

    bool parse_int64(int64_t &out)
    {
        skip_ws();
        if (p >= end) return false;
        char *ep = nullptr;
        long long v = strtoll(p, &ep, 10);
        if (ep == p) return false;
        p = ep;
        out = (int64_t)v;
        return true;
    }

    bool skip_value()
    {
        skip_ws();
        if (p >= end) return false;
        if (*p == '"') { std::string dummy; return parse_string(dummy); }
        if (*p == '{') {
            p++;
            if (consume('}')) return true;
            while (true) {
                std::string k;
                if (!parse_string(k) || !consume(':') || !skip_value()) return false;
                if (consume(',')) continue;
                return consume('}');
            }
        }
        if (*p == '[') {
            p++;
            if (consume(']')) return true;
            while (true) {
                if (!skip_value()) return false;
                if (consume(',')) continue;
                return consume(']');
            }
        }
        while (p < end && *p != ',' && *p != '}' && *p != ']' &&
               *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') p++;
        return true;
    }
};

static std::string title_from_rel_path(const std::string &rel_path)
{
    size_t slash = rel_path.rfind('/');
    std::string base = (slash == std::string::npos) ? rel_path : rel_path.substr(slash + 1);
    if (ends_with_ci(base, ".md")) base.resize(base.size() - 3);
    return base;
}

static void walk_md_files(const std::string &root, const std::string &rel_dir,
                          std::vector<std::string> &out)
{
    std::string dir_path = rel_dir.empty() ? root : (root + "/" + rel_dir);
    DIR *d = opendir(dir_path.c_str());
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d)) != nullptr) {
        const char *name = de->d_name;
        if (!name || name[0] == '.') continue; /* skips ., .., .git, .pocketscribe, .meta */
        std::string rel = rel_dir.empty() ? std::string(name) : (rel_dir + "/" + name);
        std::string full = root + "/" + rel;
        struct stat st;
        if (stat(full.c_str(), &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            walk_md_files(root, rel, out);
        } else if (S_ISREG(st.st_mode)) {
            if (strcmp(name, "ws-structure.md") == 0) continue;
            if (ends_with_ci(rel, ".md")) {
                out.push_back(rel);
            }
        }
    }
    closedir(d);
}

static std::string make_vault_path(const std::string &vault_prefix, const std::string &rel_path)
{
    if (vault_prefix.empty()) return rel_path;
    return vault_prefix + "/" + rel_path;
}

static void apply_ws_metadata(IndexEntry &entry, const WsStructureDoc *ws_doc,
                              const std::string &vault_path, const std::string &rel_path)
{
    if (!ws_doc) return;
    WsNoteGoal g = ws_get_note_goal(*ws_doc, vault_path);
    if (g.target == 0 && g.flag.empty() && vault_path != rel_path) {
        g = ws_get_note_goal(*ws_doc, rel_path);
    }
    if (g.target > 0) entry.target = g.target;
    if (!g.flag.empty()) entry.status = g.flag;
}

static bool parse_file_into_entry(const std::string &full_path,
                                  const std::string &rel_path,
                                  const struct stat &st,
                                  const WsStructureDoc *ws_doc,
                                  const std::string &vault_prefix,
                                  IndexEntry &out)
{
    std::string content;
    if (!read_file_to_string(full_path, content)) return false;

    FrontmatterDoc fm = fm_parse(content.data(), content.size());
    out = IndexEntry{};
    out.mtime = (int64_t)st.st_mtime;
    out.size  = (uint64_t)st.st_size;
    out.title = title_from_rel_path(rel_path);
    out.body_offset = (uint32_t)fm.body_offset;
    out.words = fm_count_prose_words(content.data(), content.size());

    std::string v;
    if (fm_get(fm, "title", v) && !v.empty()) out.title = v;
    if (fm_get(fm, "synopsis", v)) out.synopsis = v;
    if (fm_get(fm, "status", v)) out.status = v;
    if (fm_get(fm, "target", v)) {
        long t = strtol(v.c_str(), nullptr, 10);
        if (t > 0) out.target = (uint32_t)t;
    }

    /* Word-Smith ws-structure.md goals/flags take precedence for target & flag. */
    apply_ws_metadata(out, ws_doc, make_vault_path(vault_prefix, rel_path), rel_path);
    return true;
}

} /* anonymous namespace */

WsStructureDoc ws_parse(const char *data, size_t len)
{
    WsStructureDoc doc;
    if (!data || len == 0) return doc;
    std::string body(data, len);

    const char *m_start = STRUCT_MARK_START;
    const char *m_end   = STRUCT_MARK_END;
    size_t a = body.find(m_start);
    size_t b = body.find(m_end);
    if (a == std::string::npos || b == std::string::npos || b < a) {
        m_start = EXPORT_MARK_START;
        m_end   = EXPORT_MARK_END;
        a = body.find(m_start);
        b = body.find(m_end);
        if (a == std::string::npos || b == std::string::npos || b < a) {
            return doc;
        }
        doc.legacy_export_markers = true;
    }

    doc.has_markers = true;
    doc.prefix_outside = body.substr(0, a);
    size_t inner_start = a + strlen(m_start);
    if (inner_start < b && body[inner_start] == '\r') inner_start++;
    if (inner_start < b && body[inner_start] == '\n') inner_start++;

    size_t after_end = b + strlen(m_end);
    if (after_end < body.size() && body[after_end] == '\r') after_end++;
    if (after_end < body.size() && body[after_end] == '\n') after_end++;
    doc.suffix_outside = body.substr(after_end);

    std::string inner = body.substr(inner_start, b - inner_start);

    WsSection *cur = nullptr;
    size_t pos = 0;
    while (pos <= inner.size()) {
        size_t nl = inner.find('\n', pos);
        if (nl == std::string::npos) nl = inner.size();
        std::string line = inner.substr(pos, nl - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();

        if (starts_with(line, "### ")) {
            WsSection sec;
            sec.scope = trim(line.substr(4));
            doc.sections.push_back(std::move(sec));
            cur = &doc.sections.back();
        } else if (!cur) {
            doc.preamble += line;
            if (nl < inner.size()) doc.preamble.push_back('\n');
        } else {
            cur->raw_lines.push_back(line);
            std::string t = trim(line);
            if (t.size() >= 2 && t[0] == '-' && (t[1] == ' ' || t[1] == '\t')) {
                std::string after_dash = trim(t.substr(1));
                const std::string &sc = cur->scope;
                bool is_first_split = starts_with(sc, "props: ") ||
                                      starts_with(sc, "colors: ") ||
                                      starts_with(sc, "columns: ");
                bool is_last_split  = starts_with(sc, "goals: ") ||
                                      starts_with(sc, "targets: ") ||
                                      starts_with(sc, "deadlines: ");

                std::string lhs, rhs;
                if (is_first_split && split_dash_sep(after_dash, false, false, lhs, rhs)) {
                    cur->rows.push_back(WsRow{ lhs, true, rhs, false });
                } else if (is_last_split && split_dash_sep(after_dash, true, true, lhs, rhs)) {
                    cur->rows.push_back(WsRow{ lhs, true, rhs, false });
                } else if (after_dash.size() >= 4 && after_dash[0] == '[' &&
                           (after_dash[1] == ' ' || after_dash[1] == 'x' || after_dash[1] == 'X') &&
                           after_dash[2] == ']') {
                    bool checked = (after_dash[1] != ' ');
                    std::string p = trim(after_dash.substr(3));
                    if (!p.empty()) {
                        cur->rows.push_back(WsRow{ p, checked, "", true });
                    }
                } else if (!after_dash.empty() && after_dash[0] != '[') {
                    cur->rows.push_back(WsRow{ after_dash, true, "", false });
                }
            }
        }

        if (nl == inner.size()) break;
        pos = nl + 1;
    }

    return doc;
}

std::string ws_find_structure_file(const std::string &project_root,
                                   bool *out_vault_wide,
                                   bool *out_exists)
{
    if (out_vault_wide) *out_vault_wide = false;
    if (out_exists) *out_exists = false;

    auto is_reg = [](const std::string &p) {
        struct stat st;
        return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
    };

    std::string p1 = project_root + "/ws-structure.md";
    if (is_reg(p1)) {
        if (out_exists) *out_exists = true;
        return p1;
    }

    std::string p2 = project_root + "/Word-Smith/ws-structure.md";
    if (is_reg(p2)) {
        if (out_exists) *out_exists = true;
        return p2;
    }

    size_t sl = project_root.find_last_of('/');
    std::string parent = (sl != std::string::npos && sl > 0) ? project_root.substr(0, sl) : std::string();
    if (!parent.empty()) {
        std::string p3 = parent + "/Word-Smith/ws-structure.md";
        if (is_reg(p3)) {
            if (out_vault_wide) *out_vault_wide = true;
            if (out_exists) *out_exists = true;
            return p3;
        }
    }
    return p1;
}

WsStructureDoc ws_load_file(const std::string &file_path)
{
    std::string content;
    if (!read_file_to_string(file_path, content)) return WsStructureDoc{};
    return ws_parse(content.data(), content.size());
}

std::vector<std::string> ws_get_order(const WsStructureDoc &doc, const std::string &folder_scope)
{
    std::string key = "order: " + folder_scope;
    std::vector<std::string> out;
    for (const auto &sec : doc.sections) {
        if (sec.scope == key) {
            for (const auto &r : sec.rows) out.push_back(r.path);
            break;
        }
    }
    return out;
}

WsNoteGoal ws_get_note_goal(const WsStructureDoc &doc, const std::string &vault_path)
{
    for (const auto &sec : doc.sections) {
        if (sec.scope == "goals: notes") {
            for (const auto &r : sec.rows) {
                if (r.path == vault_path) return parse_goal_note(r.note);
            }
            break;
        }
    }
    return WsNoteGoal{};
}

uint32_t ws_get_folder_target(const WsStructureDoc &doc, const std::string &folder_path)
{
    std::string key = folder_path.empty() ? "/" : folder_path;
    for (const auto &sec : doc.sections) {
        if (sec.scope == "targets: folders") {
            for (const auto &r : sec.rows) {
                if (r.path == key) return parse_goal_note(r.note).target;
            }
            break;
        }
    }
    return 0;
}

std::vector<std::string> ws_get_user_columns(const WsStructureDoc &doc)
{
    std::vector<std::string> out;
    for (const auto &sec : doc.sections) {
        if (sec.scope == "columns: user") {
            for (const auto &r : sec.rows) out.push_back(r.path);
            break;
        }
    }
    return out;
}

void ws_set_order(WsStructureDoc &doc, const std::string &folder_scope,
                  const std::vector<std::string> &ordered_paths)
{
    std::string key = "order: " + folder_scope;
    WsSection *target = nullptr;
    for (auto &sec : doc.sections) {
        if (sec.scope == key) { target = &sec; break; }
    }
    if (!target) {
        doc.sections.push_back(WsSection{ key, {}, true, {} });
        target = &doc.sections.back();
    }
    target->rows.clear();
    for (const auto &p : ordered_paths) {
        if (!p.empty()) target->rows.push_back(WsRow{ p, true, "", false });
    }
    target->dirty = true;
    doc.has_markers = true;
}

bool ws_move_in_order(WsStructureDoc &doc, const std::string &folder_scope,
                      const std::string &item_path, int delta)
{
    std::string key = "order: " + folder_scope;
    for (auto &sec : doc.sections) {
        if (sec.scope != key) continue;
        for (size_t i = 0; i < sec.rows.size(); i++) {
            if (sec.rows[i].path == item_path) {
                long dest = (long)i + delta;
                if (dest < 0 || dest >= (long)sec.rows.size() || dest == (long)i) return false;
                std::swap(sec.rows[i], sec.rows[(size_t)dest]);
                sec.dirty = true;
                return true;
            }
        }
        return false;
    }
    return false;
}

void ws_set_note_goal(WsStructureDoc &doc, const std::string &vault_path,
                      uint32_t target_words, const std::string &flag)
{
    if (vault_path.empty()) return;
    std::string note;
    if (target_words > 0) note = std::to_string(target_words);
    if (target_words > 0 && !flag.empty()) {
        note += " ";
        note += MID_DOT_UTF8;
        note += " ";
    }
    if (!flag.empty()) note += flag;

    WsSection *sec = nullptr;
    for (auto &s : doc.sections) {
        if (s.scope == "goals: notes") { sec = &s; break; }
    }
    if (!sec) {
        if (note.empty()) return;
        doc.sections.push_back(WsSection{ "goals: notes", {}, true, {} });
        sec = &doc.sections.back();
    }

    for (auto it = sec->rows.begin(); it != sec->rows.end(); ++it) {
        if (it->path == vault_path) {
            if (note.empty()) sec->rows.erase(it);
            else it->note = note;
            sec->dirty = true;
            return;
        }
    }
    if (!note.empty()) {
        sec->rows.push_back(WsRow{ vault_path, true, note, false });
        sec->dirty = true;
        doc.has_markers = true;
    }
}

std::string ws_serialize(const WsStructureDoc &doc)
{
    std::string out;
    out += doc.prefix_outside;
    out += STRUCT_MARK_START;
    out += "\n";

    if (!doc.preamble.empty()) {
        out += doc.preamble;
        if (out.back() != '\n') out.push_back('\n');
    }

    for (const auto &sec : doc.sections) {
        /* Word-Smith safety invariant: NEVER emit an empty section header. */
        if (sec.rows.empty()) continue;

        out += "### ";
        out += sec.scope;
        out += "\n";

        if (!sec.dirty && !sec.raw_lines.empty()) {
            /* Preserve untouched sections verbatim! */
            for (const auto &rl : sec.raw_lines) {
                out += rl;
                out += "\n";
            }
            continue;
        }

        out += "\n";
        bool is_cols  = starts_with(sec.scope, "columns: ");
        bool is_val   = starts_with(sec.scope, "goals: ") ||
                        starts_with(sec.scope, "props: ") ||
                        starts_with(sec.scope, "colors: ") ||
                        starts_with(sec.scope, "targets: ") ||
                        starts_with(sec.scope, "deadlines: ");
        bool is_plain = is_cols || is_val || starts_with(sec.scope, "order: ");

        for (const auto &r : sec.rows) {
            if (is_cols) {
                if (!r.note.empty()) {
                    out += "- " + r.path + " " + EM_DASH_UTF8 + " " + r.note + "\n";
                } else {
                    out += "- " + r.path + "\n";
                }
            } else if (is_val) {
                if (r.note.empty()) continue;
                out += "- " + r.path + " " + EM_DASH_UTF8 + " " + r.note + "\n";
            } else if (is_plain || !r.is_checkbox) {
                out += "- " + r.path + "\n";
            } else {
                out += std::string("- [") + (r.on ? "x" : " ") + "] " + r.path + "\n";
            }
        }
        out += "\n";
    }

    out += STRUCT_MARK_END;
    out += "\n";
    out += doc.suffix_outside;
    return out;
}

bool ws_save_file_atomic(const WsStructureDoc &doc, const std::string &file_path)
{
    std::string data = ws_serialize(doc);
    return write_file_atomic(file_path, data);
}

/* ---- .pocketscribe/index.json ---- */

ProjectIndex index_load(const std::string &project_root)
{
    ProjectIndex idx;
    std::string content;
    if (!read_file_to_string(project_root + "/.pocketscribe/index.json", content)) {
        return idx;
    }

    JsonReader r{ content.data(), content.data() + content.size() };
    if (!r.consume('{')) return idx;
    if (r.consume('}')) return idx;

    while (true) {
        std::string rel_path;
        if (!r.parse_string(rel_path) || !r.consume(':') || !r.consume('{')) {
            idx.entries.clear();
            return idx;
        }
        IndexEntry e;
        if (!r.consume('}')) {
            while (true) {
                std::string k;
                if (!r.parse_string(k) || !r.consume(':')) {
                    idx.entries.clear();
                    return idx;
                }
                if (k == "mtime") {
                    if (!r.parse_int64(e.mtime)) { idx.entries.clear(); return idx; }
                } else if (k == "size") {
                    int64_t v = 0;
                    if (!r.parse_int64(v) || v < 0) { idx.entries.clear(); return idx; }
                    e.size = (uint64_t)v;
                } else if (k == "title") {
                    if (!r.parse_string(e.title)) { idx.entries.clear(); return idx; }
                } else if (k == "synopsis") {
                    if (!r.parse_string(e.synopsis)) { idx.entries.clear(); return idx; }
                } else if (k == "status") {
                    if (!r.parse_string(e.status)) { idx.entries.clear(); return idx; }
                } else if (k == "target") {
                    int64_t v = 0;
                    if (!r.parse_int64(v) || v < 0) { idx.entries.clear(); return idx; }
                    e.target = (uint32_t)v;
                } else if (k == "words") {
                    int64_t v = 0;
                    if (!r.parse_int64(v) || v < 0) { idx.entries.clear(); return idx; }
                    e.words = (uint32_t)v;
                } else if (k == "body_offset") {
                    int64_t v = 0;
                    if (!r.parse_int64(v) || v < 0) { idx.entries.clear(); return idx; }
                    e.body_offset = (uint32_t)v;
                } else {
                    if (!r.skip_value()) { idx.entries.clear(); return idx; }
                }
                if (r.consume(',')) continue;
                if (!r.consume('}')) { idx.entries.clear(); return idx; }
                break;
            }
        }
        idx.entries[rel_path] = std::move(e);
        if (r.consume(',')) continue;
        if (!r.consume('}')) { idx.entries.clear(); return idx; }
        break;
    }

    return idx;
}

bool index_save(const std::string &project_root, const ProjectIndex &idx)
{
    std::string dir = project_root + "/.pocketscribe";
    struct stat st;
    if (stat(dir.c_str(), &st) != 0) {
        if (mkdir(dir.c_str(), 0755) != 0) return false;
    }

    std::string out = "{\n";
    bool first = true;
    for (const auto &kv : idx.entries) {
        if (!first) out += ",\n";
        first = false;
        const auto &e = kv.second;
        out += "  \"" + json_escape(kv.first) + "\": {\n";
        out += "    \"mtime\": " + std::to_string(e.mtime) + ",\n";
        out += "    \"size\": " + std::to_string(e.size) + ",\n";
        out += "    \"title\": \"" + json_escape(e.title) + "\",\n";
        out += "    \"synopsis\": \"" + json_escape(e.synopsis) + "\",\n";
        out += "    \"status\": \"" + json_escape(e.status) + "\",\n";
        out += "    \"target\": " + std::to_string(e.target) + ",\n";
        out += "    \"words\": " + std::to_string(e.words) + ",\n";
        out += "    \"body_offset\": " + std::to_string(e.body_offset) + "\n";
        out += "  }";
    }
    out += "\n}\n";
    return write_file_atomic(dir + "/index.json", out);
}

IndexRefreshStats index_refresh(const std::string &project_root,
                                ProjectIndex &idx,
                                const WsStructureDoc *ws_doc,
                                const std::string &vault_prefix)
{
    IndexRefreshStats stats;
    std::vector<std::string> files;
    walk_md_files(project_root, "", files);
    std::sort(files.begin(), files.end());

    std::set<std::string> seen(files.begin(), files.end());
    for (auto it = idx.entries.begin(); it != idx.entries.end(); ) {
        if (seen.find(it->first) == seen.end()) {
            it = idx.entries.erase(it);
            stats.removed++;
        } else {
            ++it;
        }
    }

    stats.total_files = (uint32_t)files.size();
    for (const auto &rel : files) {
        std::string full = project_root + "/" + rel;
        struct stat st;
        if (stat(full.c_str(), &st) != 0) continue;

        auto it = idx.entries.find(rel);
        if (it != idx.entries.end() &&
            it->second.mtime == (int64_t)st.st_mtime &&
            it->second.size == (uint64_t)st.st_size) {
            /* Cache hit: still overlay any updated ws-structure.md target/flag
             * in memory without touching disk. */
            apply_ws_metadata(it->second, ws_doc,
                              make_vault_path(vault_prefix, rel), rel);
            stats.cached_hits++;
            continue;
        }

        IndexEntry entry;
        if (parse_file_into_entry(full, rel, st, ws_doc, vault_prefix, entry)) {
            idx.entries[rel] = std::move(entry);
            stats.reparsed++;
        }
    }

    return stats;
}

bool index_update_file(const std::string &project_root,
                       const std::string &rel_path,
                       ProjectIndex &idx,
                       const WsStructureDoc *ws_doc,
                       const std::string &vault_prefix)
{
    std::string full = project_root + "/" + rel_path;
    struct stat st;
    if (stat(full.c_str(), &st) != 0) {
        idx.entries.erase(rel_path);
        return false;
    }
    IndexEntry entry;
    if (!parse_file_into_entry(full, rel_path, st, ws_doc, vault_prefix, entry)) return false;
    idx.entries[rel_path] = std::move(entry);
    return true;
}

} /* namespace pocketscribe */
