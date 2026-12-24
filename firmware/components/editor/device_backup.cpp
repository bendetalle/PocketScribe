#include "device_backup.h"

#include "ps_fs.h"
#include "ps_json.h"

#include <cstring>
#include <sys/stat.h>

namespace pocketscribe {

namespace {

std::string clamp_str(const std::string &s)
{
    if (s.size() <= kDeviceBackupMaxStrLen) return s;
    return s.substr(0, kDeviceBackupMaxStrLen);
}

int clamp_int(int v, int lo, int hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

bool ensure_parent_dir(const std::string &path)
{
    size_t slash = path.find_last_of('/');
    if (slash == std::string::npos || slash == 0) return true;
    std::string dir = path.substr(0, slash);
    struct stat st = {};
    if (stat(dir.c_str(), &st) == 0) {
        return S_ISDIR(st.st_mode);
    }
    return mkdir(dir.c_str(), 0755) == 0;
}

bool parse_bool(const char *&p, const char *end, bool &out)
{
    ps_json::skip_ws(p, end);
    if (end - p >= 4 && memcmp(p, "true", 4) == 0) {
        p += 4;
        out = true;
        return true;
    }
    if (end - p >= 5 && memcmp(p, "false", 5) == 0) {
        p += 5;
        out = false;
        return true;
    }
    return false;
}

bool parse_int(const char *&p, const char *end, int &out)
{
    uint32_t u = 0;
    if (!ps_json::parse_uint32(p, end, u)) return false;
    if (u > 0x7FFFFFFFu) u = 0x7FFFFFFFu;
    out = (int)u;
    return true;
}

bool parse_str_array(const char *&p, const char *end,
                     std::vector<std::string> &out)
{
    ps_json::skip_ws(p, end);
    if (p >= end || *p != '[') return false;
    p++;
    out.clear();
    ps_json::skip_ws(p, end);
    if (p < end && *p == ']') {
        p++;
        return true;
    }
    while (p < end) {
        std::string item;
        if (!ps_json::parse_string(p, end, item)) return false;
        if (!item.empty() && out.size() < kDeviceBackupMaxKeyboards) {
            out.push_back(clamp_str(item));
        }
        ps_json::skip_ws(p, end);
        if (p < end && *p == ',') {
            p++;
            continue;
        }
        if (p < end && *p == ']') {
            p++;
            return true;
        }
        return false;
    }
    return false;
}

} /* namespace */

std::string DeviceBackup::path_for(const std::string &sd_root)
{
    if (sd_root.empty()) return "";
    if (sd_root.back() == '/') {
        return sd_root + ".pocketscribe/device_backup.json";
    }
    return sd_root + "/.pocketscribe/device_backup.json";
}

std::string DeviceBackup::serialize() const
{
    std::string out;
    out.reserve(512);
    out += "{\n";
    out += "  \"schema_version\": " + std::to_string(kDeviceBackupSchemaVersion) + ",\n";
    out += "  \"font_size\": " + std::to_string(clamp_int(font_size, 8, 64)) + ",\n";
    out += "  \"orientation\": " + std::to_string(clamp_int(orientation, 0, 3)) + ",\n";
    out += "  \"standby_min\": " + std::to_string(clamp_int(standby_min, 0, 240)) + ",\n";
    out += "  \"clean_mode\": " + std::string(clean_mode ? "true" : "false") + ",\n";
    out += "  \"timing_preset\": " + std::to_string(clamp_int(timing_preset, 0, 3)) + ",\n";
    out += "  \"kb_layout\": \"" + ps_json::escape(clamp_str(kb_layout)) + "\",\n";
    out += "  \"wifi_ssid\": \"" + ps_json::escape(clamp_str(wifi_ssid)) + "\",\n";
    out += "  \"paired_keyboards\": [";
    size_t count = paired_keyboards.size();
    if (count > kDeviceBackupMaxKeyboards) count = kDeviceBackupMaxKeyboards;
    for (size_t i = 0; i < count; i++) {
        if (i > 0) out += ", ";
        out += "\"" + ps_json::escape(clamp_str(paired_keyboards[i])) + "\"";
    }
    out += "]\n";
    out += "}\n";
    return out;
}

bool DeviceBackup::deserialize(const std::string &json, std::string *err_out)
{
    const char *p = json.data();
    const char *end = p + json.size();
    ps_json::skip_ws(p, end);
    if (p >= end || *p != '{') {
        if (err_out) *err_out = "expected JSON object";
        return false;
    }
    p++;

    DeviceBackup parsed = {};
    parsed.schema_version = 0; /* must be present and == kDeviceBackupSchemaVersion */
    bool has_schema = false;
    bool saw_close = false;

    ps_json::skip_ws(p, end);
    if (p < end && *p == '}') {
        if (err_out) *err_out = "missing schema_version";
        return false;
    }

    while (p < end) {
        std::string key;
        if (!ps_json::parse_string(p, end, key)) {
            if (err_out) *err_out = "invalid key";
            return false;
        }
        ps_json::skip_ws(p, end);
        if (p >= end || *p != ':') {
            if (err_out) *err_out = "expected ':'";
            return false;
        }
        p++;

        if (key == "schema_version") {
            uint32_t v = 0;
            if (!ps_json::parse_uint32(p, end, v)) {
                if (err_out) *err_out = "invalid schema_version";
                return false;
            }
            parsed.schema_version = v;
            has_schema = true;
        } else if (key == "font_size") {
            int v = 0;
            if (!parse_int(p, end, v)) {
                if (err_out) *err_out = "invalid font_size";
                return false;
            }
            parsed.font_size = clamp_int(v, 8, 64);
        } else if (key == "orientation") {
            int v = 0;
            if (!parse_int(p, end, v)) {
                if (err_out) *err_out = "invalid orientation";
                return false;
            }
            parsed.orientation = clamp_int(v, 0, 3);
        } else if (key == "standby_min") {
            int v = 0;
            if (!parse_int(p, end, v)) {
                if (err_out) *err_out = "invalid standby_min";
                return false;
            }
            parsed.standby_min = clamp_int(v, 0, 240);
        } else if (key == "clean_mode") {
            if (!parse_bool(p, end, parsed.clean_mode)) {
                if (err_out) *err_out = "invalid clean_mode";
                return false;
            }
        } else if (key == "timing_preset") {
            int v = 0;
            if (!parse_int(p, end, v)) {
                if (err_out) *err_out = "invalid timing_preset";
                return false;
            }
            parsed.timing_preset = clamp_int(v, 0, 3);
        } else if (key == "kb_layout") {
            std::string s;
            if (!ps_json::parse_string(p, end, s)) {
                if (err_out) *err_out = "invalid kb_layout";
                return false;
            }
            parsed.kb_layout = clamp_str(s);
        } else if (key == "wifi_ssid") {
            std::string s;
            if (!ps_json::parse_string(p, end, s)) {
                if (err_out) *err_out = "invalid wifi_ssid";
                return false;
            }
            parsed.wifi_ssid = clamp_str(s);
        } else if (key == "paired_keyboards") {
            if (!parse_str_array(p, end, parsed.paired_keyboards)) {
                if (err_out) *err_out = "invalid paired_keyboards";
                return false;
            }
        } else {
            /* Ignore unknown keys safely (never storing secrets/extra fields). */
            if (!ps_json::skip_value(p, end, 0)) {
                if (err_out) *err_out = "invalid value";
                return false;
            }
        }

        ps_json::skip_ws(p, end);
        if (p < end && *p == ',') {
            p++;
            continue;
        }
        if (p < end && *p == '}') {
            p++;
            saw_close = true;
            break;
        }
        if (err_out) *err_out = "expected ',' or '}'";
        return false;
    }

    if (!saw_close) {
        if (err_out) *err_out = "unterminated JSON object";
        return false;
    }

    if (!has_schema || parsed.schema_version != kDeviceBackupSchemaVersion) {
        if (err_out) *err_out = "unsupported schema_version";
        return false;
    }

    *this = parsed;
    return true;
}

bool DeviceBackup::save(const std::string &sd_root) const
{
    std::string path = path_for(sd_root);
    if (path.empty() || !ensure_parent_dir(path)) return false;
    return ps_fs::write_atomic(path, serialize());
}

bool DeviceBackup::load(const std::string &sd_root, std::string *err_out)
{
    std::string path = path_for(sd_root);
    if (path.empty()) {
        if (err_out) *err_out = "empty sd_root";
        return false;
    }
    std::string json;
    if (!ps_fs::read_file(path, json, 64u * 1024u)) {
        if (err_out) *err_out = "backup file not readable";
        return false;
    }
    return deserialize(json, err_out);
}

bool DeviceBackup::should_restore(bool nvs_empty, const std::string &sd_root)
{
    if (!nvs_empty) return false;
    return load(sd_root, nullptr);
}

} /* namespace pocketscribe */
