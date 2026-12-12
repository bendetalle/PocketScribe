/* frontmatter.cpp -- Word-Smith-compatible YAML frontmatter parser & writer. */

#include "frontmatter.h"

#include <cctype>
#include <cstring>

namespace pocketscribe {

namespace {

static bool is_fence_line(const char *line, size_t len)
{
    if (len < 3 || line[0] != '-' || line[1] != '-' || line[2] != '-') return false;
    for (size_t i = 3; i < len; i++) {
        if (line[i] != ' ' && line[i] != '\t' && line[i] != '\r') return false;
    }
    return true;
}

/* Advance to next line; returns byte offset of start of next line (or len).
 * Sets *line_len excluding \r and \n. */
static size_t next_line(const char *data, size_t len, size_t pos,
                        size_t *line_len, bool *saw_crlf)
{
    size_t p = pos;
    while (p < len && data[p] != '\n') p++;
    size_t l = p - pos;
    if (l > 0 && data[pos + l - 1] == '\r') {
        l--;
        if (saw_crlf) *saw_crlf = true;
    }
    if (line_len) *line_len = l;
    return (p < len && data[p] == '\n') ? p + 1 : len;
}

static std::string trim_ws(const std::string &s)
{
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r')) a++;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r')) b--;
    return s.substr(a, b - a);
}

static std::string unquote_yaml_scalar(const std::string &raw)
{
    std::string s = trim_ws(raw);
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') {
        std::string out;
        out.reserve(s.size() - 2);
        for (size_t i = 1; i + 1 < s.size(); i++) {
            if (s[i] == '\\' && i + 2 < s.size()) {
                char c = s[++i];
                switch (c) {
                case 'n':  out.push_back('\n'); break;
                case 'r':  out.push_back('\r'); break;
                case 't':  out.push_back('\t'); break;
                case '"':  out.push_back('"');  break;
                case '\\': out.push_back('\\'); break;
                default:   out.push_back(c);    break;
                }
            } else {
                out.push_back(s[i]);
            }
        }
        return out;
    }
    if (s.size() >= 2 && s.front() == '\'' && s.back() == '\'') {
        std::string out;
        out.reserve(s.size() - 2);
        for (size_t i = 1; i + 1 < s.size(); i++) {
            if (s[i] == '\'' && i + 2 < s.size() && s[i + 1] == '\'') {
                out.push_back('\'');
                i++;
            } else {
                out.push_back(s[i]);
            }
        }
        return out;
    }
    return s;
}

static bool needs_yaml_quotes(const std::string &v)
{
    if (v.empty()) return true;
    if (v.front() == ' ' || v.front() == '\t' || v.back() == ' ' || v.back() == '\t')
        return true;
    const char c0 = v[0];
    if (c0 == '-' || c0 == '?' || c0 == ':' || c0 == ',' || c0 == '[' || c0 == ']' ||
        c0 == '{' || c0 == '}' || c0 == '#' || c0 == '&' || c0 == '*' || c0 == '!' ||
        c0 == '|' || c0 == '>' || c0 == '\'' || c0 == '"' || c0 == '%' || c0 == '@' ||
        c0 == '`') {
        return true;
    }
    for (size_t i = 0; i < v.size(); i++) {
        unsigned char c = (unsigned char)v[i];
        if (c < 0x20) return true;
        if (c == ':' && (i + 1 == v.size() || v[i + 1] == ' ' || v[i + 1] == '\t'))
            return true;
        if (c == '#' && i > 0 && (v[i - 1] == ' ' || v[i - 1] == '\t'))
            return true;
    }
    return false;
}

static std::string format_yaml_scalar(const std::string &v)
{
    if (!needs_yaml_quotes(v)) return v;
    std::string out;
    out.reserve(v.size() + 4);
    out.push_back('"');
    for (char c : v) {
        switch (c) {
        case '\\': out += "\\\\"; break;
        case '"':  out += "\\\""; break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:   out.push_back(c); break;
        }
    }
    out.push_back('"');
    return out;
}

/* Check if a top-level YAML key starts at line (column 0, non-space, non-#,
 * has ':' followed by EOL or space/tab). */
static bool parse_top_level_key(const std::string &line, std::string &key_out,
                                size_t *colon_pos_out)
{
    if (line.empty()) return false;
    if (line[0] == ' ' || line[0] == '\t' || line[0] == '#' || line[0] == '-') return false;
    size_t colon = line.find(':');
    if (colon == std::string::npos || colon == 0) return false;
    if (colon + 1 < line.size() && line[colon + 1] != ' ' && line[colon + 1] != '\t')
        return false;
    key_out = trim_ws(line.substr(0, colon));
    if (key_out.empty()) return false;
    if (colon_pos_out) *colon_pos_out = colon;
    return true;
}

} /* anonymous namespace */

size_t fm_find_body_offset(const char *data, size_t len)
{
    if (!data || len < 3) return 0;
    size_t l1 = 0;
    size_t pos = next_line(data, len, 0, &l1, nullptr);
    if (!is_fence_line(data, l1)) return 0;

    while (pos < len) {
        size_t ll = 0;
        size_t next = next_line(data, len, pos, &ll, nullptr);
        if (is_fence_line(data + pos, ll)) {
            return next;
        }
        pos = next;
    }
    /* Unclosed frontmatter fence: treat whole file as prose (no split). */
    return 0;
}

FrontmatterDoc fm_parse(const char *data, size_t len)
{
    FrontmatterDoc doc;
    if (!data || len < 3) return doc;

    size_t l1 = 0;
    bool crlf = false;
    size_t pos = next_line(data, len, 0, &l1, &crlf);
    if (!is_fence_line(data, l1)) return doc;

    size_t fm_start = pos;
    size_t fm_end = 0;
    size_t body_off = 0;
    bool closed = false;

    while (pos < len) {
        size_t ll = 0;
        size_t next = next_line(data, len, pos, &ll, &crlf);
        if (is_fence_line(data + pos, ll)) {
            fm_end = pos;
            body_off = next;
            closed = true;
            break;
        }
        pos = next;
    }

    if (!closed) return doc;

    doc.has_frontmatter = true;
    doc.body_offset = body_off;
    doc.use_crlf = crlf;

    /* Split lines inside [fm_start, fm_end) into top-level entries.
     * Indented continuation lines attach to the preceding key entry so
     * multiline scalars and YAML sequences round-trip verbatim. */
    size_t p = fm_start;
    while (p < fm_end) {
        size_t ll = 0;
        size_t next = next_line(data, fm_end, p, &ll, nullptr);
        std::string line(data + p, ll);
        std::string key;
        if (parse_top_level_key(line, key, nullptr)) {
            FmEntry e;
            e.key = key;
            e.raw_lines = line;
            e.is_kv = true;
            doc.entries.push_back(std::move(e));
        } else if (!doc.entries.empty() && doc.entries.back().is_kv &&
                   !line.empty() && (line[0] == ' ' || line[0] == '\t' || line[0] == '-')) {
            doc.entries.back().raw_lines.push_back('\n');
            doc.entries.back().raw_lines += line;
        } else {
            FmEntry e;
            e.raw_lines = line;
            e.is_kv = false;
            doc.entries.push_back(std::move(e));
        }
        p = next;
    }

    return doc;
}

bool fm_has(const FrontmatterDoc &doc, const std::string &key)
{
    for (const auto &e : doc.entries) {
        if (e.is_kv && e.key == key) return true;
    }
    return false;
}

bool fm_get(const FrontmatterDoc &doc, const std::string &key, std::string &out_value)
{
    for (const auto &e : doc.entries) {
        if (!e.is_kv || e.key != key) continue;
        size_t nl = e.raw_lines.find('\n');
        std::string first = (nl == std::string::npos) ? e.raw_lines : e.raw_lines.substr(0, nl);
        size_t colon = first.find(':');
        if (colon == std::string::npos) return false;
        std::string rest = trim_ws(first.substr(colon + 1));

        if (nl == std::string::npos) {
            out_value = unquote_yaml_scalar(rest);
            return true;
        }

        /* Multiline block scalar (| or >) or folded continuation. */
        bool literal = (!rest.empty() && rest[0] == '|');
        bool folded  = (!rest.empty() && rest[0] == '>');
        if (literal || folded) {
            std::string body;
            size_t pos = nl + 1;
            size_t indent = std::string::npos;
            bool first_line = true;
            while (pos <= e.raw_lines.size()) {
                size_t end = e.raw_lines.find('\n', pos);
                if (end == std::string::npos) end = e.raw_lines.size();
                std::string sub = e.raw_lines.substr(pos, end - pos);
                if (indent == std::string::npos) {
                    size_t sp = 0;
                    while (sp < sub.size() && (sub[sp] == ' ' || sub[sp] == '\t')) sp++;
                    if (sp < sub.size()) indent = sp;
                }
                std::string stripped = (indent != std::string::npos && sub.size() >= indent)
                                       ? sub.substr(indent) : trim_ws(sub);
                if (!first_line) body.push_back(literal ? '\n' : ' ');
                body += stripped;
                first_line = false;
                if (end == e.raw_lines.size()) break;
                pos = end + 1;
            }
            out_value = trim_ws(body);
            return true;
        }

        out_value = unquote_yaml_scalar(rest);
        return true;
    }
    return false;
}

std::vector<std::string> fm_get_list(const FrontmatterDoc &doc, const std::string &key)
{
    std::vector<std::string> out;
    for (const auto &e : doc.entries) {
        if (!e.is_kv || e.key != key) continue;
        size_t nl = e.raw_lines.find('\n');
        std::string first = (nl == std::string::npos) ? e.raw_lines : e.raw_lines.substr(0, nl);
        size_t colon = first.find(':');
        if (colon == std::string::npos) return out;
        std::string rest = trim_ws(first.substr(colon + 1));

        /* Inline flow sequence: [a, b, c] */
        if (rest.size() >= 2 && rest.front() == '[' && rest.back() == ']') {
            std::string inner = rest.substr(1, rest.size() - 2);
            size_t pos = 0;
            while (pos < inner.size()) {
                size_t comma = inner.find(',', pos);
                if (comma == std::string::npos) comma = inner.size();
                std::string item = unquote_yaml_scalar(inner.substr(pos, comma - pos));
                if (!item.empty()) out.push_back(item);
                pos = comma + 1;
            }
            return out;
        }

        /* Block sequence lines: "  - item" */
        if (nl != std::string::npos) {
            size_t pos = nl + 1;
            while (pos <= e.raw_lines.size()) {
                size_t end = e.raw_lines.find('\n', pos);
                if (end == std::string::npos) end = e.raw_lines.size();
                std::string sub = trim_ws(e.raw_lines.substr(pos, end - pos));
                if (sub.size() >= 2 && sub[0] == '-' && (sub[1] == ' ' || sub[1] == '\t')) {
                    std::string item = unquote_yaml_scalar(sub.substr(2));
                    if (!item.empty()) out.push_back(item);
                }
                if (end == e.raw_lines.size()) break;
                pos = end + 1;
            }
            return out;
        }

        /* Single scalar value treated as 1-element list */
        if (!rest.empty()) {
            out.push_back(unquote_yaml_scalar(rest));
        }
        return out;
    }
    return out;
}

bool fm_delete(FrontmatterDoc &doc, const std::string &key)
{
    for (auto it = doc.entries.begin(); it != doc.entries.end(); ++it) {
        if (it->is_kv && it->key == key) {
            doc.entries.erase(it);
            return true;
        }
    }
    return false;
}

void fm_set(FrontmatterDoc &doc, const std::string &key, const std::string &value)
{
    if (key.empty()) return;
    if (value.empty()) {
        fm_delete(doc, key);
        return;
    }
    std::string formatted = key + ": " + format_yaml_scalar(value);
    for (auto &e : doc.entries) {
        if (e.is_kv && e.key == key) {
            e.raw_lines = formatted;
            doc.has_frontmatter = true;
            return;
        }
    }
    FmEntry e;
    e.key = key;
    e.raw_lines = formatted;
    e.is_kv = true;
    doc.entries.push_back(std::move(e));
    doc.has_frontmatter = true;
}

std::string fm_serialize(const FrontmatterDoc &doc)
{
    if (doc.entries.empty()) return "";
    const char *eol = doc.use_crlf ? "\r\n" : "\n";
    std::string out;
    out += "---";
    out += eol;
    for (const auto &e : doc.entries) {
        if (doc.use_crlf) {
            for (char c : e.raw_lines) {
                if (c == '\n') out += "\r\n";
                else out.push_back(c);
            }
        } else {
            out += e.raw_lines;
        }
        out += eol;
    }
    /* Strict --- closing fence (NEVER ... — see BL-002). */
    out += "---";
    out += eol;
    return out;
}

std::string fm_write_document(const FrontmatterDoc &doc, const char *orig_data, size_t orig_len)
{
    std::string header = fm_serialize(doc);
    size_t body_off = fm_find_body_offset(orig_data, orig_len);
    std::string out;
    out.reserve(header.size() + (orig_len > body_off ? orig_len - body_off : 0));
    out += header;
    if (orig_data && body_off < orig_len) {
        out.append(orig_data + body_off, orig_len - body_off);
    }
    return out;
}

uint32_t fm_count_prose_words(const char *data, size_t len)
{
    if (!data || len == 0) return 0;
    size_t pos = fm_find_body_offset(data, len);
    bool in_fence = false;
    char fence_char = 0;
    bool in_math = false;
    uint32_t words = 0;

    while (pos < len) {
        size_t ll = 0;
        size_t next = next_line(data, len, pos, &ll, nullptr);
        const char *line = data + pos;

        /* Skip leading up to 3 spaces for fence / math checks. */
        size_t sp = 0;
        while (sp < ll && sp < 3 && line[sp] == ' ') sp++;

        /* Fenced code blocks (``` or ~~~) */
        if (sp + 3 <= ll &&
            ((line[sp] == '`' && line[sp + 1] == '`' && line[sp + 2] == '`') ||
             (line[sp] == '~' && line[sp + 1] == '~' && line[sp + 2] == '~'))) {
            char ch = line[sp];
            if (!in_fence) {
                in_fence = true;
                fence_char = ch;
                pos = next;
                continue;
            } else if (ch == fence_char) {
                in_fence = false;
                pos = next;
                continue;
            }
        }
        if (in_fence) {
            pos = next;
            continue;
        }

        /* $$ math blocks */
        if (sp + 2 <= ll && line[sp] == '$' && line[sp + 1] == '$') {
            /* Check if single-line $$...$$ */
            bool has_closing_same_line = false;
            for (size_t i = sp + 2; i + 1 < ll; i++) {
                if (line[i] == '$' && line[i + 1] == '$') {
                    has_closing_same_line = true;
                    break;
                }
            }
            if (!in_math && !has_closing_same_line) {
                in_math = true;
            } else if (in_math) {
                in_math = false;
            }
            pos = next;
            continue;
        }
        if (in_math) {
            pos = next;
            continue;
        }

        /* Count words on this prose line (whitespace-delimited tokens containing
         * at least one alphanumeric or UTF-8 non-ASCII byte). */
        bool in_word = false;
        bool has_word_char = false;
        for (size_t i = 0; i < ll; i++) {
            unsigned char c = (unsigned char)line[i];
            if (c == ' ' || c == '\t' || c == '\r') {
                if (in_word && has_word_char) words++;
                in_word = false;
                has_word_char = false;
            } else {
                in_word = true;
                if (std::isalnum(c) || c >= 0x80) has_word_char = true;
            }
        }
        if (in_word && has_word_char) words++;

        pos = next;
    }

    return words;
}

} /* namespace pocketscribe */
