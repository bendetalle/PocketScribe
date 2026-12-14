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
#include <cstring>

namespace pocketscribe {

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

SleepStatsData sleep_stats_collect(const std::string &project_root,
                                   const std::string &project_name,
                                   const std::string &last_rel_file,
                                   int battery_pct)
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

    return data;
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
    int y = portrait ? (height / 14) : 24;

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
    y += PS_MOTIF_H + 10;
    blit_1bit(cx - PS_WORDMARK_W / 2, y, PS_WORDMARK_H, PS_WORDMARK_STRIDE, kPsWordmarkBits);
    y += PS_WORDMARK_H + 10;
    c.draw_hline(margin_x, y, content_w, 2, 0x00);
    y += portrait ? 32 : 16;

    /* 2. Active Project Title (or clean fallback when no project is active) */
    std::string proj_title = !stats.project_label.empty()
                                 ? stats.project_label
                                 : "Ready to Draft";
    c.draw_text_centered(cx, y, proj_title, kPsSleepFont22, content_w);
    y += kPsSleepFont22.line_height + (portrait ? 24 : 12);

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
        y += hero_font.line_height + (portrait ? 22 : 12);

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
            y += bar_h + 10;

            char pct_buf[32];
            snprintf(pct_buf, sizeof(pct_buf), "%u%% of goal", (unsigned)pct);
            c.draw_text_centered(cx, y, pct_buf, kPsSleepFont16, content_w);
            y += kPsSleepFont16.line_height + (portrait ? 22 : 12);
        }

        /* 5. Scene count & Word-Smith status breakdown */
        std::string meta = std::to_string(stats.scene_count) +
                           (stats.scene_count == 1 ? " scene" : " scenes");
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
        y += kPsSleepFont16.line_height + (portrait ? 18 : 8);
    } else {
        c.draw_text_centered(cx, y, "No scenes indexed yet", kPsSleepFont16, content_w);
        y += kPsSleepFont16.line_height + (portrait ? 24 : 12);
    }

    /* 6. Last active scene */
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
    }

    /* 7. Bottom rule + Battery & Wake hint */
    int footer_y = height - (portrait ? 58 : 42);
    if (footer_y > y + 20) {
        c.draw_hline(margin_x, footer_y - 12, content_w, 1, 0x00);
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

    pocketscribe::SleepStatsData stats =
        pocketscribe::sleep_stats_collect(proj_root, proj_name, last_file, battery_pct);
    DirectDisplayAdapter adapter{clear_fn, set_pixel_fn};
    pocketscribe::sleep_stats_render(stats, phys_w, phys_h,
                                     adapter_clear, adapter_pixel, &adapter,
                                     rotate_deg);
}

#endif /* !POCKETSCRIBE_HOST_TEST */
