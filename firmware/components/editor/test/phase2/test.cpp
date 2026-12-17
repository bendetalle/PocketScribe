/* Host ASan/UBSan test suite for Phase 2 (RD-002):
 *   - US-005: Project Homescreen & Selective Sync Toggle (.pocketscribe/config.json)
 *   - US-006: Modal Folder/File Binder (Alt+B) with arbitrary depth & ws-structure.md order
 *   - US-007: Scene Outliner (Alt+O) with Alt+Up/Down atomic reordering, inline synopsis & flag edits
 *   - US-008: Instant Tab / Alt+B / Alt+O context-preserving navigation & 800x480 / 480x800 rendering
 */

#include "project_config.h"
#include "binder_ui.h"
#include "outliner_ui.h"
#include "pocketscribe_nav.h"
#include "frontmatter.h"
#include "ws_structure.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

using namespace pocketscribe;

static void mkdir_p(const std::string &path)
{
    std::string cur;
    for (size_t i = 0; i < path.size(); i++) {
        cur.push_back(path[i]);
        if (path[i] == '/' && cur.size() > 1) {
            mkdir(cur.c_str(), 0755);
        }
    }
    mkdir(path.c_str(), 0755);
}

static void write_file(const std::string &path, const std::string &content)
{
    size_t slash = path.rfind('/');
    if (slash != std::string::npos) {
        mkdir_p(path.substr(0, slash));
    }
    FILE *f = fopen(path.c_str(), "wb");
    assert(f != nullptr);
    if (!content.empty()) {
        assert(fwrite(content.data(), 1, content.size(), f) == content.size());
    }
    assert(fclose(f) == 0);
}

static std::string read_file(const std::string &path)
{
    FILE *f = fopen(path.c_str(), "rb");
    assert(f != nullptr);
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    std::string s((size_t)sz, '\0');
    if (sz > 0) assert(fread(&s[0], 1, (size_t)sz, f) == (size_t)sz);
    fclose(f);
    return s;
}

static void test_us005_project_config_and_homescreen(const std::string &sd_root)
{
    std::string novel = sd_root + "/MyNovel";
    std::string archive = sd_root + "/OldDrafts";
    std::string corrupt = sd_root + "/CorruptProj";
    mkdir_p(novel + "/Manuscript/01_Act_One");
    mkdir_p(novel + "/Research/Characters");
    mkdir_p(archive);
    mkdir_p(corrupt + "/.pocketscribe");

    write_file(novel + "/Manuscript/01_Act_One/The_Arrival.md",
               "---\nsynopsis: Elena arrives at the station.\n---\n\nOne two three four five.\n");
    write_file(novel + "/Manuscript/01_Act_One/The_Letter.md",
               "---\nsynopsis: She reads the forged telegram.\n---\n\nSix seven eight.\n");
    write_file(novel + "/Research/Characters/Elena.md",
               "Elena Brandt, telegraph clerk.\n");
    write_file(archive + "/Sketch.md", "A quick sketch.\n");

    /* Malformed JSON must fall back cleanly to defaults without crashing. */
    write_file(corrupt + "/.pocketscribe/config.json", "{ broken json !!!");
    ProjectConfig cdef = project_config_load(corrupt);
    assert(cdef.sync_enabled == true);
    assert(cdef.manuscript_folder.empty());

    /* Custom label + manuscript_folder persisted atomically. */
    ProjectConfig cfg;
    cfg.sync_enabled = true;
    cfg.label = "My Novel (Draft 2)";
    cfg.manuscript_folder = "Manuscript/01_Act_One";
    assert(project_config_save(novel, cfg));
    ProjectConfig loaded = project_config_load(novel);
    assert(loaded.sync_enabled == true);
    assert(loaded.label == "My Novel (Draft 2)");
    assert(loaded.manuscript_folder == "Manuscript/01_Act_One");

    /* Build index for MyNovel so word counts show on Homescreen. */
    ProjectIndex idx;
    index_refresh(novel, idx);
    assert(index_save(novel, idx));

    HomeScreenModel home;
    home.refresh(sd_root, "MyNovel");
    assert(home.rows().size() == 3);
    assert(home.selected() != nullptr);
    assert(home.selected()->name == "MyNovel");
    assert(home.selected()->label == "My Novel (Draft 2)");
    assert(home.selected()->doc_count == 3);
    assert(home.selected()->total_words == 12); /* 5 + 3 + 4 */
    assert(home.selected()->sync_enabled == true);

    /* Toggle selective sync and verify persistence on disk. */
    assert(home.toggle_selected_sync());
    assert(home.selected()->sync_enabled == false);
    assert(project_config_load(novel).sync_enabled == false);

    /* Landscape & portrait row formatting. */
    std::string row_land = HomeScreenModel::format_row(*home.selected(), true, 58);
    assert(row_land.find("[SYNC: OFF]") != std::string::npos);
    assert(row_land.find("My Novel (Draft 2)") != std::string::npos);
    std::string row_port = HomeScreenModel::format_row(*home.selected(), true, 34);
    assert(row_port.find("[OFF]") != std::string::npos);

    /* Toggle back on for clean state. */
    assert(home.toggle_selected_sync());
    assert(project_config_load(novel).sync_enabled == true);
}

static void test_us006_modal_binder(const std::string &sd_root)
{
    std::string proj = sd_root + "/Sample Novel";
    mkdir_p(proj + "/Manuscript");
    mkdir_p(proj + "/Research/Characters");

    write_file(proj + "/Manuscript/Test 2.md",
               "---\nsynopsis: Second scene.\n---\n\nAlpha beta gamma delta.\n");
    write_file(proj + "/Manuscript/Test 1.md",
               "---\nsynopsis: First scene.\n---\n\nOne two.\n");
    write_file(proj + "/Manuscript/Zeta Unlisted.md",
               "Unlisted scene text.\n");
    write_file(proj + "/Research/Characters/Elena.md",
               "Elena notes here.\n");

    /* Word-Smith structure with spaces, reverse order (Test 2 before Test 1),
     * and an untouched user section to verify preservation. */
    std::string ws =
        "User notes before marker\n"
        "<!-- wordsmith:structure:start -->\n"
        "### order: Sample Novel\n"
        "- Sample Novel/Manuscript\n"
        "- Sample Novel/Research\n"
        "\n"
        "### order: Sample Novel/Manuscript\n"
        "- Sample Novel/Manuscript/Test 2.md\n"
        "- Sample Novel/Manuscript/Test 1.md\n"
        "\n"
        "### goals: notes\n"
        "- Sample Novel/Manuscript/Test 2.md — 2000 | draft\n"
        "- Sample Novel/Manuscript/Test 1.md — 1500 | revise\n"
        "\n"
        "### targets: folders\n"
        "- Sample Novel/Manuscript — 10000\n"
        "\n"
        "### columns: user\n"
        "- synopsis\n"
        "<!-- wordsmith:structure:end -->\n";
    write_file(proj + "/ws-structure.md", ws);

    BinderModel binder;
    binder.load(proj, "Sample Novel", "Manuscript/Test 1.md");
    assert(!binder.empty());
    /* Total words: 4 (Test 2) + 2 (Test 1) + 3 (Zeta) + 3 (Elena) = 12 */
    assert(binder.total_words() == 12);

    /* Active file's parent ("Manuscript") is auto-expanded and cursor is on Test 1. */
    assert(binder.selected() != nullptr);
    assert(binder.selected()->rel_path == "Manuscript/Test 1.md");

    /* Verify Word-Smith order: Test 2 comes before Test 1, and Zeta Unlisted comes last. */
    int idx_t2 = -1, idx_t1 = -1, idx_zeta = -1, idx_ms = -1;
    for (size_t i = 0; i < binder.rows().size(); i++) {
        const auto &r = binder.rows()[i];
        if (r.rel_path == "Manuscript") idx_ms = (int)i;
        if (r.rel_path == "Manuscript/Test 2.md") idx_t2 = (int)i;
        if (r.rel_path == "Manuscript/Test 1.md") idx_t1 = (int)i;
        if (r.rel_path == "Manuscript/Zeta Unlisted.md") idx_zeta = (int)i;
    }
    assert(idx_ms == 0);
    assert(binder.rows()[(size_t)idx_ms].words == 9); /* 4 + 2 + 3 */
    assert(idx_t2 > idx_ms && idx_t1 > idx_t2 && idx_zeta > idx_t1);

    /* Collapse from child jumps to parent folder, then collapses it. */
    binder.collapse_selected();
    assert(binder.selected()->rel_path == "Manuscript");
    binder.collapse_selected();
    assert(!binder.selected()->expanded);

    /* Expand again and activate a file with Enter. */
    binder.expand_selected();
    assert(binder.selected()->expanded);
    binder.expand_selected(); /* steps into first child (Test 2.md) */
    assert(binder.selected()->rel_path == "Manuscript/Test 2.md");

    std::string opened;
    assert(binder.activate_selected(opened));
    assert(opened == "Manuscript/Test 2.md");

    /* Formatting check (landscape and portrait). */
    std::string hdr = binder.format_header(58);
    assert(hdr.find("BINDER: Sample Novel") != std::string::npos);
    assert(hdr.find("[12w]") != std::string::npos);
    std::string row = binder.format_row(binder.cursor(), 58);
    assert(row.find("Test 2") != std::string::npos);
    assert(row.find("[Draft]") != std::string::npos);
}

static void test_us007_outliner_and_atomic_reorder(const std::string &sd_root)
{
    std::string proj = sd_root + "/Sample Novel";

    OutlinerModel outliner;
    outliner.load(proj, "Sample Novel", "Manuscript", "Manuscript/Test 2.md");
    assert(outliner.items().size() == 3);
    assert(outliner.folder_target() == 10000);
    assert(outliner.selected()->rel_path == "Manuscript/Test 2.md");
    assert(outliner.selected()->target == 2000);
    assert(outliner.selected()->flag == "draft");

    /* Boundary check: Alt+Up on first item is a safe no-op. */
    assert(!outliner.reorder_selected(-1));
    assert(!outliner.is_dirty());

    /* Alt+Down moves Test 2 below Test 1. */
    assert(outliner.reorder_selected(1));
    assert(outliner.cursor() == 1);
    assert(outliner.items()[0].rel_path == "Manuscript/Test 1.md");
    assert(outliner.items()[1].rel_path == "Manuscript/Test 2.md");
    assert(outliner.is_dirty());

    /* Boundary check: move to bottom, then Alt+Down is a safe no-op. */
    outliner.move_cursor(1);
    assert(outliner.cursor() == 2);
    assert(!outliner.reorder_selected(1));

    /* Cycle flag on Test 2 (cursor 1): draft -> revise. */
    outliner.move_cursor(-1);
    assert(outliner.selected()->rel_path == "Manuscript/Test 2.md");
    std::string new_flag = outliner.cycle_selected_flag();
    assert(new_flag == "revise");

    /* Edit synopsis and verify strict --- frontmatter write-back (never ...). */
    assert(outliner.set_selected_synopsis("Updated synopsis for Test 2."));
    std::string md_raw = read_file(proj + "/Manuscript/Test 2.md");
    assert(md_raw.find("synopsis: Updated synopsis for Test 2.") != std::string::npos);
    assert(md_raw.find("\n...\n") == std::string::npos);
    assert(md_raw.find("Alpha beta gamma delta.") != std::string::npos);

    /* Flush ws-structure.md atomically and verify markers + untouched sections preserved. */
    assert(outliner.flush());
    assert(!outliner.is_dirty());
    std::string ws_raw = read_file(proj + "/ws-structure.md");
    assert(ws_raw.find("User notes before marker") != std::string::npos);
    assert(ws_raw.find("<!-- wordsmith:structure:start -->") != std::string::npos);
    assert(ws_raw.find("<!-- wordsmith:structure:end -->") != std::string::npos);
    assert(ws_raw.find("### columns: user") != std::string::npos);
    assert(ws_raw.find("- synopsis") != std::string::npos);
    size_t pos_t1 = ws_raw.find("Sample Novel/Manuscript/Test 1.md");
    size_t pos_t2 = ws_raw.find("Sample Novel/Manuscript/Test 2.md");
    assert(pos_t1 != std::string::npos && pos_t2 != std::string::npos && pos_t1 < pos_t2);

    /* Verify responsive card rendering for both 800x480 landscape and 480x800 portrait. */
    auto card_land = outliner.format_card(1, 56);
    assert(!card_land.empty());
    assert(card_land[0].find("[Revise]") != std::string::npos);
    assert(card_land[0].find("4/2,000w") != std::string::npos);

    auto card_port = outliner.format_card(1, 34);
    assert(!card_port.empty());
    assert(card_port[0].find("[Rev]") != std::string::npos);
}

static void test_us008_nav_transitions_and_layouts(const std::string &sd_root)
{
    std::string proj = sd_root + "/Sample Novel";
    NavController nav;

    /* 1. Open Binder (Alt+B) on Test 2.md. */
    nav.open_binder(proj, "Sample Novel", "Manuscript/Test 2.md");
    assert(nav.is_open() && nav.mode() == NavMode::Binder);
    assert(nav.binder().selected()->rel_path == "Manuscript/Test 2.md");

    /* 2. Press Tab -> flips to Outliner scoped to Manuscript with cursor at top. */
    NavKey tab{NavKeyCode::Tab, 0, false, false};
    NavResult r = nav.handle_key(tab);
    assert(r.action == NavAction::Redraw);
    assert(nav.mode() == NavMode::Outliner);
    assert(nav.outliner().folder_rel_path() == "Manuscript");
    assert(nav.outliner().cursor() == 0);
    assert(nav.outliner().selected()->rel_path == "Manuscript/Test 1.md");

    /* 3. Move Down to Test 2.md, then press Alt+B -> flips back to Binder at top. */
    nav.handle_key(NavKey{NavKeyCode::Down, 0, false, false});
    assert(nav.outliner().selected()->rel_path == "Manuscript/Test 2.md");
    r = nav.handle_key(NavKey{NavKeyCode::Char, 'b', true, false});
    assert(r.action == NavAction::Redraw);
    assert(nav.mode() == NavMode::Binder);
    assert(nav.binder().cursor() == 0);

    /* 4. Render both 800x480 landscape and 480x800 portrait buffers. */
    NavScreenBuffer land = nav.render(800, 480);
    assert(!land.portrait && land.cols >= 46);
    assert(!land.header.empty() && !land.body.empty() && !land.footer.empty());

    NavScreenBuffer port = nav.render(480, 800);
    assert(port.portrait && port.cols < 46);
    assert(!port.header.empty() && !port.body.empty() && !port.footer.empty());

    /* 5. Move Down to Test 1.md and Enter opens it in Editor and closes modal. */
    nav.handle_key(NavKey{NavKeyCode::Down, 0, false, false});
    r = nav.handle_key(NavKey{NavKeyCode::Enter, 0, false, false});
    assert(r.action == NavAction::OpenFile);
    assert(r.rel_path == "Manuscript/Test 1.md");
    assert(r.abs_path == proj + "/Manuscript/Test 1.md");
    assert(!nav.is_open());

    /* 6. Homescreen -> 's' and Space do not toggle sync (moved to F1 -> Sync) -> Esc closes cleanly. */
    nav.open_homescreen(sd_root, "Sample Novel");
    assert(nav.mode() == NavMode::Homescreen);
    bool before = nav.homescreen().selected()->sync_enabled;
    r = nav.handle_key(NavKey{NavKeyCode::Space, 0, false, false});
    assert(r.action == NavAction::None);
    assert(nav.homescreen().selected()->sync_enabled == before);
    r = nav.handle_key(NavKey{NavKeyCode::Char, 's', false, false});
    assert(r.action == NavAction::None);
    assert(nav.homescreen().selected()->sync_enabled == before);

    r = nav.handle_key(NavKey{NavKeyCode::Escape, 0, false, false});
    assert(r.action == NavAction::Close);
    assert(!nav.is_open());
}

int main(void)
{
    char tmpl[] = "/tmp/pocketscribe_phase2.XXXXXX";
    assert(mkdtemp(tmpl) != nullptr);
    std::string sd_root(tmpl);

    test_us005_project_config_and_homescreen(sd_root);
    test_us006_modal_binder(sd_root);
    test_us007_outliner_and_atomic_reorder(sd_root);
    test_us008_nav_transitions_and_layouts(sd_root);

    std::string cmd = "rm -rf '" + sd_root + "'";
    assert(system(cmd.c_str()) == 0);
    printf("phase2 host tests (US-005..US-008): ALL PASSED\n");
    return 0;
}
