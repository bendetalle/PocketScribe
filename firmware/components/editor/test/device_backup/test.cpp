#include "device_backup.h"
#include "dual_boot.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

using namespace pocketscribe;

static int g_checks = 0;
#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL at %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        exit(1); \
    } \
    g_checks++; \
} while (0)

static void test_device_backup_roundtrip(const std::string &tmp_root)
{
    DeviceBackup orig;
    orig.font_size = 20;
    orig.orientation = 2;
    orig.standby_min = 30;
    orig.clean_mode = true;
    orig.timing_preset = 2;
    orig.kb_layout = "de";
    orig.wifi_ssid = "Cafe \"WiFi\"\\5G";
    orig.paired_keyboards = { "Keychron K3", "HHKB Hybrid" };

    CHECK(orig.save(tmp_root));

    /* Ensure secrets/passwords are never present in serialized output. */
    std::string raw = orig.serialize();
    CHECK(raw.find("password") == std::string::npos);
    CHECK(raw.find("token") == std::string::npos);
    CHECK(raw.find("ltk") == std::string::npos);

    DeviceBackup loaded;
    std::string err;
    CHECK(loaded.load(tmp_root, &err));
    CHECK(loaded.schema_version == kDeviceBackupSchemaVersion);
    CHECK(loaded.font_size == 20);
    CHECK(loaded.orientation == 2);
    CHECK(loaded.standby_min == 30);
    CHECK(loaded.clean_mode == true);
    CHECK(loaded.timing_preset == 2);
    CHECK(loaded.kb_layout == "de");
    CHECK(loaded.wifi_ssid == "Cafe \"WiFi\"\\5G");
    CHECK(loaded.paired_keyboards.size() == 2);
    CHECK(loaded.paired_keyboards[0] == "Keychron K3");
    CHECK(loaded.paired_keyboards[1] == "HHKB Hybrid");

    /* should_restore() only restores when nvs_empty is true. */
    DeviceBackup r1, r2;
    CHECK(!r1.should_restore(false, tmp_root));
    CHECK(r2.should_restore(true, tmp_root));
    CHECK(r2.wifi_ssid == "Cafe \"WiFi\"\\5G");
}

static void test_device_backup_validation()
{
    DeviceBackup b;
    std::string err;

    /* Missing schema_version rejected. */
    CHECK(!b.deserialize("{\"font_size\": 16}", &err));

    /* Unsupported schema_version rejected. */
    CHECK(!b.deserialize("{\"schema_version\": 99, \"font_size\": 16}", &err));

    /* Corrupt JSON rejected. */
    CHECK(!b.deserialize("{not json", &err));

    /* Truncated trailing-comma JSON rejected (missing closing '}'). */
    CHECK(!b.deserialize("{\"schema_version\": 1,", &err));
    CHECK(!b.deserialize("{\"schema_version\": 1", &err));

    /* Unknown keys skipped cleanly and numeric values clamped. */
    CHECK(b.deserialize(
        "{\"schema_version\": 1, \"password\": \"ignored\", "
        "\"font_size\": 999, \"orientation\": 9, \"timing_preset\": 5}", &err));
    CHECK(b.font_size == 64);
    CHECK(b.orientation == 3);
    CHECK(b.timing_preset == 3);

    /* Ensure non-existent path returns false cleanly. */
    CHECK(!b.load("/tmp/nonexistent-ps-backup-dir-xyz", &err));
}

static void test_ota_manifest_and_header_last()
{
    static const char *kGoodSha =
        "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";

    CHECK(ota_verify_sha256_hex(kGoodSha));
    CHECK(!ota_verify_sha256_hex(nullptr));
    CHECK(!ota_verify_sha256_hex("0123"));
    CHECK(!ota_verify_sha256_hex(
        "0123456789ABCDEF0123456789abcdef0123456789abcdef0123456789abcdef")); /* uppercase */

    OtaImageManifest good = {};
    good.url = "https://github.com/crosspoint-reader/crosspoint-reader/releases/download/v1.0.0/firmware.bin";
    good.sha256_hex = kGoodSha;
    good.size_bytes = 0x300000u;
    good.dest_slot = 1u;

    const char *err = nullptr;
    CHECK(ota_validate_manifest(good, 0u, &err));

    OtaWritePlan plan = {};
    CHECK(ota_plan_header_last_write(good, 0u, &plan, &err));
    CHECK(plan.dest_slot == 1u);
    CHECK(plan.body_offset == kOtaHeaderHoldBytes);
    CHECK(plan.body_len == good.size_bytes - kOtaHeaderHoldBytes);
    CHECK(plan.header_offset == 0u);
    CHECK(plan.header_len == kOtaHeaderHoldBytes);

    /* Active slot overwrite rejected. */
    CHECK(!ota_validate_manifest(good, 1u, &err));

    /* HTTP (non-HTTPS) rejected. */
    OtaImageManifest http_bad = good;
    http_bad.url = "http://example.com/fw.bin";
    CHECK(!ota_validate_manifest(http_bad, 0u, &err));

    /* Embedded credentials rejected. */
    OtaImageManifest cred_bad = good;
    cred_bad.url = "https://user:pass@example.com/fw.bin";
    CHECK(!ota_validate_manifest(cred_bad, 0u, &err));

    /* Oversized (> 0x640000) and undersized (<= 0x100) rejected. */
    OtaImageManifest big_bad = good;
    big_bad.size_bytes = kOtaAppSlotMaxBytes + 1u;
    CHECK(!ota_validate_manifest(big_bad, 0u, &err));

    OtaImageManifest small_bad = good;
    small_bad.size_bytes = kOtaHeaderHoldBytes;
    CHECK(!ota_validate_manifest(small_bad, 0u, &err));

    /* Exact budget boundary allowed. */
    OtaImageManifest exact = good;
    exact.size_bytes = kOtaAppSlotMaxBytes;
    CHECK(ota_validate_manifest(exact, 0u, &err));

    /* Null out_plan rejected. */
    CHECK(!ota_plan_header_last_write(good, 0u, nullptr, &err));
}

int main(void)
{
    char tmpl[] = "/tmp/ps_rd020_test_XXXXXX";
    char *dir = mkdtemp(tmpl);
    CHECK(dir != nullptr);
    std::string root(dir);

    test_device_backup_roundtrip(root);
    test_device_backup_validation();
    test_ota_manifest_and_header_last();

    /* Clean up temp dir. */
    remove(DeviceBackup::path_for(root).c_str());
    rmdir((root + "/.pocketscribe").c_str());
    rmdir(root.c_str());

    printf("device_backup + ota host tests: ALL PASSED (%d checks)\n", g_checks);
    return 0;
}
