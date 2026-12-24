#pragma once

/* dual_boot.h -- Safe direct BootRecord otadata slot switcher (US-014 / BL-004).
 *
 * Ports CrossPoint Reader / XType's direct otadata switching method
 * (https://github.com/arussellturner/XType, src/Hw.cpp) so PocketScribe and CrossPoint/CrossInk
 * switch cleanly between ota_0 (0x10000) and ota_1 (0x650000) on the 16 MB
 * dual-boot table (otadata at 0xE000) without triggering ESP-IDF rollback loops
 * or image verification failures.
 *
 * Pure BootRecord math, CRC32, image-header checks, and in-memory 2-sector
 * simulation compile on all platforms (ESP-IDF, Linux, WASM, host ASan/UBSan).
 * Flash partition I/O is compiled only when ESP_PLATFORM is defined.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
namespace pocketscribe {

static constexpr uint32_t kOtaDataSectorSize = 4096u;
static constexpr uint32_t kOtaDataTotalSize  = 2u * kOtaDataSectorSize;
static constexpr uint32_t kOtaStateInvalid   = 3u;
static constexpr uint32_t kOtaStateAborted   = 4u;
static constexpr uint32_t kOtaStateUndefined = 0xFFFFFFFFu; /* use it, nothing to verify */

static constexpr uint8_t  kEspImageMagic     = 0xE9u;
static constexpr uint32_t kEspAppDescMagic   = 0xABCD5432u;
static constexpr size_t   kEspAppDescOffset  = 32u; /* 24B image hdr + 8B segment hdr */
static constexpr size_t   kEspAppNameOffset  = kEspAppDescOffset + 48u; /* project_name[32] */
static constexpr size_t   kEspAppNameMaxLen  = 32u;

/* Exact 32-byte layout of ESP-IDF bootloader's esp_ota_select_entry_t. */
struct BootRecord {
    uint32_t sequence;
    uint8_t  label[20];
    uint32_t state;
    uint32_t crc;
};
static_assert(sizeof(BootRecord) == 32,
              "BootRecord must match esp_ota_select_entry_t (32 bytes)");

struct DualBootPlan {
    int        active_sector;   /* 0, 1, or -1 if neither sector had a valid record */
    uint32_t   active_sequence; /* 0 if active_sector < 0 */
    uint32_t   target_sector;   /* 0 or 1 (inactive sector, preserving active on power cut) */
    uint32_t   target_offset;   /* target_sector * kOtaDataSectorSize */
    BootRecord next_record;     /* ready to write at target_offset */
};

/* Matches esp_rom_crc32_le(UINT32_MAX, (const uint8_t *)&sequence_le, 4). */
uint32_t dual_boot_crc32(uint32_t sequence);

/* True when rec has a valid sequence (1..0xFFFFFFFE), matching CRC, and is not
 * INVALID (3) or ABORTED (4). */
bool dual_boot_record_valid(const BootRecord &rec);

/* Pick the valid sector (0 or 1) with the highest sequence number.
 * Returns -1 and sets *out_active_seq = 0 if neither sector is valid. */
int dual_boot_select_active_sector(const BootRecord slots[2],
                                   uint32_t *out_active_seq);

/* Check that head (at least 36 bytes from offset 0 of an OTA app slot) starts
 * with ESP image magic 0xE9 and esp_app_desc_t magic 0xABCD5432 at offset 32. */
bool dual_boot_validate_image_header(const uint8_t *head, size_t len);

/* Extract a clean printable project_name from an ESP app header (>= 112 bytes),
 * falling back to "Other Firmware" if unavailable or non-printable. */
void dual_boot_extract_app_name(const uint8_t *head, size_t len,
                                char *out, size_t out_sz);

/* Plan the next otadata write to boot dest_slot (0 = ota_0, 1 = ota_1).
 * Returns false if dest_slot > 1 or sequence would overflow 0xFFFFFFFE. */
bool dual_boot_plan_switch(const BootRecord slots[2],
                           uint32_t dest_slot,
                           DualBootPlan *out_plan);

/* Apply a planned switch directly to an 8 KB in-memory otadata buffer
 * (erases target 4 KB sector to 0xFF, writes 32-byte BootRecord, verifies
 * read-back). Useful for host ASan/UBSan tests. */
bool dual_boot_apply_switch_mem(uint8_t otadata_buf[kOtaDataTotalSize],
                                uint32_t dest_slot,
                                DualBootPlan *out_plan);

/* ---- Power-loss-safe dual-boot OTA manifest & header-last planner (RD-020) ---- */
static constexpr uint32_t kOtaAppSlotMaxBytes = 0x640000u; /* 6.25 MB */
static constexpr uint32_t kOtaHeaderHoldBytes = 0x100u;    /* 256 B header written last */

struct OtaImageManifest {
    const char *url;        /* must be https:// with no embedded credentials */
    const char *sha256_hex; /* exact 64-char lowercase hex SHA-256 digest */
    uint32_t    size_bytes; /* 257..0x640000 (CrossPoint-compatible OTA slot) */
    uint32_t    dest_slot;  /* 0 (ota_0) or 1 (ota_1); must != running_slot */
};

struct OtaWritePlan {
    uint32_t dest_slot;
    uint32_t body_offset;   /* kOtaHeaderHoldBytes (0x100) */
    uint32_t body_len;      /* size_bytes - kOtaHeaderHoldBytes */
    uint32_t header_offset; /* 0x0 (committed strictly AFTER full SHA-256 verify) */
    uint32_t header_len;    /* kOtaHeaderHoldBytes (0x100) */
};

/* True when hex is exactly 64 lowercase hexadecimal characters. */
bool ota_verify_sha256_hex(const char *hex);

/* Validate HTTPS URL (no embedded user:pass@), SHA-256 digest, OTA slot size
 * budget (<= 0x640000), and inactive-slot invariant (dest_slot != running_slot). */
bool ota_validate_manifest(const OtaImageManifest &manifest,
                           uint32_t running_slot,
                           const char **err_out = nullptr);

/* Plan power-loss-safe header-last write into the inactive OTA slot. */
bool ota_plan_header_last_write(const OtaImageManifest &manifest,
                                uint32_t running_slot,
                                OtaWritePlan *out_plan,
                                const char **err_out = nullptr);

} /* namespace pocketscribe */
#endif /* __cplusplus */

#ifdef __cplusplus
extern "C" {
#endif

/* True on ESP32 hardware when a dual-OTA partition table with >= 8 KB otadata
 * is present and the alternate app slot (ota_0 <-> ota_1) contains a valid
 * ESP32 application image. Always false on non-ESP host/WASM builds. */
bool dual_boot_other_app_present(void);

/* Fill out with the alternate firmware's project_name (e.g. "CrossPoint") or
 * "Other Firmware" if unknown. Safe to call on all platforms. */
void dual_boot_other_app_label(char *out, size_t out_sz);

/* Write the next BootRecord into the inactive otadata sector and verify it.
 * Does NOT restart the chip; caller should save open documents, tear down SD,
 * and call esp_restart(). Returns true on verified flash write. */
bool dual_boot_switch_to_other_app(void);

#ifdef __cplusplus
}
#endif
