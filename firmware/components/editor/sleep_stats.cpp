#include "sleep_stats.h"
#include "project_config.h"
#include "ws_structure.h"
#include "ps_motif_data.h"
#include "ps_sleep_font.h"

#if !defined(POCKETSCRIBE_HOST_TEST)
#include "editor_ui.h"
#include "projects.h"
#include "sd_card.h"
#endif

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace pocketscribe {

static const char *HISTORY_MARK_START = "<!-- wordsmith:history:start -->";
static const char *HISTORY_MARK_END   = "<!-- wordsmith:history:end -->";

static std::string trim_copy(const std::string &s)
{
    size_t a = 0;
    while (a < s.size() && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    size_t b = s.size();
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) b--;
    return s.substr(a, b - a);
}

static bool is_reg_file(const std::string &p)
{
    struct stat st;
    return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

static bool read_file_str(const std::string &p, std::string &out)
{
    FILE *f = fopen(p.c_str(), "rb");
    if (!f) return false;
    out.clear();
    char buf[4096];
    size_t n = 0;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        out.append(buf, n);
    }
    fclose(f);
    return true;
}

static bool write_file_atomic(const std::string &path, const std::string &data)
{
    std::string tmp = path + ".tmp";
    FILE *f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    size_t wr = fwrite(data.data(), 1, data.size(), f);
    if (fflush(f) != 0 || wr != data.size()) {
        fclose(f);
        unlink(tmp.c_str());
        return false;
    }
    fclose(f);
    /* FATFS rename fails if target already exists; unlink first. */
    unlink(path.c_str());
    if (rename(tmp.c_str(), path.c_str()) != 0) {
        unlink(tmp.c_str());
        return false;
    }
    return true;
}

static bool ensure_dir_exists(const std::string &dir)
{
    struct stat st;
    if (stat(dir.c_str(), &st) == 0) return S_ISDIR(st.st_mode);
    return mkdir(dir.c_str(), 0755) == 0;
}

static bool parse_ymd(const std::string &s, int *y, int *m, int *d)
{
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (size_t i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (s[i] < '0' || s[i] > '9') return false;
    }
    int yy = std::atoi(s.substr(0, 4).c_str());
    int mm = std::atoi(s.substr(5, 2).c_str());
    int dd = std::atoi(s.substr(8, 2).c_str());
    if (yy < 1970 || mm < 1 || mm > 12 || dd < 1 || dd > 31) return false;
    if (y) *y = yy;
    if (m) *m = mm;
    if (d) *d = dd;
    return true;
}

/* Howard Hinnant civil-from-days / days-from-civil (timezone-free). */
static int64_t days_from_civil(int y, int m, int d)
{
    y -= (m <= 2);
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2u) / 5u + (unsigned)d - 1u;
    unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return (int64_t)era * 146097 + (int64_t)doe - 719468;
}

static std::string civil_from_days(int64_t z)
{
    z += 719468;
    int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097);
    unsigned yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;
    int y = (int)yoe + (int)era * 400;
    unsigned doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    unsigned mp = (5u * doy + 2u) / 153u;
    unsigned d = doy - (153u * mp + 2u) / 5u + 1u;
    unsigned m = mp + (mp < 10u ? 3u : -9u);
    y += (m <= 2u);
    char buf[32];
    snprintf(buf, sizeof(buf), "%04d-%02u-%02u", y, m, d);
    return std::string(buf);
}

static std::string shift_ymd(const std::string &ymd, int delta_days)
{
    int y = 0, m = 0, d = 0;
    if (!parse_ymd(ymd, &y, &m, &d)) return "";
    return civil_from_days(days_from_civil(y, m, d) + delta_days);
}

struct WsHistoryDay {
    uint64_t added   = 0;
    uint64_t deleted = 0;
    int64_t  net     = 0;
    bool is_active() const { return (added + deleted) > 0; }
};

struct WsHistoryDoc {
    bool        has_markers = false;
    std::string prefix_outside;
    std::string suffix_outside;
    std::map<std::string, WsHistoryDay> days; /* YYYY-MM-DD -> tally */
    std::string by_note_block;                /* verbatim "### By note\n..." */
};

static bool parse_i64_strict(const std::string &s, int64_t *out)
{
    std::string t = trim_copy(s);
    if (t.empty()) return false;
    char *endp = nullptr;
    long long v = std::strtoll(t.c_str(), &endp, 10);
    if (!endp || *endp != '\0') return false;
    *out = (int64_t)v;
    return true;
}

/* Parse a Markdown pipe row "| c0 | c1 | c2 | c3 |" into cells. */
static std::vector<std::string> split_pipe_row(const std::string &line)
{
    std::vector<std::string> cells;
    std::string t = trim_copy(line);
    if (t.size() < 2 || t.front() != '|' || t.back() != '|') return cells;
    size_t pos = 1;
    while (pos < t.size() - 1) {
        size_t bar = pos;
        while (bar < t.size() - 1) {
            if (t[bar] == '|' && (bar == 0 || t[bar - 1] != '\\')) break;
            bar++;
        }
        cells.push_back(trim_copy(t.substr(pos, bar - pos)));
        pos = bar + 1;
    }
    return cells;
}

static WsHistoryDoc parse_ws_history(const std::string &src)
{
    WsHistoryDoc doc;
    size_t i = src.find(HISTORY_MARK_START);
    size_t j = src.find(HISTORY_MARK_END);
    std::string body;
    if (i != std::string::npos && j != std::string::npos && j > i) {
        doc.has_markers = true;
        doc.prefix_outside = src.substr(0, i);
        size_t inner_start = i + std::strlen(HISTORY_MARK_START);
        if (inner_start < j && src[inner_start] == '\r') inner_start++;
        if (inner_start < j && src[inner_start] == '\n') inner_start++;
        size_t after_end = j + std::strlen(HISTORY_MARK_END);
        if (after_end < src.size() && src[after_end] == '\r') after_end++;
        if (after_end < src.size() && src[after_end] == '\n') after_end++;
        doc.suffix_outside = src.substr(after_end);
        body = src.substr(inner_start, j - inner_start);
    } else {
        body = src;
    }

    size_t by_note_pos = body.find("### By note");
    std::string days_part = (by_note_pos != std::string::npos)
                                ? body.substr(0, by_note_pos)
                                : body;
    if (by_note_pos != std::string::npos) {
        doc.by_note_block = trim_copy(body.substr(by_note_pos));
    }

    std::istringstream iss(days_part);
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::vector<std::string> cols = split_pipe_row(line);
        /* Daily rows have 4 columns (or 6 in legacy 1.26-1.28); By-note rows have 5. */
        if (cols.size() != 4 && cols.size() != 6) continue;
        int y = 0, m = 0, d = 0;
        if (!parse_ymd(cols[0], &y, &m, &d)) continue;
        int64_t a = 0, r = 0, n = 0;
        if (!parse_i64_strict(cols[1], &a) ||
            !parse_i64_strict(cols[2], &r) ||
            !parse_i64_strict(cols[3], &n)) {
            continue;
        }
        WsHistoryDay day;
        day.added   = (a > 0) ? (uint64_t)a : 0;
        day.deleted = (r > 0) ? (uint64_t)r : 0;
        day.net     = n;
        doc.days[cols[0]] = day;
    }
    return doc;
}

static std::string serialize_ws_history(const WsHistoryDoc &doc)
{
    std::string body;
    body += "This file IS your writing history \xE2\x80\x94 Word-Smith reads it back from here,\n";
    body += "so keep it if you keep anything. Move it or rename it freely; the plugin\n";
    body += "finds it by the markers below, anywhere in the vault. Counts only, never\n";
    body += "your text. Everything between the markers is rewritten; write what you\n";
    body += "like outside them.\n\n";

    /* Group by year descending, rows descending within year. */
    std::map<std::string, std::vector<std::string>, std::greater<std::string>> by_year;
    for (auto it = doc.days.rbegin(); it != doc.days.rend(); ++it) {
        by_year[it->first.substr(0, 4)].push_back(it->first);
    }
    for (const auto &ykv : by_year) {
        int64_t net_sum = 0;
        for (const auto &k : ykv.second) {
            const WsHistoryDay &d = doc.days.at(k);
            net_sum += (int64_t)d.added - (int64_t)d.deleted;
        }
        std::string net_str = (net_sum > 0 ? "+" : (net_sum < 0 ? "-" : "")) +
                              sleep_stats_format_number((uint64_t)(net_sum < 0 ? -net_sum : net_sum));
        body += "### " + ykv.first + " \xE2\x80\x94 " +
                std::to_string(ykv.second.size()) +
                (ykv.second.size() == 1 ? " day, " : " days, ") +
                net_str + " net\n\n";
        body += "| Date | Added | Deleted | Net |\n";
        body += "| --- | ---: | ---: | ---: |\n";
        for (const auto &k : ykv.second) {
            const WsHistoryDay &d = doc.days.at(k);
            body += "| " + k + " | " + std::to_string(d.added) + " | " +
                    std::to_string(d.deleted) + " | " + std::to_string(d.net) + " |\n";
        }
        body += "\n";
    }
    if (!doc.by_note_block.empty()) {
        body += doc.by_note_block + "\n";
    }
    while (!body.empty() && body.back() == '\n') body.pop_back();

    std::string block = std::string(HISTORY_MARK_START) + "\n" + body + "\n" + HISTORY_MARK_END;
    if (doc.has_markers) {
        return doc.prefix_outside + block + "\n" + doc.suffix_outside;
    }
    return block + "\n";
}

static bool load_sleep_baseline(const std::string &project_root, uint64_t *out_words)
{
    std::string s;
    if (!read_file_str(project_root + "/.pocketscribe/sleep_state.json", s)) return false;
    size_t k = s.find("\"last_words\"");
    if (k == std::string::npos) return false;
    size_t colon = s.find(':', k);
    if (colon == std::string::npos) return false;
    size_t pos = colon + 1;
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t')) pos++;
    if (pos >= s.size() || s[pos] < '0' || s[pos] > '9') return false;
    *out_words = (uint64_t)std::strtoull(s.c_str() + pos, nullptr, 10);
    return true;
}

static std::string format_signed_words(int64_t delta)
{
    if (delta > 0) return "+" + sleep_stats_format_number((uint64_t)delta);
    if (delta < 0) return "-" + sleep_stats_format_number((uint64_t)(-delta));
    return "0";
}

static std::string to_lower_ascii(const std::string &s)
{
    std::string out = s;
    for (char &c : out) {
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    }
    return out;
}

static std::string stem_from_rel_path(const std::string &rel)
{
    if (rel.empty()) return "";
    size_t slash = rel.find_last_of('/');
    std::string base = (slash == std::string::npos) ? rel : rel.substr(slash + 1);
    if (base.size() > 3 && base.compare(base.size() - 3, 3, ".md") == 0) {
        base.resize(base.size() - 3);
    }
    return base;
}

std::string sleep_stats_format_number(uint64_t value)
{
    std::string raw = std::to_string(value);
    if (raw.size() <= 3) return raw;
    std::string out;
    out.reserve(raw.size() + raw.size() / 3);
    size_t rem = raw.size() % 3;
    for (size_t i = 0; i < raw.size(); ++i) {
        if (i > 0 && (i % 3) == rem) out.push_back(',');
        out.push_back(raw[i]);
    }
    return out;
}

std::string sleep_stats_find_history_file(const std::string &project_root,
                                          bool *out_exists)
{
    if (out_exists) *out_exists = false;
    if (project_root.empty()) return "";

    std::string p1 = project_root + "/ws-history.md";
    if (is_reg_file(p1)) {
        if (out_exists) *out_exists = true;
        return p1;
    }

    std::string p2 = project_root + "/Word-Smith/ws-history.md";
    if (is_reg_file(p2)) {
        if (out_exists) *out_exists = true;
        return p2;
    }

    size_t sl = project_root.find_last_of('/');
    std::string parent = (sl != std::string::npos && sl > 0)
                             ? project_root.substr(0, sl)
                             : std::string();
    if (!parent.empty()) {
        std::string p3 = parent + "/Word-Smith/ws-history.md";
        if (is_reg_file(p3)) {
            if (out_exists) *out_exists = true;
            return p3;
        }
    }
    return p1;
}

bool sleep_stats_reset_baseline(const std::string &project_root, uint64_t words)
{
    if (project_root.empty()) return false;
    struct stat st;
    if (stat(project_root.c_str(), &st) != 0 || !S_ISDIR(st.st_mode)) return false;
    std::string ps_dir = project_root + "/.pocketscribe";
    if (!ensure_dir_exists(ps_dir)) return false;
    char buf[64];
    snprintf(buf, sizeof(buf), "{\n  \"last_words\": %llu\n}\n",
             (unsigned long long)words);
    return write_file_atomic(ps_dir + "/sleep_state.json", buf);
}

SleepStatsData sleep_stats_collect(const std::string &project_root,
                                   const std::string &project_name,
                                   const std::string &last_rel_file,
                                   int battery_pct,
                                   const std::string &today_ymd)
{
    SleepStatsData data;
    data.battery_pct = (battery_pct >= 0 && battery_pct <= 100) ? battery_pct : -1;

    if (project_root.empty()) {
        data.project_label = project_name;
        return data;
    }

    ProjectConfig cfg = project_config_load(project_root);
    data.project_label = !cfg.label.empty() ? cfg.label : project_name;

    ProjectIndex idx = index_load(project_root);
    for (const auto &kv : idx.entries) {
        const IndexEntry &e = kv.second;
        data.scene_count++;
        data.project_words += e.words;
        data.project_target += e.target;

        std::string st = to_lower_ascii(e.status);
        if (st == "draft") {
            data.draft_count++;
        } else if (st == "revise" || st == "revision") {
            data.revise_count++;
        } else if (st == "done" || st == "complete" || st == "final") {
            data.done_count++;
        }
    }

    /* If no per-scene targets were set, check ws-structure.md for a folder target. */
    if (data.project_target == 0) {
        bool ws_exists = false;
        std::string ws_path = ws_find_structure_file(project_root, nullptr, &ws_exists);
        WsStructureDoc ws = ws_exists ? ws_load_file(ws_path) : WsStructureDoc{};
        if (!ws.sections.empty()) {
            uint32_t ft = 0;
            if (!cfg.manuscript_folder.empty()) {
                ft = ws_get_folder_target(ws, cfg.manuscript_folder);
                if (ft == 0 && !project_name.empty()) {
                    ft = ws_get_folder_target(ws, project_name + "/" + cfg.manuscript_folder);
                }
            }
            if (ft == 0 && !project_name.empty()) {
                ft = ws_get_folder_target(ws, project_name);
            }
            if (ft > 0) {
                data.project_target = ft;
            }
        }
    }

    if (!last_rel_file.empty()) {
        auto it = idx.entries.find(last_rel_file);
        if (it != idx.entries.end()) {
            data.active_scene = !it->second.title.empty()
                                    ? it->second.title
                                    : stem_from_rel_path(last_rel_file);
            data.active_scene_words  = it->second.words;
            data.active_scene_target = it->second.target;
        } else {
            data.active_scene = stem_from_rel_path(last_rel_file);
        }
    }

    uint64_t prev_words = 0;
    if (load_sleep_baseline(project_root, &prev_words)) {
        data.has_session_delta = true;
        data.session_delta = (int64_t)data.project_words - (int64_t)prev_words;
    }

    bool hist_exists = false;
    std::string hist_path = sleep_stats_find_history_file(project_root, &hist_exists);
    if (hist_exists) {
        std::string hist_raw;
        if (read_file_str(hist_path, hist_raw)) {
            WsHistoryDoc hdoc = parse_ws_history(hist_raw);
            data.has_history = true;
            std::string latest_active;
            for (const auto &kv : hdoc.days) {
                if (kv.second.is_active()) {
                    data.total_active_days++;
                    latest_active = kv.first;
                }
            }
            data.last_history_date = latest_active;

            int ty = 0, tm = 0, td = 0;
            bool valid_today = parse_ymd(today_ymd, &ty, &tm, &td) && ty >= 2020;
            if (valid_today) {
                auto it = hdoc.days.find(today_ymd);
                if (it != hdoc.days.end()) {
                    data.has_today   = true;
                    data.today_added = it->second.added;
                    data.today_net   = it->second.net;
                }
                std::string cursor = today_ymd;
                auto cit = hdoc.days.find(cursor);
                if (cit == hdoc.days.end() || !cit->second.is_active()) {
                    cursor = shift_ymd(cursor, -1);
                }
                while (!cursor.empty()) {
                    auto it2 = hdoc.days.find(cursor);
                    if (it2 == hdoc.days.end() || !it2->second.is_active()) break;
                    data.streak_days++;
                    cursor = shift_ymd(cursor, -1);
                }
            } else if (!latest_active.empty()) {
                std::string cursor = latest_active;
                while (!cursor.empty()) {
                    auto it2 = hdoc.days.find(cursor);
                    if (it2 == hdoc.days.end() || !it2->second.is_active()) break;
                    data.streak_days++;
                    cursor = shift_ymd(cursor, -1);
                }
            }
        }
    }

    return data;
}

SleepStatsData sleep_stats_commit_session(const std::string &project_root,
                                          const std::string &project_name,
                                          const std::string &last_rel_file,
                                          int battery_pct,
                                          const std::string &today_ymd)
{
    if (project_root.empty()) {
        return sleep_stats_collect(project_root, project_name, last_rel_file,
                                   battery_pct, today_ymd);
    }

    /* Refresh active scene in index.json so newly saved prose counts immediately. */
    if (!last_rel_file.empty()) {
        bool vault_wide = false;
        bool ws_exists = false;
        std::string ws_path = ws_find_structure_file(project_root, &vault_wide, &ws_exists);
        WsStructureDoc ws = ws_exists ? ws_load_file(ws_path) : WsStructureDoc{};
        ProjectIndex idx = index_load(project_root);
        if (index_update_file(project_root, last_rel_file, idx,
                              ws_exists ? &ws : nullptr,
                              vault_wide ? project_name : "")) {
            index_save(project_root, idx);
        }
    }

    SleepStatsData before = sleep_stats_collect(project_root, project_name,
                                                last_rel_file, battery_pct, today_ymd);
    int64_t delta = before.has_session_delta ? before.session_delta : 0;
    sleep_stats_reset_baseline(project_root, before.project_words);

    int ty = 0, tm = 0, td = 0;
    bool valid_today = parse_ymd(today_ymd, &ty, &tm, &td) && ty >= 2020;
    bool hist_exists = false;
    std::string hist_path = sleep_stats_find_history_file(project_root, &hist_exists);
    if (delta != 0 && valid_today && hist_exists) {
        std::string hist_raw;
        if (read_file_str(hist_path, hist_raw)) {
            WsHistoryDoc hdoc = parse_ws_history(hist_raw);
            WsHistoryDay &day = hdoc.days[today_ymd];
            if (delta > 0) {
                day.added += (uint64_t)delta;
            } else {
                day.deleted += (uint64_t)(-delta);
            }
            day.net = (int64_t)day.added - (int64_t)day.deleted;
            write_file_atomic(hist_path, serialize_ws_history(hdoc));
        }
    }

    SleepStatsData after = sleep_stats_collect(project_root, project_name,
                                               last_rel_file, battery_pct, today_ymd);
    after.session_delta = delta;
    after.has_session_delta = before.has_session_delta;
    return after;
}

/* ---- Minimalist 1-bit drawing primitives ---- */

bool sleep_stats_map_pixel(int lx, int ly, int phys_w, int phys_h,
                           int rotate_deg, uint16_t *out_px, uint16_t *out_py)
{
    if (phys_w <= 0 || phys_h <= 0 || !out_px || !out_py) return false;
    int px = 0;
    int py = 0;
    switch (rotate_deg) {
    case 90:
        px = phys_w - 1 - ly;
        py = lx;
        break;
    case 180:
        px = phys_w - 1 - lx;
        py = phys_h - 1 - ly;
        break;
    case 270:
        px = ly;
        py = phys_h - 1 - lx;
        break;
    case 0:
    default:
        px = lx;
        py = ly;
        break;
    }
    if (px < 0 || py < 0 || px >= phys_w || py >= phys_h) return false;
    *out_px = (uint16_t)px;
    *out_py = (uint16_t)py;
    return true;
}

struct Canvas {
    int               w;          /* logical canvas width (swapped for 90/270) */
    int               h;          /* logical canvas height (swapped for 90/270) */
    int               phys_w;     /* unrotated physical logical width */
    int               phys_h;     /* unrotated physical logical height */
    int               rotate_deg; /* 0, 90, 180, or 270 */
    SleepStatsPixelFn px;
    void             *ctx;

    void plot(int x, int y, uint8_t color) const
    {
        if (x < 0 || y < 0 || x >= w || y >= h || !px) return;
        uint16_t mapped_x = 0, mapped_y = 0;
        if (sleep_stats_map_pixel(x, y, phys_w, phys_h, rotate_deg,
                                  &mapped_x, &mapped_y)) {
            px(mapped_x, mapped_y, color, ctx);
        }
    }

    void fill_rect(int x, int y, int rw, int rh, uint8_t color) const
    {
        if (rw <= 0 || rh <= 0) return;
        int x0 = std::max(0, x);
        int y0 = std::max(0, y);
        int x1 = std::min(w, x + rw);
        int y1 = std::min(h, y + rh);
        for (int yy = y0; yy < y1; ++yy) {
            for (int xx = x0; xx < x1; ++xx) {
                plot(xx, yy, color);
            }
        }
    }

    void draw_hline(int x, int y, int len, int thickness, uint8_t color) const
    {
        fill_rect(x, y, len, thickness, color);
    }

    void draw_rect_outline(int x, int y, int rw, int rh, uint8_t color) const
    {
        if (rw <= 0 || rh <= 0) return;
        fill_rect(x, y, rw, 1, color);
        fill_rect(x, y + rh - 1, rw, 1, color);
        fill_rect(x, y, 1, rh, color);
        fill_rect(x + rw - 1, y, 1, rh, color);
    }

    static const PsSleepGlyph &glyph_for(const PsSleepFont &font, char ch)
    {
        unsigned char u = (unsigned char)ch;
        if (u < 0x20 || u > 0x7E) u = '?';
        return font.glyphs[u - 0x20];
    }

    int text_width(const std::string &text, const PsSleepFont &font) const
    {
        int w_acc = 0;
        for (size_t i = 0; i < text.size(); ++i) {
            w_acc += glyph_for(font, text[i]).adv;
        }
        return w_acc;
    }

    void draw_text(int x, int y, const std::string &text, const PsSleepFont &font) const
    {
        int pen_x = x;
        int base_y = y + (int)font.line_height - (int)font.base_line;
        for (size_t i = 0; i < text.size(); ++i) {
            const PsSleepGlyph &g = glyph_for(font, text[i]);
            int gx0 = pen_x + (int)g.ofs_x;
            int gy0 = base_y - (int)g.h - (int)g.ofs_y;
            int stride = ((int)g.w + 7) / 8;
            const uint8_t *bits = font.bitmap + g.offset;
            for (int row = 0; row < (int)g.h; ++row) {
                for (int bx = 0; bx < stride; ++bx) {
                    uint8_t byte = bits[row * stride + bx];
                    if (byte == 0) continue;
                    for (int bit = 0; bit < 8; ++bit) {
                        int col = bx * 8 + bit;
                        if (col < (int)g.w && (byte & (1u << (7 - bit)))) {
                            plot(gx0 + col, gy0 + row, 0x00);
                        }
                    }
                }
            }
            pen_x += (int)g.adv;
        }
    }

    void draw_text_centered(int center_x, int y, const std::string &text,
                            const PsSleepFont &font, int max_width) const
    {
        std::string clipped = text;
        if (max_width > 0 && text_width(clipped, font) > max_width) {
            while (clipped.size() > 1 && text_width(clipped + "...", font) > max_width) {
                clipped.pop_back();
            }
            if (text_width(clipped + "...", font) <= max_width) {
                clipped += "...";
            }
        }
        int tw = text_width(clipped, font);
        int x = center_x - tw / 2;
        if (x < 0) x = 0;
        draw_text(x, y, clipped, font);
    }
};

void sleep_stats_render(const SleepStatsData &stats,
                        int phys_w, int phys_h,
                        SleepStatsClearFn clear_fn,
                        SleepStatsPixelFn pixel_fn,
                        void *ctx,
                        int rotate_deg)
{
    if (clear_fn) {
        clear_fn(0xFF, ctx); /* pure white background for zero-power E-Ink longevity */
    }
    if (phys_w <= 0 || phys_h <= 0 || !pixel_fn) return;

    int rot = rotate_deg % 360;
    if (rot < 0) rot += 360;
    if (rot != 90 && rot != 180 && rot != 270) rot = 0;

    const int width  = (rot == 90 || rot == 270) ? phys_h : phys_w;
    const int height = (rot == 90 || rot == 270) ? phys_w : phys_h;

    Canvas c{width, height, phys_w, phys_h, rot, pixel_fn, ctx};
    const bool portrait = (height > width);
    const int margin_x  = portrait ? std::max(28, width / 12) : std::max(48, width / 10);
    const int content_w = std::max(120, width - 2 * margin_x);
    const int cx        = width / 2;

    /* Vertical rhythm adapts cleanly to 800x480 landscape and 480x800 portrait. */
    int y = portrait ? (height / 14) : 16;

    /* 1. Large 1-bit motif + Montserrat PocketScribe wordmark + crisp 2px rule */
    auto blit_1bit = [&](int x0, int y0, int h, int stride, const uint8_t *bits) {
        for (int row = 0; row < h; ++row) {
            for (int bx = 0; bx < stride; ++bx) {
                uint8_t byte = bits[row * stride + bx];
                if (byte == 0) continue;
                for (int bit = 0; bit < 8; ++bit) {
                    if (byte & (1u << (7 - bit))) {
                        c.plot(x0 + bx * 8 + bit, y0 + row, 0x00);
                    }
                }
            }
        }
    };
    blit_1bit(cx - PS_MOTIF_W / 2, y, PS_MOTIF_H, PS_MOTIF_STRIDE, kPsMotifBits);
    y += PS_MOTIF_H + (portrait ? 10 : 6);
    blit_1bit(cx - PS_WORDMARK_W / 2, y, PS_WORDMARK_H, PS_WORDMARK_STRIDE, kPsWordmarkBits);
    y += PS_WORDMARK_H + (portrait ? 10 : 8);
    c.draw_hline(margin_x, y, content_w, 2, 0x00);
    y += portrait ? 32 : 10;

    /* 2. Active Project Title (or clean fallback when no project is active) */
    std::string proj_title = !stats.project_label.empty()
                                 ? stats.project_label
                                 : "Ready to Draft";
    c.draw_text_centered(cx, y, proj_title, kPsSleepFont22, content_w);
    y += kPsSleepFont22.line_height + (portrait ? 24 : 8);

    /* 3. Hero Word Count */
    if (stats.scene_count > 0 || stats.project_words > 0) {
        std::string hero = sleep_stats_format_number(stats.project_words);
        if (stats.project_target > 0) {
            hero += " / " + sleep_stats_format_number(stats.project_target);
        }
        hero += " words";
        const PsSleepFont &hero_font = (c.text_width(hero, kPsSleepFont32) <= content_w)
                                           ? kPsSleepFont32
                                           : kPsSleepFont22;
        c.draw_text_centered(cx, y, hero, hero_font, content_w);
        y += hero_font.line_height + (portrait ? 22 : 8);

        /* 4. Minimalist Progress Bar (when target > 0) */
        if (stats.project_target > 0) {
            int bar_w = std::min(content_w, portrait ? 340 : 480);
            int bar_h = 12;
            int bar_x = cx - bar_w / 2;
            c.draw_rect_outline(bar_x, y, bar_w, bar_h, 0x00);

            uint64_t pct = (stats.project_words * 100u) / stats.project_target;
            if (pct > 100u) pct = 100u;
            int inner_w = bar_w - 4;
            int fill_w = (int)((pct * (uint64_t)inner_w) / 100u);
            if (fill_w > 0) {
                c.fill_rect(bar_x + 2, y + 2, fill_w, bar_h - 4, 0x00);
            }
            y += bar_h + (portrait ? 10 : 6);

            char pct_buf[32];
            snprintf(pct_buf, sizeof(pct_buf), "%u%% of goal", (unsigned)pct);
            c.draw_text_centered(cx, y, pct_buf, kPsSleepFont16, content_w);
            y += kPsSleepFont16.line_height + (portrait ? 22 : 8);
        }

        /* 5. File count & Word-Smith status breakdown */
        std::string meta = std::to_string(stats.scene_count) +
                           (stats.scene_count == 1 ? " file" : " files");
        if (stats.draft_count > 0) {
            meta += "  |  Draft: " + std::to_string(stats.draft_count);
        }
        if (stats.revise_count > 0) {
            meta += "  |  Revise: " + std::to_string(stats.revise_count);
        }
        if (stats.done_count > 0) {
            meta += "  |  Done: " + std::to_string(stats.done_count);
        }
        c.draw_text_centered(cx, y, meta, kPsSleepFont16, content_w);
        y += kPsSleepFont16.line_height + (portrait ? 18 : 6);
    } else {
        c.draw_text_centered(cx, y, "No files indexed yet", kPsSleepFont16, content_w);
        y += kPsSleepFont16.line_height + (portrait ? 24 : 10);
    }

    /* 6. Extended Word-Smith History & Session Telemetry (RD-014) */
    {
        std::vector<std::string> parts;
        if (stats.has_today) {
            parts.push_back("Today: " + format_signed_words(stats.today_net) + " w");
        }
        if (stats.has_session_delta && stats.session_delta != 0) {
            parts.push_back("Session: " + format_signed_words(stats.session_delta) + " w");
        }
        if (stats.has_history && stats.streak_days > 0) {
            parts.push_back("Streak: " + std::to_string(stats.streak_days) + "d");
        } else if (stats.has_history && stats.total_active_days > 0) {
            parts.push_back(std::to_string(stats.total_active_days) + " days logged");
        }
        if (!parts.empty()) {
            std::string ext;
            for (size_t i = 0; i < parts.size(); ++i) {
                if (i > 0) ext += "  |  ";
                ext += parts[i];
            }
            c.draw_text_centered(cx, y, ext, kPsSleepFont16, content_w);
            y += kPsSleepFont16.line_height + (portrait ? 16 : 6);
        }
    }

    /* 7. Last active scene */
    if (!stats.active_scene.empty()) {
        std::string last_line = "Last: " + stats.active_scene;
        if (stats.active_scene_words > 0) {
            last_line += " (" + sleep_stats_format_number(stats.active_scene_words);
            if (stats.active_scene_target > 0) {
                last_line += "/" + sleep_stats_format_number(stats.active_scene_target);
            }
            last_line += " w)";
        }
        c.draw_text_centered(cx, y, last_line, kPsSleepFont16, content_w);
        y += kPsSleepFont16.line_height;
    }

    /* 8. Bottom rule + Battery & Wake hint */
    int footer_y = height - (portrait ? 58 : 34);
    if (footer_y > y + 14) {
        c.draw_hline(margin_x, footer_y - 10, content_w, 1, 0x00);
        std::string footer;
        if (stats.battery_pct >= 0) {
            footer = "Battery " + std::to_string(stats.battery_pct) + "%  |  ";
        }
        footer += "Sleeping - Press Power to wake";
        c.draw_text_centered(cx, footer_y, footer, kPsSleepFont16, content_w);
    }
}

} /* namespace pocketscribe */

#if !defined(POCKETSCRIBE_HOST_TEST)

struct DirectDisplayAdapter {
    void (*clear_fn)(uint8_t);
    void (*pixel_fn)(uint16_t, uint16_t, uint8_t);
};

static void adapter_clear(uint8_t color, void *ctx)
{
    auto *a = (DirectDisplayAdapter *)ctx;
    if (a && a->clear_fn) a->clear_fn(color);
}

static void adapter_pixel(uint16_t x, uint16_t y, uint8_t color, void *ctx)
{
    auto *a = (DirectDisplayAdapter *)ctx;
    if (a && a->pixel_fn) a->pixel_fn(x, y, color);
}

extern "C" void editor_ui_render_sleep_stats(int phys_w, int phys_h,
                                             int rotate_deg, int battery_pct,
                                             void (*clear_fn)(uint8_t color),
                                             void (*set_pixel_fn)(uint16_t x, uint16_t y, uint8_t color))
{
    std::string proj_name;
    std::string proj_root;
    std::string last_file;

    if (sd_card_is_mounted()) {
        project_name_t p = {};
        projects_get_last(p, sizeof(p));
        if (p[0] != '\0') {
            proj_name = p;
            char dir[256] = {};
            project_dir(p, dir, sizeof(dir));
            proj_root = dir;
            char lf[256] = {};
            project_get_last_file(p, lf, sizeof(lf));
            if (lf[0] != '\0') {
                last_file = lf;
            }
        }
    }

    std::string today_ymd;
    time_t now = time(nullptr);
    struct tm tm_now = {};
    if (now > 0 && localtime_r(&now, &tm_now) != nullptr && tm_now.tm_year >= 120) {
        char dbuf[48];
        snprintf(dbuf, sizeof(dbuf), "%04d-%02d-%02d",
                 tm_now.tm_year + 1900, tm_now.tm_mon + 1, tm_now.tm_mday);
        today_ymd = dbuf;
    }

    pocketscribe::SleepStatsData stats =
        pocketscribe::sleep_stats_commit_session(proj_root, proj_name, last_file,
                                                 battery_pct, today_ymd);
    DirectDisplayAdapter adapter{clear_fn, set_pixel_fn};
    pocketscribe::sleep_stats_render(stats, phys_w, phys_h,
                                     adapter_clear, adapter_pixel, &adapter,
                                     rotate_deg);
}

#endif /* !POCKETSCRIBE_HOST_TEST */
