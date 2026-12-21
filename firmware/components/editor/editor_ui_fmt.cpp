/* Pure formatting helpers for Help, HWInfo, and File Info screens.
 * Extracted from editor_ui.cpp (US-083 / RD-026). */

#include "editor_ui_fmt.h"

#include <stdio.h>
#include <string.h>

void ps_format_size(char *buf, size_t len, uint64_t bytes)
{
    uint64_t mb = bytes / 1000000ULL;
    if (mb >= 1000) {
        uint64_t tenths = (bytes + 50000000ULL) / 100000000ULL;
        snprintf(buf, len, "%u.%u GB", (unsigned)(tenths / 10),
                 (unsigned)(tenths % 10));
    } else {
        snprintf(buf, len, "%u MB", (unsigned)mb);
    }
}

void ps_format_mem(char *buf, size_t len, uint64_t bytes)
{
    if (bytes >= (1ULL << 20)) {
        unsigned tenths = (unsigned)((bytes * 10 + (1ULL << 19)) >> 20);
        if (tenths % 10) snprintf(buf, len, "%u.%u MB", tenths / 10, tenths % 10);
        else             snprintf(buf, len, "%u MB", tenths / 10);
    } else {
        snprintf(buf, len, "%u KB", (unsigned)(bytes >> 10));
    }
}

void ps_format_mac(char *buf, size_t len, const uint8_t *m)
{
    snprintf(buf, len, "%02X:%02X:%02X:%02X:%02X:%02X",
             m[0], m[1], m[2], m[3], m[4], m[5]);
}

void ps_help_heading(std::string &out, const char *title)
{
    if (!out.empty()) out += '\n';
    out += title;
    out += '\n';
    out.append(strlen(title), '-');
    out += '\n';
}

void ps_help_row(std::string &out, int cols, int keycol,
                 const char *key, const char *desc)
{
    int klen = (int)strlen(key);
    out += key;
    if (klen >= keycol) {
        out += '\n';
        out.append(keycol, ' ');
    } else {
        out.append(keycol - klen, ' ');
    }
    int dw = cols - keycol;
    if (dw < 8) dw = 8;
    int col = 0;
    const char *p = desc;
    while (*p) {
        const char *w = p;
        while (*w && *w != ' ') w++;
        int wl = (int)(w - p);
        if (col > 0 && col + 1 + wl > dw) {
            out += '\n';
            out.append(keycol, ' ');
            col = 0;
        } else if (col > 0) {
            out += ' ';
            col++;
        }
        out.append(p, wl);
        col += wl;
        while (*w == ' ') w++;
        p = w;
    }
    out += '\n';
}
