/*
 * CrossPoint-compatible dual-boot otadata slot switcher (BootRecord).
 *
 * Dual-boot partition layout and direct two-sector otadata BootRecord
 * switching method (writing state = 0xFFFFFFFF / ESP_OTA_IMG_UNDEFINED to
 * the inactive 4 KB otadata sector with esp_rom_crc32_le) adapted from
 * XType (https://github.com/arussellturner/XType), MIT License,
 * Copyright (c) 2026 Russell Turner.
 */

#include "dual_boot.h"

#include <cstdio>
#include <cstring>

#if defined(ESP_PLATFORM)
#include <esp_image_format.h>
#include <esp_log.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_rom_crc.h>
#include "sdkconfig.h"
#endif

namespace pocketscribe {

static uint32_t read_le32(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static void write_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

/* Portable bit-exact equivalent of ESP-IDF ROM esp_rom_crc32_le(UINT32_MAX, buf, len).
 * ESP ROM crc32_le inverts the initial value (~crc), processes bytes with
 * reflected IEEE 802.3 polynomial 0xEDB88320, and returns ~crc. */
uint32_t dual_boot_crc32(uint32_t sequence)
{
    uint8_t seq_le[4];
    write_le32(seq_le, sequence);

#if defined(ESP_PLATFORM)
    return esp_rom_crc32_le(UINT32_MAX, seq_le, sizeof(seq_le));
#else
    uint32_t crc = ~UINT32_MAX; /* 0x00000000u */
    for (size_t i = 0; i < sizeof(seq_le); ++i) {
        crc ^= (uint32_t)seq_le[i];
        for (int b = 0; b < 8; ++b) {
            uint32_t mask = (uint32_t)(-(int32_t)(crc & 1u));
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
#endif
}

bool dual_boot_record_valid(const BootRecord &rec)
{
    if (rec.sequence == 0u || rec.sequence == 0xFFFFFFFFu) {
        return false;
    }
    if (rec.state == kOtaStateInvalid || rec.state == kOtaStateAborted) {
        return false;
    }
    return rec.crc == dual_boot_crc32(rec.sequence);
}

int dual_boot_select_active_sector(const BootRecord slots[2],
                                   uint32_t *out_active_seq)
{
    int active = -1;
    uint32_t active_seq = 0u;
    if (slots) {
        for (int i = 0; i < 2; ++i) {
            if (!dual_boot_record_valid(slots[i])) continue;
            if (active < 0 || slots[i].sequence > active_seq) {
                active = i;
                active_seq = slots[i].sequence;
            }
        }
    }
    if (out_active_seq) {
        *out_active_seq = active_seq;
    }
    return active;
}

bool dual_boot_validate_image_header(const uint8_t *head, size_t len)
{
    if (!head || len < (kEspAppDescOffset + 4u)) {
        return false;
    }
    if (head[0] != kEspImageMagic) {
        return false;
    }
    uint32_t desc_magic = read_le32(head + kEspAppDescOffset);
    return desc_magic == kEspAppDescMagic;
}

void dual_boot_extract_app_name(const uint8_t *head, size_t len,
                                char *out, size_t out_sz)
{
    if (!out || out_sz == 0) return;
    static const char *kFallback = "Other Firmware";
    if (!dual_boot_validate_image_header(head, len) ||
        len < (kEspAppNameOffset + kEspAppNameMaxLen)) {
        snprintf(out, out_sz, "%s", kFallback);
        return;
    }

    const uint8_t *src = head + kEspAppNameOffset;
    size_t n = 0;
    while (n < kEspAppNameMaxLen && src[n] != 0) {
        if (src[n] < 0x20u || src[n] > 0x7Eu) {
            n = 0;
            break;
        }
        ++n;
    }
    if (n == 0) {
        snprintf(out, out_sz, "%s", kFallback);
        return;
    }
    if (n >= out_sz) n = out_sz - 1;
    memcpy(out, src, n);
    out[n] = '\0';
}

bool dual_boot_plan_switch(const BootRecord slots[2],
                           uint32_t dest_slot,
                           DualBootPlan *out_plan)
{
    if (!slots || !out_plan || dest_slot > 1u) {
        return false;
    }

    uint32_t active_seq = 0u;
    int active = dual_boot_select_active_sector(slots, &active_seq);

    /* Guard against uint32_t wrap-around into 0xFFFFFFFFu (erased flash). */
    if (active_seq >= 0xFFFFFFFDu) {
        return false;
    }

    uint32_t seq = active_seq + 1u;
    while (((seq - 1u) % 2u) != dest_slot) {
        if (seq >= 0xFFFFFFFEu) {
            return false;
        }
        ++seq;
    }

    BootRecord next = {};
    next.sequence = seq;
    memset(next.label, 0xFF, sizeof(next.label));
    next.state = kOtaStateUndefined;
    next.crc   = dual_boot_crc32(seq);

    /* Always write into the inactive sector so the active BootRecord remains
     * intact if power is lost mid-erase/write. */
    uint32_t target_sector = (active == 0) ? 1u : 0u;

    out_plan->active_sector   = active;
    out_plan->active_sequence = active_seq;
    out_plan->target_sector   = target_sector;
    out_plan->target_offset   = target_sector * kOtaDataSectorSize;
    out_plan->next_record     = next;
    return true;
}

bool dual_boot_apply_switch_mem(uint8_t otadata_buf[kOtaDataTotalSize],
                                uint32_t dest_slot,
                                DualBootPlan *out_plan)
{
    if (!otadata_buf) return false;

    BootRecord slots[2] = {};
    memcpy(&slots[0], otadata_buf, sizeof(BootRecord));
    memcpy(&slots[1], otadata_buf + kOtaDataSectorSize, sizeof(BootRecord));

    DualBootPlan plan = {};
    if (!dual_boot_plan_switch(slots, dest_slot, &plan)) {
        return false;
    }

    /* Simulate NOR flash sector erase (0xFF) + 32-byte write + readback verify. */
    memset(otadata_buf + plan.target_offset, 0xFF, kOtaDataSectorSize);
    memcpy(otadata_buf + plan.target_offset, &plan.next_record, sizeof(BootRecord));

    BootRecord verify = {};
    memcpy(&verify, otadata_buf + plan.target_offset, sizeof(BootRecord));
    if (memcmp(&verify, &plan.next_record, sizeof(BootRecord)) != 0) {
        return false;
    }

    if (out_plan) {
        *out_plan = plan;
    }
    return true;
}

bool ota_verify_sha256_hex(const char *hex)
{
    if (!hex) return false;
    size_t len = strlen(hex);
    if (len != 64u) return false;
    for (size_t i = 0; i < 64u; ++i) {
        char c = hex[i];
        bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        if (!ok) return false;
    }
    return true;
}

static bool ota_url_safe_https(const char *url)
{
    if (!url || strncmp(url, "https://", 8) != 0) return false;
    const char *authority = url + 8;
    const char *slash = strchr(authority, '/');
    size_t auth_len = slash ? (size_t)(slash - authority) : strlen(authority);
    if (auth_len == 0u) return false;
    /* Reject embedded credentials (https://user:pass@host/...). */
    if (memchr(authority, '@', auth_len) != nullptr) return false;
    for (const char *p = url; *p; ++p) {
        unsigned char c = (unsigned char)*p;
        if (c <= 0x20u || c == 0x7Fu) return false;
    }
    return true;
}

bool ota_validate_manifest(const OtaImageManifest &manifest,
                           uint32_t running_slot,
                           const char **err_out)
{
    if (running_slot > 1u || manifest.dest_slot > 1u) {
        if (err_out) *err_out = "invalid OTA slot index";
        return false;
    }
    if (manifest.dest_slot == running_slot) {
        if (err_out) *err_out = "cannot overwrite active running OTA slot";
        return false;
    }
    if (!ota_url_safe_https(manifest.url)) {
        if (err_out) *err_out = "URL must be https:// without embedded credentials";
        return false;
    }
    if (!ota_verify_sha256_hex(manifest.sha256_hex)) {
        if (err_out) *err_out = "sha256_hex must be 64 lowercase hex chars";
        return false;
    }
    if (manifest.size_bytes <= kOtaHeaderHoldBytes ||
        manifest.size_bytes > kOtaAppSlotMaxBytes) {
        if (err_out) *err_out = "image size out of range (257..0x640000)";
        return false;
    }
    return true;
}

bool ota_plan_header_last_write(const OtaImageManifest &manifest,
                                uint32_t running_slot,
                                OtaWritePlan *out_plan,
                                const char **err_out)
{
    if (!out_plan) {
        if (err_out) *err_out = "null out_plan";
        return false;
    }
    if (!ota_validate_manifest(manifest, running_slot, err_out)) {
        return false;
    }
    out_plan->dest_slot     = manifest.dest_slot;
    out_plan->body_offset   = kOtaHeaderHoldBytes;
    out_plan->body_len      = manifest.size_bytes - kOtaHeaderHoldBytes;
    out_plan->header_offset = 0u;
    out_plan->header_len    = kOtaHeaderHoldBytes;
    return true;
}

} /* namespace pocketscribe */

#if defined(ESP_PLATFORM)

static const char *TAG_DB = "DualBoot";

static const esp_partition_t *find_otadata_partition(void)
{
    const esp_partition_t *p = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_OTA, NULL);
    return (p && p->size >= pocketscribe::kOtaDataTotalSize) ? p : NULL;
}

static const esp_partition_t *find_other_app_partition(char *name_out, size_t name_sz)
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    if (!running || !find_otadata_partition()) return NULL;

    esp_partition_subtype_t wanted;
    if (running->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_0) {
        wanted = ESP_PARTITION_SUBTYPE_APP_OTA_1;
    } else if (running->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1) {
        wanted = ESP_PARTITION_SUBTYPE_APP_OTA_0;
    } else {
        return NULL;
    }

    const esp_partition_t *other = esp_partition_find_first(
        ESP_PARTITION_TYPE_APP, wanted, NULL);
    if (!other) return NULL;

    uint8_t head[112] = {};
    if (esp_partition_read(other, 0, head, sizeof(head)) != ESP_OK) {
        return NULL;
    }
    if (!pocketscribe::dual_boot_validate_image_header(head, sizeof(head))) {
        return NULL;
    }
    if (name_out && name_sz > 0) {
        pocketscribe::dual_boot_extract_app_name(head, sizeof(head), name_out, name_sz);
    }
    return other;
}

extern "C" bool dual_boot_other_app_present(void)
{
    return find_other_app_partition(NULL, 0) != NULL;
}

extern "C" void dual_boot_other_app_label(char *out, size_t out_sz)
{
    if (!out || out_sz == 0) return;
    if (!find_other_app_partition(out, out_sz)) {
        snprintf(out, out_sz, "Other Firmware");
    }
}

static bool verify_app_partition_full(const esp_partition_t *part)
{
    if (!part) return false;
    const esp_partition_pos_t pos = {
        .offset = part->address,
        .size   = part->size,
    };
    esp_image_metadata_t meta = {};
    esp_err_t err = esp_image_verify(ESP_IMAGE_VERIFY, &pos, &meta);
    if (err != ESP_OK) {
        ESP_LOGE(TAG_DB, "Alternate image failed full verification (%s)",
                 esp_err_to_name(err));
        return false;
    }
    if (meta.image.chip_id != CONFIG_IDF_FIRMWARE_CHIP_ID) {
        ESP_LOGE(TAG_DB, "Alternate image chip_id mismatch: got 0x%x, expected 0x%x",
                 (unsigned)meta.image.chip_id, (unsigned)CONFIG_IDF_FIRMWARE_CHIP_ID);
        return false;
    }
    return true;
}

extern "C" bool dual_boot_switch_to_other_app(void)
{
    uint32_t app_count = esp_ota_get_app_partition_count();
    if (app_count < 2u) {
        ESP_LOGW(TAG_DB, "Need >= 2 OTA app partitions to switch (found %u)",
                 (unsigned)app_count);
        return false;
    }

    const esp_partition_t *dest = find_other_app_partition(NULL, 0);
    const esp_partition_t *otadata = find_otadata_partition();
    if (!dest || !otadata) {
        ESP_LOGW(TAG_DB, "No valid alternate OTA app or otadata partition");
        return false;
    }

    uint32_t dest_slot = (dest->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1) ? 1u : 0u;
    if (dest_slot >= app_count) {
        ESP_LOGE(TAG_DB, "Destination slot %u out of range (app_count=%u)",
                 (unsigned)dest_slot, (unsigned)app_count);
        return false;
    }

    if (!verify_app_partition_full(dest)) {
        return false;
    }

    pocketscribe::BootRecord slots[2] = {};
    if (esp_partition_read(otadata, 0, &slots[0], sizeof(slots[0])) != ESP_OK ||
        esp_partition_read(otadata, pocketscribe::kOtaDataSectorSize,
                           &slots[1], sizeof(slots[1])) != ESP_OK) {
        ESP_LOGE(TAG_DB, "Failed to read otadata sectors");
        return false;
    }

    pocketscribe::DualBootPlan plan = {};
    if (!pocketscribe::dual_boot_plan_switch(slots, dest_slot, &plan)) {
        ESP_LOGE(TAG_DB, "Failed to plan otadata switch to slot %u", (unsigned)dest_slot);
        return false;
    }

    pocketscribe::BootRecord verify = {};
    if (esp_partition_erase_range(otadata, plan.target_offset,
                                  pocketscribe::kOtaDataSectorSize) != ESP_OK ||
        esp_partition_write(otadata, plan.target_offset,
                            &plan.next_record, sizeof(plan.next_record)) != ESP_OK ||
        esp_partition_read(otadata, plan.target_offset,
                           &verify, sizeof(verify)) != ESP_OK ||
        memcmp(&verify, &plan.next_record, sizeof(verify)) != 0) {
        ESP_LOGE(TAG_DB, "Failed to write/verify BootRecord at 0x%x",
                 (unsigned)plan.target_offset);
        return false;
    }

    ESP_LOGI(TAG_DB, "Dual-boot next start: %s (sector %u, seq %u)",
             dest->label, (unsigned)plan.target_sector,
             (unsigned)plan.next_record.sequence);
    return true;
}

#else /* !ESP_PLATFORM */

extern "C" bool dual_boot_other_app_present(void)
{
    return false;
}

extern "C" void dual_boot_other_app_label(char *out, size_t out_sz)
{
    if (!out || out_sz == 0) return;
    snprintf(out, out_sz, "Other Firmware");
}

extern "C" bool dual_boot_switch_to_other_app(void)
{
    return false;
}

#endif /* ESP_PLATFORM */
