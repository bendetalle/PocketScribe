/* Phase 3 ASan/UBSan host tests (RD-003: US-009, US-010, US-011, US-012). */
#include "inspector_ui.h"
#include "ps_path.h"
#include "frontmatter.h"
#include "project_config.h"
#include "ws_structure.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

using namespace pocketscribe;

static int g_pass = 0;

static void check(bool cond, const char *msg)
{
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", msg);
        exit(1);
    }
    g_pass++;
}

static void mkdir_p(const std::string &path)
{
    std::string cur;
    for (size_t i = 0; i < path.size(); i++) {
        cur.push_back(path[i]);
        if (path[i] == '/' && cur.size() > 1) {
            mkdir(cur.c_str(), 0755);
        }
    }
    mkdir(cur.c_str(), 0755);
}

static void write_file(const std::string &path, const std::string &data)
{
    size_t slash = path.rfind('/');
    if (slash != std::string::npos) mkdir_p(path.substr(0, slash));
    FILE *f = fopen(path.c_str(), "wb");
    assert(f != nullptr);
    if (!data.empty()) {
        size_t w = fwrite(data.data(), 1, data.size(), f);
        assert(w == data.size());
    }
    fclose(f);
}

static std::string read_file(const std::string &path)
{
    FILE *f = fopen(path.c_str(), "rb");
    assert(f != nullptr);
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    std::string out((size_t)sz, '\0');
    if (sz > 0) {
        size_t n = fread(&out[0], 1, (size_t)sz, f);
        out.resize(n);
    }
    fclose(f);
    return out;
}

static std::string make_temp_dir()
{
    char tmpl[] = "/tmp/ps_phase3_XXXXXX";
    char *dir = mkdtemp(tmpl);
    assert(dir != nullptr);
    return std::string(dir);
}

static void test_path_safety_and_ratios()
{
    check(inspector_is_safe_rel_path("Manuscript/01_Act/Scene 1.md"), "valid nested rel path");
    check(!inspector_is_safe_rel_path(""), "reject empty");
    check(!inspector_is_safe_rel_path("/etc/passwd"), "reject absolute");
    check(!inspector_is_safe_rel_path("../secret.md"), "reject parent traversal");
    check(!inspector_is_safe_rel_path("a/../b.md"), "reject mid traversal");
    check(!inspector_is_safe_rel_path("a/./b.md"), "reject dot segment");
    check(!inspector_is_safe_rel_path("a\\b.md"), "reject backslash");
    check(!inspector_is_safe_rel_path("wifi.cfg"), "reject wifi.cfg");
    check(!inspector_is_safe_rel_path("git.cfg"), "reject git.cfg");
    check(!inspector_is_safe_rel_path(".project.meta"), "reject .project.meta");
    check(!inspector_is_safe_rel_path(".pocketscribe/config.json"), "reject dotdir");
    check(!inspector_is_safe_rel_path("notes.txt"), "reject non-md");
    check(!inspector_is_safe_rel_path(".md"), "reject bare .md");
    check(ps_is_safe_md_rel_path("Notes/Ref.MD"), "accept uppercase .MD");

    char out_path[128];
    check(ps_join_safe_path("/sdcard/NovelA", "Manuscript/Ch1.md", out_path, sizeof(out_path)) &&
          strcmp(out_path, "/sdcard/NovelA/Manuscript/Ch1.md") == 0, "join valid rel");
    check(!ps_join_safe_path("/sdcard/NovelA", "../wifi.cfg", out_path, sizeof(out_path)), "join reject traversal");
    check(!ps_join_safe_path("/sdcard/NovelA", "git.cfg", out_path, sizeof(out_path)), "join reject git.cfg");
    check(!ps_join_safe_cross_project_path("/sdcard", "wifi.cfg", out_path, sizeof(out_path)), "cross-proj reject root wifi.cfg");
    check(!ps_join_safe_cross_project_path("/sdcard", "Other/git.cfg", out_path, sizeof(out_path)), "cross-proj reject git.cfg");
    check(!ps_join_safe_cross_project_path("/sdcard", "Word-Smith/note.md", out_path, sizeof(out_path)), "cross-proj reject Word-Smith");
    check(!ps_join_safe_cross_project_path("/sdcard", "root.md", out_path, sizeof(out_path)), "cross-proj require sibling folder");
    check(ps_join_safe_cross_project_path("/sdcard", "NovelB/Characters/Elena.md", out_path, sizeof(out_path)) &&
          strcmp(out_path, "/sdcard/NovelB/Characters/Elena.md") == 0, "cross-proj accept sibling md");

    check(split_ratio_to_string(SplitRatio::Half) == "50/50", "Half -> 50/50");
    check(split_ratio_to_string(SplitRatio::TwoThirds) == "2/3", "TwoThirds -> 2/3");
    check(split_ratio_to_string(SplitRatio::OneThird) == "1/3", "OneThird -> 1/3");
    check(split_ratio_from_string("50/50") == SplitRatio::Half, "50/50 -> Half");
    check(split_ratio_from_string("1/3") == SplitRatio::OneThird, "1/3 -> OneThird");
    check(split_ratio_from_string("2/3") == SplitRatio::TwoThirds, "2/3 -> TwoThirds");
    check(split_ratio_from_string("bogus") == SplitRatio::TwoThirds, "bogus -> default 2/3");
}

static void test_us009_linked_inspector_and_writeback(const std::string &root)
{
    std::string proj = root + "/NovelA";
    write_file(proj + "/ws-structure.md",
               "<!-- wordsmith:structure:start -->\n"
               "### order: NovelA/Manuscript\n"
               "- NovelA/Manuscript/Scene 1.md\n"
               "- NovelA/Manuscript/Scene 2.md\n\n"
               "### goals: notes\n"
               "- NovelA/Manuscript/Scene 1.md — 1000 · draft\n"
               "<!-- wordsmith:structure:end -->\n");

    write_file(proj + "/Manuscript/Scene 1.md",
               "---\n"
               "title: Opening Gambit\n"
               "synopsis: Elena finds the sealed letter.\n"
               "tags: [act1, mystery]\n"
               "pov: Elena\n"
               "---\n"
               "Rain tapped the shutters as Elena broke the wax seal.\n");

    write_file(proj + "/Manuscript/Scene 2.md",
               "---\n"
               "synopsis: Marcus arrives at the dock.\n"
               "---\n"
               "Fog rolled across the harbor.\n");

    InspectorController ctrl;
    ctrl.on_project_scene_changed(proj, "NovelA", "Manuscript/Scene 1.md");
    ctrl.on_split_changed(true, SplitRatio::TwoThirds);

    check(ctrl.is_linked_active(), "US-009: linked inspector active by default");
    check(ctrl.inspector().loaded(), "US-009: Scene 1 loaded");
    check(ctrl.inspector().fields().size() == 6, "US-009: title, synopsis, flag, words, tags, pov");
    check(ctrl.inspector().fields()[0].value == "Opening Gambit", "US-009: title parsed");
    check(ctrl.inspector().fields()[1].value == "Elena finds the sealed letter.", "US-009: synopsis parsed");
    check(ctrl.inspector().fields()[2].value == "draft", "US-009: ws flag parsed");
    check(ctrl.inspector().fields()[3].value == "10 / 1000", "US-009: words/target parsed");
    check(ctrl.inspector().fields()[4].value == "act1, mystery", "US-009: tags parsed");
    check(ctrl.inspector().fields()[5].key == "pov" && ctrl.inspector().fields()[5].value == "Elena",
          "US-009: custom key parsed");

    /* Responsive rendering in landscape & portrait */
    auto land = ctrl.inspector().render(266, 440, true);
    check(land.header.find("[INSPECTOR *]") != std::string::npos, "US-009: focused header");
    auto port = ctrl.inspector().render(480, 266, false);
    check(port.header.find("[INSPECTOR]") != std::string::npos, "US-009: unfocused header");

    /* Inline edit synopsis via keyboard (Down to synopsis, Enter, backspace + type, Enter) */
    ctrl.handle_pane_key(InspectorKey{InspectorKeyCode::Down, 0, false, false});
    ctrl.handle_pane_key(InspectorKey{InspectorKeyCode::Enter, 0, false, false});
    check(ctrl.inspector().editing(), "US-009: entered inline edit mode");
    ctrl.handle_pane_key(InspectorKey{InspectorKeyCode::Char, '!', false, false});
    auto save_res = ctrl.handle_pane_key(InspectorKey{InspectorKeyCode::Enter, 0, false, false});
    check(save_res.action == InspectorAction::FrontmatterSaved, "US-009: synopsis saved");
    check(!save_res.new_fm_raw.empty(), "US-009: returns serialized fm_raw for editor_set_frontmatter");

    std::string disk = read_file(proj + "/Manuscript/Scene 1.md");
    check(disk.find("synopsis: Elena finds the sealed letter.!") != std::string::npos,
          "US-009: updated synopsis on disk");
    check(disk.find("pov: Elena") != std::string::npos, "US-009: custom key preserved verbatim");
    check(disk.find("Rain tapped the shutters as Elena broke the wax seal.") != std::string::npos,
          "US-009: prose preserved verbatim");
    check(disk.find("\n...\n") == std::string::npos, "US-009: never writes YAML ... closer");

    /* Verify .pocketscribe/index.json was incrementally updated */
    ProjectIndex idx = index_load(proj);
    auto it = idx.entries.find("Manuscript/Scene 1.md");
    check(it != idx.entries.end() && it->second.synopsis == "Elena finds the sealed letter.!",
          "US-009: index.json updated incrementally");

    /* Cycle flag via 'S' -> draft -> revise, check ws-structure.md preserved */
    auto flag_res = ctrl.handle_pane_key(InspectorKey{InspectorKeyCode::Char, 's', false, false});
    check(flag_res.action == InspectorAction::FrontmatterSaved, "US-009: flag cycled");
    std::string ws_disk = read_file(proj + "/ws-structure.md");
    check(ws_disk.find("<!-- wordsmith:structure:start -->") != std::string::npos,
          "US-009: ws-structure start marker preserved");
    check(ws_disk.find("<!-- wordsmith:structure:end -->") != std::string::npos,
          "US-009: ws-structure end marker preserved");
    check(ws_disk.find("revise") != std::string::npos, "US-009: flag updated to revise");

    /* Auto-follow when Pane 0 switches to Scene 2 */
    ctrl.on_project_scene_changed(proj, "NovelA", "Manuscript/Scene 2.md");
    check(ctrl.inspector().scene_rel_path() == "Manuscript/Scene 2.md", "US-009: auto-followed Scene 2");
    check(ctrl.inspector().fields()[1].value == "Marcus arrives at the dock.",
          "US-009: Scene 2 synopsis loaded");

    /* Clearing the ONLY frontmatter key in Scene 2 must set fm_raw_changed=true
     * with empty new_fm_raw so Pane 0 clears its cached fm_raw (audit regression). */
    ctrl.handle_pane_key(InspectorKey{InspectorKeyCode::Enter, 0, false, false});
    for (int i = 0; i < 40; i++) {
        ctrl.handle_pane_key(InspectorKey{InspectorKeyCode::Backspace, 0, false, false});
    }
    auto clear_res = ctrl.handle_pane_key(InspectorKey{InspectorKeyCode::Enter, 0, false, false});
    check(clear_res.action == InspectorAction::FrontmatterSaved, "US-009: cleared last key saved");
    check(clear_res.fm_raw_changed, "US-009: fm_raw_changed is true when last key deleted");
    check(clear_res.new_fm_raw.empty(), "US-009: new_fm_raw is empty when last key deleted");
    std::string scene2_disk = read_file(proj + "/Manuscript/Scene 2.md");
    check(scene2_disk == "Fog rolled across the harbor.\n",
          "US-009: Scene 2 has clean prose without empty frontmatter");
}

static void test_us010_and_us011_picker_pin_and_persistence(const std::string &root)
{
    std::string proj = root + "/NovelB";
    mkdir_p(proj);
    ProjectConfig init_cfg;
    init_cfg.sync_enabled = false;
    init_cfg.label = "My Book B";
    init_cfg.manuscript_folder = "Manuscript";
    init_cfg.split_ratio = "50/50";
    check(project_config_save(proj, init_cfg), "US-011: seed config.json");

    write_file(proj + "/Manuscript/Ch1.md", "---\nsynopsis: Ch1 beat\n---\nHello world.\n");
    write_file(proj + "/Research/Characters/Elena.md", "# Elena\nProtagonist notes.\n");
    write_file(proj + "/Research/World/Harbor Map.md", "# Harbor\nDock layout.\n");
    write_file(proj + "/.pocketscribe/hidden.md", "should not appear\n");
    write_file(proj + "/ws-structure.md", "<!-- wordsmith:structure:start -->\n<!-- wordsmith:structure:end -->\n");

    InspectorController ctrl;
    ctrl.on_project_scene_changed(proj, "NovelB", "Manuscript/Ch1.md");
    check(ctrl.split_ratio() == SplitRatio::Half, "US-011: restored 50/50 split_ratio from config");
    check(ctrl.mode() == SecondaryPaneMode::LinkedInspector, "US-011: default LinkedInspector");

    /* Open Alt+P picker, filter for "elena", press Enter to pin */
    ctrl.open_picker();
    check(ctrl.is_picker_open(), "US-010: picker opened");
    for (const auto &it : ctrl.picker().items()) {
        check(it.rel_path.find(".pocketscribe") == std::string::npos, "US-010: hidden dir excluded");
        check(it.rel_path != "ws-structure.md", "US-010: ws-structure.md excluded");
    }

    for (char c : std::string("elena")) {
        ctrl.handle_picker_key(InspectorKey{InspectorKeyCode::Char, c, false, false});
    }
    check(!ctrl.picker().items().empty(), "US-010: fuzzy match found Elena");
    check(ctrl.picker().selected()->rel_path == "Research/Characters/Elena.md",
          "US-010: Elena ranked first");

    auto pin_res = ctrl.handle_picker_key(InspectorKey{InspectorKeyCode::Enter, 0, false, false});
    check(pin_res.action == InspectorAction::PinFile, "US-010: Enter returned PinFile");
    check(pin_res.rel_path == "Research/Characters/Elena.md", "US-010: pinned Elena rel_path");
    check(ctrl.mode() == SecondaryPaneMode::PinnedReference, "US-010: switched to PinnedReference");
    check(!ctrl.is_linked_active(), "US-010: linked inspector hidden while pinned");

    /* Verify config.json persisted last_pinned_file WITHOUT clobbering sync_enabled/label */
    ProjectConfig saved = project_config_load(proj);
    check(saved.last_pinned_file == "Research/Characters/Elena.md", "US-011: last_pinned_file persisted");
    check(saved.sync_enabled == false, "US-011: sync_enabled preserved");
    check(saved.label == "My Book B", "US-011: label preserved");
    check(saved.manuscript_folder == "Manuscript", "US-011: manuscript_folder preserved");
    check(saved.split_ratio == "50/50", "US-011: split_ratio preserved");

    /* Change split ratio to 1/3 and verify persistence */
    ctrl.on_split_changed(true, SplitRatio::OneThird);
    saved = project_config_load(proj);
    check(saved.split_ratio == "1/3", "US-011: 1/3 ratio persisted");
    check(saved.last_pinned_file == "Research/Characters/Elena.md", "US-011: pinned file preserved");

    /* Re-open Alt+P picker with empty query: [Inspector] then recent Elena first */
    ctrl.open_picker();
    check(ctrl.picker().items().size() >= 4, "US-010: inspector cmd + 3 files");
    check(ctrl.picker().items()[0].is_inspector_cmd, "US-010: [Inspector] first when pinned");
    check(ctrl.picker().items()[1].rel_path == "Research/Characters/Elena.md" &&
          ctrl.picker().items()[1].is_recent, "US-010: recent pin ranked before other files");

    /* Esc cancels without changing pinned state */
    auto esc_res = ctrl.handle_picker_key(InspectorKey{InspectorKeyCode::Escape, 0, false, false});
    check(esc_res.action == InspectorAction::ClosePicker, "US-010: Esc closed picker");
    check(ctrl.mode() == SecondaryPaneMode::PinnedReference, "US-010: Esc left pin unchanged");

    /* Re-open picker and press Enter on [Inspector: Active Scene] to unpin */
    ctrl.open_picker();
    auto unpin_res = ctrl.handle_picker_key(InspectorKey{InspectorKeyCode::Enter, 0, false, false});
    check(unpin_res.action == InspectorAction::UnpinToInspector, "US-010: unpinned to inspector");
    check(ctrl.mode() == SecondaryPaneMode::LinkedInspector, "US-010: mode is LinkedInspector");
    check(project_config_load(proj).last_pinned_file.empty(), "US-011: last_pinned_file cleared");

    /* Test missing & path-traversal last_pinned_file fallback on project restore */
    ProjectConfig bad_cfg = project_config_load(proj);
    bad_cfg.last_pinned_file = "../outside.md";
    bad_cfg.split_ratio = "invalid";
    project_config_save(proj, bad_cfg);

    InspectorController ctrl2;
    ctrl2.on_project_scene_changed(proj, "NovelB", "Manuscript/Ch1.md");
    check(ctrl2.mode() == SecondaryPaneMode::LinkedInspector,
          "US-011: unsafe last_pinned_file falls back safely to LinkedInspector");
    check(ctrl2.split_ratio() == SplitRatio::TwoThirds,
          "US-011: invalid split_ratio defaults safely to 2/3");

    bad_cfg.last_pinned_file = "Research/Deleted.md";
    project_config_save(proj, bad_cfg);
    InspectorController ctrl3;
    ctrl3.on_project_scene_changed(proj, "NovelB", "Manuscript/Ch1.md");
    check(ctrl3.mode() == SecondaryPaneMode::LinkedInspector,
          "US-011: missing last_pinned_file falls back safely to LinkedInspector");
}

int main()
{
    std::string tmp = make_temp_dir();
    test_path_safety_and_ratios();
    test_us009_linked_inspector_and_writeback(tmp);
    test_us010_and_us011_picker_pin_and_persistence(tmp);
    printf("phase3_test: all %d checks passed!\n", g_pass);
    return 0;
}
