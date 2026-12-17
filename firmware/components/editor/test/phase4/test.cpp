#include "dual_boot.h"
#include "sleep_stats.h"
#include "project_config.h"
#include "ws_structure.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

using namespace pocketscribe;

static int g_checks = 0;

#define CHECK(cond)                                                            \
    do {                                                                       \
        ++g_checks;                                                            \
        if (!(cond)) {                                                         \
            fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, #cond);  \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static bool write_text(const std::string &path, const std::string &content)
{
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f.write(content.data(), (std::streamsize)content.size());
    return (bool)f;
}

static void rm_rf(const std::string &path)
{
    std::string cmd = "rm -rf \"" + path + "\"";
    (void)system(cmd.c_str());
}

/* ---- 1. Dual-Boot BootRecord CRC32, Header Validation & Slot Switching ---- */

static int test_dual_boot(void)
{
    /* Exact struct size matching esp_ota_select_entry_t */
    CHECK(sizeof(BootRecord) == 32);

    /* Known ESP-IDF ROM esp_rom_crc32_le(UINT32_MAX, {1,0,0,0}, 4) test vector:
     * Verify determinism and distinct CRCs across sequence numbers. */
    uint32_t crc1 = dual_boot_crc32(1u);
    uint32_t crc2 = dual_boot_crc32(2u);
    uint32_t crc3 = dual_boot_crc32(3u);
    CHECK(crc1 != 0u && crc1 != 0xFFFFFFFFu);
    CHECK(crc1 != crc2 && crc2 != crc3 && crc1 != crc3);
    /* Independent IEEE 802.3 reflected CRC32 check for {0x01,0x00,0x00,0x00}
     * with ESP ROM init (~UINT32_MAX = 0) and final ~crc: */
    {
        uint32_t c = 0u;
        const uint8_t b[4] = {1, 0, 0, 0};
        for (int i = 0; i < 4; ++i) {
            c ^= b[i];
            for (int k = 0; k < 8; ++k) {
                c = (c & 1u) ? ((c >> 1) ^ 0xEDB88320u) : (c >> 1);
            }
        }
        CHECK(crc1 == ~c);
    }

    /* Record validation rules */
    BootRecord valid = {};
    valid.sequence = 1u;
    memset(valid.label, 0xFF, sizeof(valid.label));
    valid.state = kOtaStateUndefined;
    valid.crc   = dual_boot_crc32(1u);
    CHECK(dual_boot_record_valid(valid));

    BootRecord bad_seq0 = valid;
    bad_seq0.sequence = 0u;
    bad_seq0.crc = dual_boot_crc32(0u);
    CHECK(!dual_boot_record_valid(bad_seq0));

    BootRecord bad_erased = {};
    memset(&bad_erased, 0xFF, sizeof(bad_erased));
    CHECK(!dual_boot_record_valid(bad_erased));

    BootRecord bad_crc = valid;
    bad_crc.crc ^= 1u;
    CHECK(!dual_boot_record_valid(bad_crc));

    BootRecord bad_invalid = valid;
    bad_invalid.state = kOtaStateInvalid;
    CHECK(!dual_boot_record_valid(bad_invalid));

    BootRecord bad_aborted = valid;
    bad_aborted.state = kOtaStateAborted;
    CHECK(!dual_boot_record_valid(bad_aborted));

    /* ESP32 image header & app name extraction */
    uint8_t head[112];
    memset(head, 0, sizeof(head));
    CHECK(!dual_boot_validate_image_header(nullptr, 112));
    CHECK(!dual_boot_validate_image_header(head, 35));
    CHECK(!dual_boot_validate_image_header(head, sizeof(head)));

    head[0] = kEspImageMagic;
    head[32] = 0x32;
    head[33] = 0x54;
    head[34] = 0xCD;
    head[35] = 0xAB;
    CHECK(dual_boot_validate_image_header(head, sizeof(head)));

    char name[36] = {};
    dual_boot_extract_app_name(head, sizeof(head), name, sizeof(name));
    CHECK(std::string(name) == "Other Firmware");

    memcpy(head + kEspAppNameOffset, "CrossPoint", 10);
    dual_boot_extract_app_name(head, sizeof(head), name, sizeof(name));
    CHECK(std::string(name) == "CrossPoint");

    /* Non-printable bytes in project_name fall back cleanly */
    head[kEspAppNameOffset + 3] = 0x07;
    dual_boot_extract_app_name(head, sizeof(head), name, sizeof(name));
    CHECK(std::string(name) == "Other Firmware");

    /* 32-byte non-NUL-terminated project_name + small out_sz truncation */
    memset(head + kEspAppNameOffset, 'A', kEspAppNameMaxLen);
    dual_boot_extract_app_name(head, sizeof(head), name, sizeof(name));
    CHECK(std::string(name) == std::string(32, 'A'));
    char small_name[8] = {};
    dual_boot_extract_app_name(head, sizeof(head), small_name, sizeof(small_name));
    CHECK(std::string(small_name) == "AAAAAAA");

    /* End-to-end 2-sector otadata ping-pong switching (blank -> ota_1 -> ota_0 -> ota_1 -> ota_0) */
    uint8_t otadata[kOtaDataTotalSize];
    memset(otadata, 0xFF, sizeof(otadata));

    DualBootPlan plan = {};
    /* Blank otadata -> switch to ota_1 (dest_slot = 1): seq 2 in sector 0 */
    CHECK(dual_boot_apply_switch_mem(otadata, 1u, &plan));
    CHECK(plan.active_sector == -1);
    CHECK(plan.target_sector == 0u);
    CHECK(plan.target_offset == 0u);
    CHECK(plan.next_record.sequence == 2u);
    CHECK(((plan.next_record.sequence - 1u) % 2u) == 1u);
    CHECK(plan.next_record.state == kOtaStateUndefined);
    CHECK(plan.next_record.crc == dual_boot_crc32(2u));

    /* Switch back to ota_0 (dest_slot = 0): seq 3 in sector 1 (preserving sector 0!) */
    CHECK(dual_boot_apply_switch_mem(otadata, 0u, &plan));
    CHECK(plan.active_sector == 0);
    CHECK(plan.target_sector == 1u);
    CHECK(plan.target_offset == kOtaDataSectorSize);
    CHECK(plan.next_record.sequence == 3u);
    CHECK(((plan.next_record.sequence - 1u) % 2u) == 0u);

    /* Verify sector 0 still holds sequence 2 intact */
    BootRecord s0 = {};
    memcpy(&s0, otadata, sizeof(s0));
    CHECK(s0.sequence == 2u && dual_boot_record_valid(s0));

    /* Switch to ota_1 again: seq 4 in sector 0 */
    CHECK(dual_boot_apply_switch_mem(otadata, 1u, &plan));
    CHECK(plan.active_sector == 1);
    CHECK(plan.target_sector == 0u);
    CHECK(plan.next_record.sequence == 4u);
    CHECK(((plan.next_record.sequence - 1u) % 2u) == 1u);

    /* Requesting same slot ota_1 again skips seq 5 and writes seq 6 in sector 1 */
    CHECK(dual_boot_apply_switch_mem(otadata, 1u, &plan));
    CHECK(plan.active_sector == 0);
    CHECK(plan.target_sector == 1u);
    CHECK(plan.next_record.sequence == 6u);
    CHECK(((plan.next_record.sequence - 1u) % 2u) == 1u);

    /* Power-cut / corrupt newer sector recovery: corrupt sector 1 CRC, verify sector 0 (seq 4) wins */
    otadata[kOtaDataSectorSize + 31] ^= 0xFFu;
    CHECK(dual_boot_apply_switch_mem(otadata, 0u, &plan));
    CHECK(plan.active_sector == 0);
    CHECK(plan.active_sequence == 4u);
    CHECK(plan.target_sector == 1u);
    CHECK(plan.next_record.sequence == 5u);

    /* Overflow & invalid dest_slot rejection */
    BootRecord overflow_slots[2] = {};
    memset(overflow_slots, 0xFF, sizeof(overflow_slots));
    overflow_slots[0].sequence = 0xFFFFFFFDu;
    overflow_slots[0].state    = kOtaStateUndefined;
    overflow_slots[0].crc      = dual_boot_crc32(0xFFFFFFFDu);
    CHECK(!dual_boot_plan_switch(overflow_slots, 0u, &plan));
    CHECK(!dual_boot_plan_switch(overflow_slots, 2u, &plan));

    return 0;
}

/* ---- 2. Sleep Stats Screen Data Collection & 1-Bit Framebuffer Renderer ---- */

struct MockFramebuffer {
    int                  w = 0;
    int                  h = 0;
    std::vector<uint8_t> pixels;
    int                  clear_calls = 0;
    uint8_t              last_clear  = 0;
    int                  oob_writes  = 0;

    MockFramebuffer(int width, int height)
        : w(width), h(height), pixels((size_t)(width * height), 0x00) {}

    static void clear_cb(uint8_t color, void *ctx)
    {
        auto *fb = (MockFramebuffer *)ctx;
        fb->clear_calls++;
        fb->last_clear = color;
        std::fill(fb->pixels.begin(), fb->pixels.end(), color);
    }

    static void pixel_cb(uint16_t x, uint16_t y, uint8_t color, void *ctx)
    {
        auto *fb = (MockFramebuffer *)ctx;
        if ((int)x >= fb->w || (int)y >= fb->h) {
            fb->oob_writes++;
            return;
        }
        fb->pixels[(size_t)y * (size_t)fb->w + (size_t)x] = color;
    }

    size_t count_black() const
    {
        size_t n = 0;
        for (uint8_t p : pixels) {
            if (p == 0x00) ++n;
        }
        return n;
    }
};

static int test_sleep_stats(void)
{
    /* Number formatting */
    CHECK(sleep_stats_format_number(0) == "0");
    CHECK(sleep_stats_format_number(42) == "42");
    CHECK(sleep_stats_format_number(999) == "999");
    CHECK(sleep_stats_format_number(1000) == "1,000");
    CHECK(sleep_stats_format_number(14280) == "14,280");
    CHECK(sleep_stats_format_number(1234567) == "1,234,567");

    /* Create temporary project with config.json + index.json */
    char tmpl[] = "/tmp/ps_phase4_XXXXXX";
    char *dir = mkdtemp(tmpl);
    CHECK(dir != nullptr);
    std::string root(dir);

    ProjectConfig cfg;
    cfg.label = "Sample Novel";
    cfg.manuscript_folder = "Manuscript";
    CHECK(project_config_save(root, cfg));

    ProjectIndex idx;
    IndexEntry e1;
    e1.title = "The Letter";
    e1.words = 1200;
    e1.target = 2000;
    e1.status = "draft";
    idx.entries["Manuscript/01_The_Letter.md"] = e1;

    IndexEntry e2;
    e2.title = "The Harbor";
    e2.words = 2400;
    e2.target = 3000;
    e2.status = "revise";
    idx.entries["Manuscript/02_The_Harbor.md"] = e2;

    IndexEntry e3;
    e3.title = "Epilogue";
    e3.words = 1800;
    e3.target = 5000;
    e3.status = "done";
    idx.entries["Manuscript/03_Epilogue.md"] = e3;

    CHECK(index_save(root, idx));

    SleepStatsData stats = sleep_stats_collect(root, "SampleNovelFolder",
                                               "Manuscript/01_The_Letter.md", 84);
    CHECK(stats.project_label == "Sample Novel");
    CHECK(stats.project_words == 5400);
    CHECK(stats.project_target == 10000);
    CHECK(stats.scene_count == 3);
    CHECK(stats.draft_count == 1);
    CHECK(stats.revise_count == 1);
    CHECK(stats.done_count == 1);
    CHECK(stats.active_scene == "The Letter");
    CHECK(stats.active_scene_words == 1200);
    CHECK(stats.active_scene_target == 2000);
    CHECK(stats.battery_pct == 84);

    /* Landscape 800x480 render: white background (>90%), crisp ink, zero OOB */
    MockFramebuffer fb_land(800, 480);
    sleep_stats_render(stats, 800, 480,
                       MockFramebuffer::clear_cb, MockFramebuffer::pixel_cb, &fb_land);
    CHECK(fb_land.clear_calls == 1);
    CHECK(fb_land.last_clear == 0xFF);
    CHECK(fb_land.oob_writes == 0);
    size_t land_black = fb_land.count_black();
    CHECK(land_black > 1000);
    CHECK((double)(fb_land.pixels.size() - land_black) / (double)fb_land.pixels.size() > 0.90);

    /* Portrait 480x800 render: white background (>90%), crisp ink, zero OOB */
    MockFramebuffer fb_port(480, 800);
    sleep_stats_render(stats, 480, 800,
                       MockFramebuffer::clear_cb, MockFramebuffer::pixel_cb, &fb_port, 0);
    CHECK(fb_port.clear_calls == 1);
    CHECK(fb_port.last_clear == 0xFF);
    CHECK(fb_port.oob_writes == 0);
    size_t port_black = fb_port.count_black();
    CHECK(port_black > 1000);
    CHECK((double)(fb_port.pixels.size() - port_black) / (double)fb_port.pixels.size() > 0.90);

    /* Exact coordinate mapping for 0 / 90 / 180 / 270 degrees (matching lvgl_port.cpp) */
    uint16_t mx = 0, my = 0;
    CHECK(sleep_stats_map_pixel(10, 20, 800, 480, 0, &mx, &my) && mx == 10 && my == 20);
    CHECK(sleep_stats_map_pixel(10, 20, 800, 480, 90, &mx, &my) && mx == 779 && my == 10);
    CHECK(sleep_stats_map_pixel(10, 20, 800, 480, 180, &mx, &my) && mx == 789 && my == 459);
    CHECK(sleep_stats_map_pixel(10, 20, 800, 480, 270, &mx, &my) && mx == 20 && my == 469);
    /* OOB logical coordinates rejected cleanly */
    CHECK(!sleep_stats_map_pixel(480, 0, 800, 480, 270, &mx, &my));
    CHECK(!sleep_stats_map_pixel(0, 800, 800, 480, 90, &mx, &my));

    /* Full rotated renders on physical 800x480 panel (90, 180, 270 degrees) */
    for (int rot : {90, 180, 270}) {
        MockFramebuffer fb_rot(800, 480);
        sleep_stats_render(stats, 800, 480,
                           MockFramebuffer::clear_cb, MockFramebuffer::pixel_cb,
                           &fb_rot, rot);
        CHECK(fb_rot.clear_calls == 1);
        CHECK(fb_rot.last_clear == 0xFF);
        CHECK(fb_rot.oob_writes == 0);
        size_t b = fb_rot.count_black();
        CHECK(b > 1000);
        CHECK((double)(fb_rot.pixels.size() - b) / (double)fb_rot.pixels.size() > 0.90);
    }

    /* Margin-shrunk logical bounds (e.g. 780x460 with 10px margins) at 270 deg */
    {
        MockFramebuffer fb_margin(780, 460);
        sleep_stats_render(stats, 780, 460,
                           MockFramebuffer::clear_cb, MockFramebuffer::pixel_cb,
                           &fb_margin, 270);
        CHECK(fb_margin.oob_writes == 0 && fb_margin.count_black() > 1000);
    }

    /* >100% target clamping & long project/scene title truncation */
    {
        SleepStatsData over = stats;
        over.project_words = 150000;
        over.project_target = 50000;
        over.project_label = "An Extremely Long Novel Title That Must Truncate Cleanly On Small Displays";
        over.active_scene  = "Chapter Forty-Two: An Equally Long Scene Subtitle That Exceeds Line Width";
        MockFramebuffer fb_over(480, 800);
        sleep_stats_render(over, 480, 800,
                           MockFramebuffer::clear_cb, MockFramebuffer::pixel_cb,
                           &fb_over, 0);
        CHECK(fb_over.oob_writes == 0 && fb_over.count_black() > 1000);
    }

    /* Existing project directory with corrupt/truncated config.json & index.json */
    {
        char ctmpl[] = "/tmp/ps_phase4_corrupt_XXXXXX";
        char *cdir = mkdtemp(ctmpl);
        CHECK(cdir != nullptr);
        std::string croot(cdir);
        CHECK(mkdir((croot + "/.pocketscribe").c_str(), 0755) == 0);
        CHECK(write_text(croot + "/.pocketscribe/config.json", "{ \"label\": \"unterminated"));
        CHECK(write_text(croot + "/.pocketscribe/index.json", "{ broken json [[["));

        SleepStatsData corrupt = sleep_stats_collect(croot, "FallbackName", "missing.md", 42);
        CHECK(corrupt.project_label == "FallbackName");
        CHECK(corrupt.scene_count == 0);
        CHECK(corrupt.project_words == 0);
        CHECK(corrupt.active_scene == "missing");
        CHECK(corrupt.battery_pct == 42);

        MockFramebuffer fb_corrupt(800, 480);
        sleep_stats_render(corrupt, 800, 480,
                           MockFramebuffer::clear_cb, MockFramebuffer::pixel_cb,
                           &fb_corrupt, 0);
        CHECK(fb_corrupt.oob_writes == 0 && fb_corrupt.count_black() > 200);
        rm_rf(croot);
    }

    /* Missing / corrupt project fallback & out-of-range battery */
    SleepStatsData empty = sleep_stats_collect("/tmp/does_not_exist_ps_phase4", "", "", 150);
    CHECK(empty.project_label.empty());
    CHECK(empty.scene_count == 0);
    CHECK(empty.battery_pct == -1);

    MockFramebuffer fb_empty(800, 480);
    sleep_stats_render(empty, 800, 480,
                       MockFramebuffer::clear_cb, MockFramebuffer::pixel_cb, &fb_empty);
    CHECK(fb_empty.clear_calls == 1 && fb_empty.oob_writes == 0);
    CHECK(fb_empty.count_black() > 200);

    /* Tiny / degenerate canvas bounds safety */
    MockFramebuffer fb_tiny(64, 48);
    sleep_stats_render(stats, 64, 48,
                       MockFramebuffer::clear_cb, MockFramebuffer::pixel_cb, &fb_tiny);
    CHECK(fb_tiny.oob_writes == 0);
    sleep_stats_render(stats, 0, 0,
                       MockFramebuffer::clear_cb, MockFramebuffer::pixel_cb, &fb_tiny);

    /* Folder target fallback from ws-structure.md when scene targets are 0 */
    idx.entries["Manuscript/01_The_Letter.md"].target = 0;
    idx.entries["Manuscript/02_The_Harbor.md"].target = 0;
    idx.entries["Manuscript/03_Epilogue.md"].target   = 0;
    CHECK(index_save(root, idx));
    CHECK(write_text(root + "/ws-structure.md",
                     "<!-- wordsmith:structure:start -->\n"
                     "### targets: folders\n"
                     "- Manuscript — target: 50000\n"
                     "<!-- wordsmith:structure:end -->\n"));
    SleepStatsData ws_fallback = sleep_stats_collect(root, "SampleNovelFolder", "", 50);
    CHECK(ws_fallback.project_target == 50000);

    /* ---- RD-014 / BL-014: Word-Smith/ws-history.md & Session Telemetry ---- */
    {
        char vtmpl[] = "/tmp/ps_phase4_vault_XXXXXX";
        char *vdir = mkdtemp(vtmpl);
        CHECK(vdir != nullptr);
        std::string vroot(vdir);
        std::string proj = vroot + "/Sample Novel";
        std::string ms   = proj + "/Manuscript";
        std::string wsdir = vroot + "/Word-Smith";
        CHECK(mkdir(proj.c_str(), 0755) == 0);
        CHECK(mkdir(ms.c_str(), 0755) == 0);
        CHECK(mkdir(wsdir.c_str(), 0755) == 0);

        /* Pure .md fallback when ws-history.md is absent */
        bool hist_exists = true;
        sleep_stats_find_history_file(proj, &hist_exists);
        CHECK(!hist_exists);

        /* Create initial scene with 5 words */
        CHECK(write_text(ms + "/Ch1.md", "one two three four five\n"));
        ProjectIndex pidx;
        IndexEntry pe;
        pe.words = 5;
        pe.target = 1000;
        pe.status = "draft";
        pidx.entries["Manuscript/Ch1.md"] = pe;
        CHECK(index_save(proj, pidx));

        /* First commit initializes baseline without creating ws-history.md */
        SleepStatsData s0 = sleep_stats_commit_session(proj, "Sample Novel",
                                                       "Manuscript/Ch1.md", 90, "2026-08-12");
        CHECK(!s0.has_history);
        CHECK(!s0.has_session_delta);
        sleep_stats_find_history_file(proj, &hist_exists);
        CHECK(!hist_exists);

        /* Add sibling /Word-Smith/ws-history.md with outside notes & By note section */
        const std::string hist_path = wsdir + "/ws-history.md";
        CHECK(write_text(hist_path,
            "# My Writing Log\n\n"
            "<!-- wordsmith:history:start -->\n"
            "### 2026 — 2 days, +700 net\n\n"
            "| Date | Added | Deleted | Net |\n"
            "| --- | ---: | ---: | ---: |\n"
            "| 2026-08-11 | 400 | 0 | 400 |\n"
            "| 2026-08-10 | 350 | 50 | 300 |\n\n"
            "### By note\n\n"
            "| Date | Note | Added | Deleted | Net |\n"
            "| --- | --- | ---: | ---: | ---: |\n"
            "| 2026-08-11 | Sample Novel/Manuscript/Ch1.md | 400 | 0 | 400 |\n"
            "<!-- wordsmith:history:end -->\n"
            "\nFooter note outside markers.\n"));

        std::string found_hist = sleep_stats_find_history_file(proj, &hist_exists);
        CHECK(hist_exists);
        CHECK(found_hist == hist_path);

        /* Read-only collect on 2026-08-12 morning (today empty, yesterday active -> streak=2) */
        SleepStatsData morning = sleep_stats_collect(proj, "Sample Novel",
                                                     "Manuscript/Ch1.md", 88, "2026-08-12");
        CHECK(morning.has_history);
        CHECK(!morning.has_today);
        CHECK(morning.streak_days == 2);
        CHECK(morning.total_active_days == 2);

        /* Offline fallback (empty today_ymd) still computes streak from latest active day */
        SleepStatsData offline = sleep_stats_collect(proj, "Sample Novel",
                                                     "Manuscript/Ch1.md", 88, "");
        CHECK(offline.has_history);
        CHECK(!offline.has_today);
        CHECK(offline.streak_days == 2);

        /* Draft +6 words in Ch1.md and commit session on 2026-08-12 */
        CHECK(write_text(ms + "/Ch1.md",
                         "one two three four five six seven eight nine ten eleven\n"));
        SleepStatsData drafted = sleep_stats_commit_session(proj, "Sample Novel",
                                                            "Manuscript/Ch1.md", 87, "2026-08-12");
        CHECK(drafted.has_history);
        CHECK(drafted.has_session_delta);
        CHECK(drafted.session_delta == 6);
        CHECK(drafted.has_today);
        CHECK(drafted.today_added == 6);
        CHECK(drafted.today_net == 6);
        CHECK(drafted.streak_days == 3);
        CHECK(drafted.total_active_days == 3);

        /* Verify ws-history.md preserved outside text and ### By note verbatim */
        std::ifstream hf(hist_path);
        std::string updated_hist((std::istreambuf_iterator<char>(hf)),
                                 std::istreambuf_iterator<char>());
        CHECK(updated_hist.find("# My Writing Log") != std::string::npos);
        CHECK(updated_hist.find("Footer note outside markers.") != std::string::npos);
        CHECK(updated_hist.find("### By note") != std::string::npos);
        CHECK(updated_hist.find("| 2026-08-11 | Sample Novel/Manuscript/Ch1.md | 400 | 0 | 400 |") != std::string::npos);
        CHECK(updated_hist.find("| 2026-08-12 | 6 | 0 | 6 |") != std::string::npos);

        /* Offline commit (no valid clock) must NOT write 1970-01-01 into ws-history.md */
        CHECK(write_text(ms + "/Ch1.md", "one two\n"));
        SleepStatsData off_commit = sleep_stats_commit_session(proj, "Sample Novel",
                                                               "Manuscript/Ch1.md", 86, "");
        CHECK(off_commit.session_delta == -9);
        std::ifstream hf2(hist_path);
        std::string after_off((std::istreambuf_iterator<char>(hf2)),
                              std::istreambuf_iterator<char>());
        CHECK(after_off.find("1970-01-01") == std::string::npos);

        /* Extended stats render cleanly on 800x480 landscape & 480x800 portrait (>90% white) */
        MockFramebuffer fb_ext_land(800, 480);
        sleep_stats_render(drafted, 800, 480,
                           MockFramebuffer::clear_cb, MockFramebuffer::pixel_cb, &fb_ext_land);
        CHECK(fb_ext_land.oob_writes == 0);
        size_t b_land = fb_ext_land.count_black();
        CHECK(b_land > 1000);
        CHECK((double)(fb_ext_land.pixels.size() - b_land) / (double)fb_ext_land.pixels.size() > 0.90);

        MockFramebuffer fb_ext_port(480, 800);
        sleep_stats_render(drafted, 480, 800,
                           MockFramebuffer::clear_cb, MockFramebuffer::pixel_cb, &fb_ext_port);
        CHECK(fb_ext_port.oob_writes == 0);
        size_t b_port = fb_ext_port.count_black();
        CHECK(b_port > 1000);
        CHECK((double)(fb_ext_port.pixels.size() - b_port) / (double)fb_ext_port.pixels.size() > 0.90);

        rm_rf(vroot);
    }

    rm_rf(root);
    return 0;
}

/* ---- 3. CrossPoint-Aligned Partition Table Verification (BL-004) ---- */

static int verify_partition_csv(const std::string &path)
{
    std::ifstream f(path);
    CHECK((bool)f);

    bool saw_nvs = false, saw_ota = false, saw_ota0 = false, saw_ota1 = false;
    bool saw_spiffs = false, saw_core = false;

    std::string line;
    while (std::getline(f, line)) {
        size_t hash = line.find('#');
        if (hash != std::string::npos) line.resize(hash);
        if (line.find_first_not_of(" \t\r\n") == std::string::npos) continue;

        std::vector<std::string> cols;
        std::stringstream ss(line);
        std::string item;
        while (std::getline(ss, item, ',')) {
            size_t a = item.find_first_not_of(" \t\r\n");
            size_t b = item.find_last_not_of(" \t\r\n");
            cols.push_back(a == std::string::npos ? "" : item.substr(a, b - a + 1));
        }
        CHECK(cols.size() >= 5);
        uint32_t off = (uint32_t)strtoul(cols[3].c_str(), nullptr, 0);
        uint32_t sz  = (uint32_t)strtoul(cols[4].c_str(), nullptr, 0);

        if (cols[2] == "nvs") {
            CHECK(off == 0x9000u && sz == 0x5000u);
            saw_nvs = true;
        } else if (cols[2] == "ota") {
            CHECK(off == 0xE000u && sz == 0x2000u);
            saw_ota = true;
        } else if (cols[2] == "ota_0") {
            CHECK(off == 0x10000u && sz == 0x640000u);
            saw_ota0 = true;
        } else if (cols[2] == "ota_1") {
            CHECK(off == 0x650000u && sz == 0x640000u);
            saw_ota1 = true;
        } else if (cols[2] == "spiffs") {
            CHECK(off == 0xC90000u && sz == 0x360000u);
            saw_spiffs = true;
        } else if (cols[2] == "coredump") {
            CHECK(off == 0xFF0000u && sz == 0x10000u);
            saw_core = true;
        }
    }

    CHECK(saw_nvs && saw_ota && saw_ota0 && saw_ota1 && saw_spiffs && saw_core);
    return 0;
}

int main(void)
{
    if (test_dual_boot() != 0) return 1;
    if (test_sleep_stats() != 0) return 1;
    if (verify_partition_csv("../../../../partitions_xteink_x4_classic.csv") != 0) return 1;
    if (verify_partition_csv("../../../../partitions_dual.csv") != 0) return 1;

    printf("phase4_test: PASS (%d checks)\n", g_checks);
    return 0;
}
