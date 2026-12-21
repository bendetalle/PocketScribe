#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline bool ps_has_md_ext_ci(const char *seg, size_t len)
{
    if (len <= 3) return false;
    return strcasecmp(seg + len - 3, ".md") == 0;
}

static inline bool ps_is_reserved_name_ci(const char *seg, size_t len)
{
    if (len == 8 && strncasecmp(seg, "wifi.cfg", 8) == 0) return true;
    if (len == 7 && strncasecmp(seg, "git.cfg", 7) == 0) return true;
    if (len == 13 && strncasecmp(seg, ".project.meta", 13) == 0) return true;
    return false;
}

/* Validates a relative ".md" path inside a project directory.
 * Rejects NULL/empty, leading '/', '\', control chars, empty segments,
 * '.', '..', any segment starting with '.', reserved config names, and
 * non-'.md' final segments. */
static inline bool ps_is_safe_md_rel_path(const char *rel)
{
    if (!rel || !rel[0]) return false;
    if (rel[0] == '/') return false;

    const char *p = rel;
    const char *last_seg = rel;
    size_t last_len = 0;

    for (;;) {
        const char *seg = p;
        while (*p && *p != '/') {
            unsigned char c = (unsigned char)*p;
            if (c < 0x20 || c == 0x7F || c == '\\') return false;
            p++;
        }
        size_t len = (size_t)(p - seg);
        if (len == 0) return false;
        /* Reject '.', '..', and any dotfile/dotdir segment (e.g. .git,
         * .pocketscribe, .project.meta). */
        if (seg[0] == '.') return false;
        if (ps_is_reserved_name_ci(seg, len)) return false;
        last_seg = seg;
        last_len = len;
        if (*p == '\0') break;
        p++;
    }

    return ps_has_md_ext_ci(last_seg, last_len);
}

/* Validates a cross-project relative path ("<sibling_project>/<rel>.md")
 * used for '@' pins. Rejects root-level files and "Word-Smith/". */
static inline bool ps_is_safe_cross_project_md_rel_path(const char *sub)
{
    if (!ps_is_safe_md_rel_path(sub)) return false;
    const char *slash = strchr(sub, '/');
    if (!slash) return false;
    size_t proj_len = (size_t)(slash - sub);
    if (proj_len == 0) return false;
    if (proj_len == 10 && strncasecmp(sub, "Word-Smith", 10) == 0) return false;
    return true;
}

static inline bool ps_join_safe_checked(const char *base, const char *rel,
                                        bool cross_project,
                                        char *out, size_t out_sz)
{
    if (!base || !base[0] || !out || out_sz == 0) return false;
    out[0] = '\0';
    bool ok = cross_project ? ps_is_safe_cross_project_md_rel_path(rel)
                            : ps_is_safe_md_rel_path(rel);
    if (!ok) return false;

    size_t blen = strlen(base);
    while (blen > 1 && base[blen - 1] == '/') blen--;
    int n = snprintf(out, out_sz, "%.*s/%s", (int)blen, base, rel);
    if (n < 0 || (size_t)n >= out_sz) {
        out[0] = '\0';
        return false;
    }
    return true;
}

static inline bool ps_join_safe_path(const char *base, const char *rel,
                                     char *out, size_t out_sz)
{
    return ps_join_safe_checked(base, rel, false, out, out_sz);
}

static inline bool ps_join_safe_cross_project_path(const char *sd_root,
                                                   const char *sub,
                                                   char *out, size_t out_sz)
{
    return ps_join_safe_checked(sd_root, sub, true, out, out_sz);
}

#ifdef __cplusplus
}
#endif
