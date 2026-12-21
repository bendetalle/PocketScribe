#pragma once

/* ps_fs.h -- Shared crash-safe atomic file writer and bounded reader.
 *
 * All editor metadata/document writers (ws_structure, project_config,
 * inspector_ui, outliner_ui, keymap, sleep_stats) route through
 * ps_fs::write_atomic() so a failed write or power loss never destroys
 * the existing file:
 *   - On ESP_PLATFORM: writes "<dir>/.<name>.dtmp", fflush+fsync, and
 *     commits via sd_card_replace_with() (.dtmp -> .dnew mount recovery).
 *   - On host/WASM/Linux: writes "<dir>/.<name>.dtmp", fflush+fsync,
 *     atomic rename(), and on non-POSIX rename failure uses a ".bak"
 *     rollback so the previous file is restored if replacement fails.
 */

#include <cstdio>
#include <cstring>
#include <string>
#include <unistd.h>

#if defined(ESP_PLATFORM)
#include "sd_card.h"
#endif

namespace ps_fs {

static constexpr int    kMaxTreeDepth    = 16;
static constexpr size_t kMaxFileReadBytes = 2u * 1024u * 1024u;

inline std::string temp_path_for(const std::string &path, const char *suffix)
{
    size_t slash = path.find_last_of('/');
    if (slash == std::string::npos) {
        return std::string(".") + path + suffix;
    }
    return path.substr(0, slash + 1) + "." + path.substr(slash + 1) + suffix;
}

inline bool read_file(const std::string &path, std::string &out,
                      size_t max_bytes = kMaxFileReadBytes)
{
    out.clear();
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return false;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return false;
    }
    long sz = ftell(f);
    if (sz < 0 || (size_t)sz > max_bytes) {
        fclose(f);
        return false;
    }
    rewind(f);
    out.resize((size_t)sz);
    size_t n = (sz > 0) ? fread(&out[0], 1, (size_t)sz, f) : 0;
    bool err = ferror(f) != 0;
    fclose(f);
    if (err || n != (size_t)sz) {
        out.clear();
        return false;
    }
    return true;
}

inline bool write_atomic(const std::string &path, const std::string &data)
{
    if (path.empty()) return false;
    std::string tmp = temp_path_for(path, ".dtmp");

    FILE *f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = data.empty() ||
              fwrite(data.data(), 1, data.size(), f) == data.size();
    if (ok && fflush(f) != 0) ok = false;
    if (ok && fsync(fileno(f)) != 0) ok = false;
    if (fclose(f) != 0) ok = false;
    if (!ok) {
        remove(tmp.c_str());
        return false;
    }

#if defined(ESP_PLATFORM)
    if (sd_card_replace_with(tmp.c_str(), path.c_str()) != ESP_OK) {
        remove(tmp.c_str());
        return false;
    }
    return true;
#else
    if (rename(tmp.c_str(), path.c_str()) == 0) {
        return true;
    }
    /* Fallback for non-POSIX filesystems: preserve original in .bak
     * until replacement succeeds, restoring it if rename fails. */
    std::string bak = temp_path_for(path, ".bak");
    remove(bak.c_str());
    bool had_orig = (rename(path.c_str(), bak.c_str()) == 0);
    if (rename(tmp.c_str(), path.c_str()) != 0) {
        if (had_orig) {
            rename(bak.c_str(), path.c_str());
        }
        remove(tmp.c_str());
        return false;
    }
    if (had_orig) {
        remove(bak.c_str());
    }
    return true;
#endif
}

} /* namespace ps_fs */
