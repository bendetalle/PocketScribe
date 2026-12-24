#pragma once

/* device_backup.h -- Zero-secret atomic SD-card device preference backup &
 * restore model (RD-020 / BL-025).
 *
 * Mirrors non-sensitive NVS preferences, Wi-Fi SSID name (never passwords),
 * and paired BLE keyboard labels (never LTK/IRK link keys) into:
 *   <sd_root>/.pocketscribe/device_backup.json
 *
 * Uses ps_fs::write_atomic() and ps_json bounded parsing so corrupt files
 * or power loss never clobber existing state.
 */

#include <cstdint>
#include <string>
#include <vector>

namespace pocketscribe {

static constexpr uint32_t kDeviceBackupSchemaVersion = 1u;
static constexpr size_t   kDeviceBackupMaxKeyboards  = 16u;
static constexpr size_t   kDeviceBackupMaxStrLen     = 128u;

struct DeviceBackup {
    uint32_t                 schema_version = kDeviceBackupSchemaVersion;
    int                      font_size      = 16;
    int                      orientation    = 0;
    int                      standby_min    = 15;
    bool                     clean_mode     = false;
    int                      timing_preset  = 0; /* 0=Balanced, 1..3=Fast 1..3 */
    std::string              kb_layout      = "us";
    std::string              wifi_ssid;     /* SSID only; NO password */
    std::vector<std::string> paired_keyboards; /* labels only; NO link keys */

    std::string serialize() const;
    bool deserialize(const std::string &json, std::string *err_out = nullptr);

    static std::string path_for(const std::string &sd_root);
    bool save(const std::string &sd_root) const;
    bool load(const std::string &sd_root, std::string *err_out = nullptr);
    bool should_restore(bool nvs_empty, const std::string &sd_root);
};

} /* namespace pocketscribe */
