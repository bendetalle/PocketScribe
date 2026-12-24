#include "pocketscribe_nav.h"
#include "keymap.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <utime.h>

using namespace pocketscribe;

static int g_checks = 0;
#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL at %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        exit(1); \
    } \
    g_checks++; \
} while (0)

static void mkdir_p(const std::string &path)
{
    std::string cur;
    for (size_t i = 0; i < path.size(); i++) {
        cur.push_back(path[i]);
        if (path[i] == '/' || i + 1 == path.size()) {
            if (cur.size() > 1) mkdir(cur.c_str(), 0755);
        }
    }
}

static void write_text(const std::string &path, const std::string &content)
{
    size_t slash = path.rfind('/');
    if (slash != std::string::npos) mkdir_p(path.substr(0, slash));
    FILE *f = fopen(path.c_str(), "wb");
    assert(f != nullptr);
    fwrite(content.data(), 1, content.size(), f);
    fclose(f);
}

static std::string read_text(const std::string &path)
{
    FILE *f = fopen(path.c_str(), "rb");
    assert(f != nullptr);
    std::string out;
    char buf[512];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        out.append(buf, n);
    }
    fclose(f);
    return out;
}

static void test_us017_cold_boot_and_esc_routing(const std::string &sd_root)
{
    std::string proj = sd_root + "/Novel_One";
    write_text(proj + "/Manuscript/Ch1.md",
               "---\ntitle: Chapter One\nsynopsis: Opening hook\n---\n\nFirst words here.\n");

    NavController nav;
    nav.set_has_active_editor(false);
    nav.open_homescreen(sd_root, "");
    CHECK(nav.is_open());
    CHECK(nav.mode() == NavMode::Homescreen);

    /* Esc on cold-boot Homescreen (no active editor) must NOT drop to legacy browser. */
    NavResult r = nav.handle_key(NavKey{NavKeyCode::Escape, 0, false, false});
    CHECK(r.action == NavAction::None);
    CHECK(nav.is_open());
    CHECK(nav.mode() == NavMode::Homescreen);

    /* Enter on project card opens Folder Binder (not direct OpenProject). */
    r = nav.handle_key(NavKey{NavKeyCode::Enter, 0, false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(nav.mode() == NavMode::Binder);
    CHECK(nav.from_homescreen());

    /* Esc from Binder returns to Project Homescreen. */
    r = nav.handle_key(NavKey{NavKeyCode::Escape, 0, false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(nav.mode() == NavMode::Homescreen);

    /* Down to + New project row -> Enter -> type "Book Two" -> Enter creates project. */
    CHECK(!nav.home_new_row_selected());
    r = nav.handle_key(NavKey{NavKeyCode::Down, 0, false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(nav.home_new_row_selected());

    r = nav.handle_key(NavKey{NavKeyCode::Enter, 0, false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(nav.creating_project());

    const char *name = "Book Two";
    for (const char *p = name; *p; p++) {
        nav.handle_key(NavKey{NavKeyCode::Char, *p, false, false});
    }
    r = nav.handle_key(NavKey{NavKeyCode::Enter, 0, false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(!nav.creating_project());
    CHECK(nav.homescreen().rows().size() == 2);

    /* Reject path traversal in create_project. */
    CHECK(!HomeScreenModel::create_project(sd_root, "../escape"));
    CHECK(!HomeScreenModel::create_project(sd_root, "a/b"));
}

static void test_us018_us019_cards_binder_outliner_and_new_scene(const std::string &sd_root)
{
    std::string proj = sd_root + "/Novel_One";
    write_text(proj + "/Manuscript/Ch2.md",
               "---\ntitle: Chapter Two\nsynopsis: Rising tension\n---\n\nSecond scene prose.\n");

    NavController nav;
    nav.set_has_active_editor(false);
    nav.open_homescreen(sd_root, "Novel_One");

    /* Homescreen buffer includes + New project and breadcrumb header. */
    NavScreenBuffer hb = nav.render(800, 480);
    CHECK(hb.header.find("Projects") != std::string::npos);
    bool found_new_proj = false;
    for (const auto &line : hb.body) {
        if (line.find("+ New project") != std::string::npos) found_new_proj = true;
    }
    CHECK(found_new_proj);

    /* Enter -> Binder: header has [Tab: Outliner], footer has [Tab] Outliner. */
    nav.handle_key(NavKey{NavKeyCode::Enter, 0, false, false});
    CHECK(nav.mode() == NavMode::Binder);
    NavScreenBuffer bb_land = nav.render(800, 480);
    NavScreenBuffer bb_port = nav.render(480, 800);
    CHECK(bb_land.header.find("[Tab: Outliner]") != std::string::npos);
    CHECK(bb_land.footer.find("Outliner") != std::string::npos);
    CHECK(bb_port.header.find("[Tab:Out]") != std::string::npos);

    /* Tab -> Outliner: header has [Tab: Binder], zero "---" divider rows, + New scene row. */
    nav.handle_key(NavKey{NavKeyCode::Tab, 0, false, false});
    CHECK(nav.mode() == NavMode::Outliner);
    NavScreenBuffer ob_land = nav.render(800, 480);
    NavScreenBuffer ob_port = nav.render(480, 800);
    CHECK(ob_land.header.find("[Tab: Binder]") != std::string::npos);
    CHECK(ob_land.footer.find("Binder") != std::string::npos);
    CHECK(ob_port.header.find("[Tab:Bind]") != std::string::npos);

    bool found_new_scene = false;
    for (const auto &line : ob_land.body) {
        CHECK(line.find("----") == std::string::npos);
        if (line.find("+ New scene") != std::string::npos) found_new_scene = true;
    }
    CHECK(found_new_scene);

    /* Esc from Outliner when opened via Homescreen returns to Homescreen. */
    NavResult r = nav.handle_key(NavKey{NavKeyCode::Escape, 0, false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(nav.mode() == NavMode::Homescreen);

    /* Re-enter Binder -> Tab -> Outliner, press N -> type "Chapter Three" -> Enter creates & opens directly. */
    nav.open_outliner(proj, "Novel_One", "Manuscript", "");
    r = nav.handle_key(NavKey{NavKeyCode::Char, 'n', false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(nav.creating_scene());
    const char *stitle = "Chapter Three";
    for (const char *p = stitle; *p; p++) {
        nav.handle_key(NavKey{NavKeyCode::Char, *p, false, false});
    }
    r = nav.handle_key(NavKey{NavKeyCode::Enter, 0, false, false});
    CHECK(r.action == NavAction::OpenFile);
    CHECK(r.project_name == "Novel_One");
    CHECK(r.rel_path == "Manuscript/Chapter Three.md");
    CHECK(r.abs_path == proj + "/Manuscript/Chapter Three.md");
    CHECK(!nav.creating_scene());
    CHECK(!nav.is_open());
    std::string created = read_text(proj + "/Manuscript/Chapter Three.md");
    CHECK(created.find("---\ntitle: Chapter Three\n---\n") == 0);
}

static void test_us021_binder_create_file_and_folder(const std::string &sd_root)
{
    std::string proj = sd_root + "/Novel_One";
    NavController nav;
    nav.set_has_active_editor(false);
    nav.open_binder(proj, "Novel_One", "");
    CHECK(nav.mode() == NavMode::Binder);

    /* Press F -> type "Research" -> Enter creates Research/ folder and selects it. */
    NavResult r = nav.handle_key(NavKey{NavKeyCode::Char, 'f', false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(nav.creating_binder_folder());
    for (const char *p = "Research"; *p; p++) {
        nav.handle_key(NavKey{NavKeyCode::Char, *p, false, false});
    }
    r = nav.handle_key(NavKey{NavKeyCode::Enter, 0, false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(!nav.creating_binder_folder());
    CHECK(nav.binder().selected() != nullptr);
    CHECK(nav.binder().selected()->rel_path == "Manuscript/Research");
    CHECK(nav.binder().selected()->is_dir);

    /* Press N while Manuscript/Research/ is selected -> type "Characters" -> Enter creates Manuscript/Research/Characters.md. */
    r = nav.handle_key(NavKey{NavKeyCode::Char, 'n', false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(nav.creating_binder_file());
    for (const char *p = "Characters"; *p; p++) {
        nav.handle_key(NavKey{NavKeyCode::Char, *p, false, false});
    }
    r = nav.handle_key(NavKey{NavKeyCode::Enter, 0, false, false});
    CHECK(r.action == NavAction::OpenFile);
    CHECK(r.project_name == "Novel_One");
    CHECK(r.rel_path == "Manuscript/Research/Characters.md");
    CHECK(r.abs_path == proj + "/Manuscript/Research/Characters.md");
    CHECK(!nav.creating_binder_file());
    CHECK(!nav.is_open());
    CHECK(nav.binder().selected() != nullptr);
    CHECK(nav.binder().selected()->rel_path == "Manuscript/Research/Characters.md");
    std::string created = read_text(proj + "/Manuscript/Research/Characters.md");
    CHECK(created.find("---\ntitle: Characters\n---\n") == 0);

    /* Reject path traversal in Binder create_file/create_folder. */
    BinderModel bm;
    bm.load(proj, "Novel_One", "");
    CHECK(!bm.create_file("../bad"));
    CHECK(!bm.create_folder("a/b"));
}

static void test_us022_binder_move_file(const std::string &sd_root)
{
    std::string proj = sd_root + "/Novel_One";
    NavController nav;
    nav.set_has_active_editor(false);
    nav.open_binder(proj, "Novel_One", "Manuscript/Research/Characters.md");
    CHECK(nav.mode() == NavMode::Binder);
    CHECK(nav.binder().selected() != nullptr);
    CHECK(nav.binder().selected()->rel_path == "Manuscript/Research/Characters.md");

    /* Press M -> opens move picker -> move to (Project Root) (index 0) -> Enter. */
    NavResult r = nav.handle_key(NavKey{NavKeyCode::Char, 'm', false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(nav.moving_binder_file());
    CHECK(!nav.move_targets().empty());
    CHECK(nav.move_targets()[0].empty());

    r = nav.handle_key(NavKey{NavKeyCode::Enter, 0, false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(!nav.moving_binder_file());
    CHECK(nav.binder().selected() != nullptr);
    CHECK(nav.binder().selected()->rel_path == "Characters.md");
    std::string moved = read_text(proj + "/Characters.md");
    CHECK(moved.find("---\ntitle: Characters\n---\n") == 0);

    /* Direct open_binder (simulating Esc from Editor) -> Esc goes one level up to Homescreen. */
    NavController nav2;
    nav2.set_has_active_editor(false);
    nav2.open_binder(proj, "Novel_One", "Characters.md");
    CHECK(nav2.mode() == NavMode::Binder);
    CHECK(nav2.binder().selected() != nullptr);
    CHECK(nav2.binder().selected()->rel_path == "Characters.md");
    r = nav2.handle_key(NavKey{NavKeyCode::Escape, 0, false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(nav2.mode() == NavMode::Homescreen);
    CHECK(!nav2.homescreen().empty());
}

static void test_rd008_sync_refresh_and_git_configured(const std::string &sd_root)
{
    std::string proj = sd_root + "/SyncProj";
    mkdir_p(proj + "/Manuscript");
    write_text(proj + "/Manuscript/Scene 1.md",
               "---\ntitle: Scene 1\nstatus: draft\ntarget: 500\n---\n\nOne two three.\n");

    /* Before git.cfg exists: git_configured is false, sync_enabled defaults true. */
    HomeScreenModel home;
    home.refresh(sd_root, "SyncProj");
    CHECK(home.selected() != nullptr);
    CHECK(home.selected()->name == "SyncProj");
    CHECK(home.selected()->sync_enabled == true);
    CHECK(home.selected()->git_configured == false);

    /* Commented or empty-quoted git.cfg stays git_configured == false. */
    write_text(proj + "/git.cfg", "# repo_url=https://github.com/u/r\nrepo_url = \"\"\n");
    home.refresh(sd_root, "SyncProj");
    CHECK(home.selected()->git_configured == false);

    /* Add git.cfg with whitespace + quoted repo_url -> git_configured becomes true. */
    write_text(proj + "/git.cfg",
               "repo_url = \"https://github.com/user/SyncProj\"\nbranch = main\n");
    home.refresh(sd_root, "SyncProj");
    CHECK(home.selected() != nullptr);
    CHECK(home.selected()->git_configured == true);

    /* Open Homescreen -> Enter -> Binder (from_homescreen_ == true) and verify
     * on_project_synced() ignores other projects, refreshes index + Binder,
     * and preserves from_homescreen_ so Esc still returns to Homescreen. */
    NavController nav;
    nav.set_has_active_editor(true);
    nav.open_homescreen(sd_root, "SyncProj");
    NavResult r = nav.handle_key(NavKey{NavKeyCode::Enter, 0, false, false});
    CHECK(r.action == NavAction::Redraw);
    CHECK(nav.mode() == NavMode::Binder);
    CHECK(nav.from_homescreen());

    CHECK(!nav.on_project_synced(sd_root + "/OtherProj"));
    CHECK(nav.binder().project_root() == proj);

    /* Simulate post-sync pull adding Scene 2.md and calling on_project_synced(). */
    write_text(proj + "/Manuscript/Scene 2.md",
               "---\ntitle: Scene 2\nstatus: revise\ntarget: 800\n---\n\nFour five six seven.\n");
    CHECK(nav.on_project_synced(proj));
    CHECK(nav.mode() == NavMode::Binder);
    CHECK(nav.from_homescreen());

    /* Active draft guard: pressing N starts creating_binder_file_ -> on_project_synced() returns false. */
    r = nav.handle_key(NavKey{NavKeyCode::Char, 'n', false, false});
    CHECK(nav.creating_binder_file());
    CHECK(!nav.on_project_synced(proj));
    r = nav.handle_key(NavKey{NavKeyCode::Escape, 0, false, false});
    CHECK(!nav.creating_binder_file());

    /* Outliner mode: project mismatch ignored, dirty Outliner skipped, clean Outliner reloads. */
    r = nav.handle_key(NavKey{NavKeyCode::Tab, 0, false, false});
    CHECK(nav.mode() == NavMode::Outliner);
    CHECK(nav.active_project_name() == "SyncProj");
    CHECK(nav.from_homescreen());
    CHECK(!nav.on_project_synced(sd_root + "/OtherProj"));
    r = nav.handle_key(NavKey{NavKeyCode::Char, 's', false, false}); /* sets ws_dirty_ / index_dirty_ */
    CHECK(nav.outliner().is_dirty());
    CHECK(!nav.on_project_synced(proj));
    nav.open_outliner(proj, "SyncProj", "", "Manuscript/Scene 1.md");
    CHECK(!nav.outliner().is_dirty());
    CHECK(nav.on_project_synced(proj));

    /* Homescreen mode: refreshes stats while preserving home_new_row_. */
    nav.open_homescreen(sd_root, "SyncProj");
    CHECK(nav.mode() == NavMode::Homescreen);
    CHECK(nav.active_project_name() == "SyncProj");
    CHECK(nav.on_project_synced(proj));
    CHECK(nav.homescreen().selected() != nullptr);
    CHECK(nav.homescreen().selected()->doc_count == 2);
    nav.close();
    CHECK(nav.active_project_name().empty());

    ProjectIndex idx = index_load(proj);
    CHECK(idx.entries.size() == 2);
    CHECK(idx.entries.count("Manuscript/Scene 1.md") == 1);
    CHECK(idx.entries.count("Manuscript/Scene 2.md") == 1);
    CHECK(idx.entries["Manuscript/Scene 2.md"].words == 4);
    CHECK(idx.entries["Manuscript/Scene 2.md"].status == "revise");

    home.refresh(sd_root, "SyncProj");
    CHECK(home.selected() != nullptr);
    CHECK(home.selected()->doc_count == 2);
    CHECK(home.selected()->total_words == 7);
}

static void test_bl006_hide_word_smith_folder(const std::string &sd_root)
{
    std::string proj = sd_root + "/NovelWS";
    mkdir_p(proj);
    mkdir_p(proj + "/Manuscript");
    mkdir_p(proj + "/Word-Smith");
    mkdir_p(sd_root + "/Word-Smith");

    write_text(proj + "/Word-Smith/ws-structure.md",
               "<!-- wordsmith:structure:start -->\n"
               "### order: NovelWS/Manuscript\n"
               "- [[NovelWS/Manuscript/Scene 1.md]]\n\n"
               "### goals: notes\n"
               "- NovelWS/Manuscript/Scene 1.md — 1000 | draft\n"
               "<!-- wordsmith:structure:end -->\n");
    write_text(proj + "/Word-Smith/ws-settings.md", "# settings\n");
    write_text(sd_root + "/Word-Smith/ws-structure.md", "### order: root\n");
    write_text(proj + "/Manuscript/Scene 1.md", "One two three.\n");

    HomeScreenModel home;
    home.refresh(sd_root, "NovelWS");
    bool saw_ws_proj = false;
    uint32_t novel_docs = 0;
    for (const auto &r : home.rows()) {
        if (r.name == "Word-Smith") saw_ws_proj = true;
        if (r.name == "NovelWS") novel_docs = r.doc_count;
    }
    CHECK(!saw_ws_proj);
    CHECK(novel_docs == 1);

    NavController nav;
    nav.open_binder(proj, "NovelWS", "Manuscript/Scene 1.md");
    bool saw_ws_dir = false;
    bool saw_scene = false;
    bool has_draft_flag = false;
    for (const auto &r : nav.binder().rows()) {
        if (r.name == "Word-Smith" || r.name == "Word-Smith/") saw_ws_dir = true;
        if (r.rel_path == "Manuscript/Scene 1.md") {
            saw_scene = true;
            if (r.status == "draft") has_draft_flag = true;
        }
    }
    CHECK(!saw_ws_dir);
    CHECK(saw_scene);
    CHECK(has_draft_flag);

    /* Trigger Binder move picker ('m') on Scene 1.md and verify Word-Smith/ is excluded. */
    nav.handle_key({NavKeyCode::Down, 0, false, false});
    nav.handle_key({NavKeyCode::Char, 'm', false, false});
    bool saw_ws_target = false;
    for (const auto &t : nav.move_targets()) {
        if (t == "Word-Smith" || t.rfind("Word-Smith/", 0) == 0) saw_ws_target = true;
    }
    CHECK(!saw_ws_target);
}

static void test_rd016_wrap_around_navigation(const std::string &sd_root)
{
    std::string p1 = sd_root + "/WrapOne";
    std::string p2 = sd_root + "/WrapTwo";
    mkdir_p(p1 + "/Manuscript");
    mkdir_p(p2 + "/Manuscript");
    write_text(p1 + "/Manuscript/A.md", "alpha\n");
    write_text(p1 + "/Manuscript/B.md", "beta\n");
    write_text(p2 + "/Manuscript/C.md", "gamma\n");

    NavController nav;
    nav.open_homescreen(sd_root, "");
    size_t n_proj = nav.homescreen().rows().size();
    CHECK(n_proj >= 2);
    CHECK(nav.homescreen().cursor() == 0);
    CHECK(!nav.home_new_row_selected());

    /* Homescreen: Up from 0 wraps to + New project; Down from + New project wraps to 0 */
    nav.handle_key({NavKeyCode::Up, 0, false, false});
    CHECK(nav.home_new_row_selected());
    nav.handle_key({NavKeyCode::Down, 0, false, false});
    CHECK(!nav.home_new_row_selected());
    CHECK(nav.homescreen().cursor() == 0);

    /* Down past last project -> + New project -> Up -> last project */
    for (size_t i = 0; i < n_proj; ++i) {
        nav.handle_key({NavKeyCode::Down, 0, false, false});
    }
    CHECK(nav.home_new_row_selected());
    nav.handle_key({NavKeyCode::Up, 0, false, false});
    CHECK(!nav.home_new_row_selected());
    CHECK(nav.homescreen().cursor() == n_proj - 1);

    /* Binder: Up from 0 wraps to last; Down from last wraps to 0 */
    nav.open_binder(p1, "");
    size_t n_b = nav.binder().rows().size();
    CHECK(n_b >= 2);
    CHECK(nav.binder().cursor() == 0);
    nav.handle_key({NavKeyCode::Up, 0, false, false});
    CHECK(nav.binder().cursor() == n_b - 1);
    nav.handle_key({NavKeyCode::Down, 0, false, false});
    CHECK(nav.binder().cursor() == 0);

    /* Outliner: Up from 0 wraps to + New scene; Down from + New scene wraps to 0 */
    nav.open_outliner(p1, "Manuscript", "");
    size_t n_o = nav.outliner().items().size();
    CHECK(n_o == 2);
    CHECK(nav.outliner().cursor() == 0);
    CHECK(!nav.outliner_new_row_selected());
    nav.handle_key({NavKeyCode::Up, 0, false, false});
    CHECK(nav.outliner_new_row_selected());
    nav.handle_key({NavKeyCode::Down, 0, false, false});
    CHECK(!nav.outliner_new_row_selected());
    CHECK(nav.outliner().cursor() == 0);
}

static void test_us060_keymap_table_and_persistence(const std::string &sd_root)
{
    /* 1. Parse & format round-trips */
    KeyCombo c;
    CHECK(keymap_parse_combo("ctrl + m", c));
    CHECK(c.mod == KEYMAP_MOD_CTRL && c.kind == KeyKind::Char && c.code == 'm');
    CHECK(keymap_format_combo(c) == "Ctrl+M");

    CHECK(keymap_parse_combo("Ctrl+Shift+H", c));
    CHECK(c.mod == (KEYMAP_MOD_CTRL | KEYMAP_MOD_SHIFT) && c.code == 'h');
    CHECK(keymap_format_combo(c) == "Ctrl+Shift+H");

    CHECK(keymap_parse_combo("Cmd+Space", c));
    CHECK(c.mod == KEYMAP_MOD_GUI && c.kind == KeyKind::Special);
    CHECK(keymap_format_combo(c) == "Gui+Space");

    CHECK(keymap_parse_combo("F10", c));
    CHECK(c.mod == 0 && c.kind == KeyKind::Special);
    CHECK(keymap_format_combo(c) == "F10");

    CHECK(keymap_parse_combo("Ctrl++", c));
    CHECK(c.mod == KEYMAP_MOD_CTRL && c.kind == KeyKind::Char && c.code == '+');

    CHECK(!keymap_parse_combo("", c));
    CHECK(!keymap_parse_combo("BadMod+A", c));
    CHECK(!keymap_parse_combo("Ctrl+UnknownKey", c));

    /* 2. Modifier normalization (AltGr vs non-AltGr) */
    CHECK(keymap_normalize_mods(0x40 /* RALT */, true) == 0);
    CHECK(keymap_normalize_mods(0x40 /* RALT */, false) == KEYMAP_MOD_ALT);
    CHECK(keymap_normalize_mods(0x11 /* LCTRL|RCTRL */, true) == KEYMAP_MOD_CTRL);

    /* 3. Default bindings & dispatch */
    KeymapTable km;
    CHECK(km.get_str(KeyAction::GlobalMenu) == "Ctrl+M");
    CHECK(km.get_str(KeyAction::GlobalHelp) == "Ctrl+/");
    CHECK(km.get_str(KeyAction::GlobalSync) == "Ctrl+G");
    CHECK(km.get_str(KeyAction::GlobalSleep) == "Ctrl+P");
    CHECK(km.get_str(KeyAction::NavNewFile) == "N");
    CHECK(km.get_str(KeyAction::InspectorEdit) == "Enter");

    CHECK(km.dispatch(KeyContext::Global, KEYMAP_MOD_CTRL, 0, 'g') == KeyAction::GlobalSync);
    CHECK(km.dispatch(KeyContext::Global, KEYMAP_MOD_CTRL, 0, 'q') == KeyAction::None);
    CHECK(km.matches(KeyAction::InspectorEdit, 0, 0x58 /* KP_ENTER */, 0));

    /* 4. Reserved-key guard & conflict detection */
    std::string err;
    KeyCombo esc_combo, plain_a, alt_k, ctrl_g;
    CHECK(keymap_parse_combo("Esc", esc_combo));
    CHECK(keymap_parse_combo("a", plain_a));
    CHECK(keymap_parse_combo("Alt+K", alt_k));
    CHECK(keymap_parse_combo("Ctrl+G", ctrl_g));

    CHECK(!km.set(KeyAction::GlobalMenu, esc_combo, &err));
    CHECK(!err.empty());
    CHECK(!km.set(KeyAction::EditorSave, plain_a, &err));
    CHECK(!km.set(KeyAction::GlobalHelp, ctrl_g, &err)); /* conflicts with GlobalSync */
    CHECK(km.find_conflict(KeyAction::EditorSave, ctrl_g) == KeyAction::GlobalSync);

    /* Valid rebind */
    CHECK(km.set(KeyAction::GlobalMenu, alt_k, &err));
    CHECK(km.get_str(KeyAction::GlobalMenu) == "Alt+K");
    CHECK(km.dispatch(KeyContext::Global, KEYMAP_MOD_ALT, 0, 'k') == KeyAction::GlobalMenu);

    /* 5. Save & load round-trip */
    std::string km_root = sd_root + "/keymap_test";
    mkdir_p(km_root);
    CHECK(km.save(km_root));

    KeymapTable km2;
    KeymapLoadResult res = km2.load(km_root);
    CHECK(res.loaded_from_file);
    CHECK(res.conflict_count == 0);
    CHECK(res.ignored_count == 0);
    CHECK(km2.get_str(KeyAction::GlobalMenu) == "Alt+K");

    /* 6. Missing file falls back cleanly to defaults */
    KeymapTable km_missing;
    KeymapLoadResult res_missing = km_missing.load(sd_root + "/does_not_exist");
    CHECK(!res_missing.loaded_from_file);
    CHECK(km_missing.get_str(KeyAction::GlobalMenu) == "Ctrl+M");

    /* 7. Malformed JSON & conflict/reserved entries ignored safely */
    std::string bad_json_path = km_root + "/.pocketscribe/keymap.json";
    FILE *bf = fopen(bad_json_path.c_str(), "wb");
    CHECK(bf != nullptr);
    const char *bad_payload =
        "{\n"
        "  \"version\": 1,\n"
        "  \"bindings\": {\n"
        "    \"global.menu\": \"Alt+J\",\n"
        "    \"global.help\": \"Alt+J\",\n"
        "    \"editor.save\": \"x\",\n"
        "    \"unknown.action\": \"Ctrl+Q\"\n"
        "  }\n"
        "}\n";
    fwrite(bad_payload, 1, strlen(bad_payload), bf);
    fclose(bf);

    KeymapTable km_bad;
    KeymapLoadResult res_bad = km_bad.load(km_root);
    CHECK(res_bad.loaded_from_file);
    CHECK(res_bad.applied_count == 1);
    CHECK(res_bad.conflict_count == 1);
    CHECK(res_bad.ignored_count == 2);
    CHECK(km_bad.get_str(KeyAction::GlobalMenu) == "Alt+J");
    CHECK(km_bad.get_str(KeyAction::GlobalHelp) == "Ctrl+/");
    CHECK(km_bad.get_str(KeyAction::EditorSave) == "Ctrl+S");
}

static void test_us061_action_dispatch_routing(const std::string &sd_root)
{
    std::string p1 = sd_root + "/US061_Proj";
    mkdir_p(p1 + "/Manuscript");
    {
        FILE *f = fopen((p1 + "/Manuscript/Beat1.md").c_str(), "wb");
        CHECK(f != nullptr);
        const char *txt = "---\nflag: draft\n---\nHello\n";
        fwrite(txt, 1, strlen(txt), f);
        fclose(f);
    }

    KeymapTable &km = keymap_global();
    km.reset_defaults();

    KeyCombo c_a, c_v;
    CHECK(keymap_parse_combo("A", c_a));
    CHECK(keymap_parse_combo("V", c_v));
    CHECK(km.set(KeyAction::NavNewFile, c_a));
    CHECK(km.set(KeyAction::NavSwitchView, c_v));

    NavController nav;
    nav.open_binder(p1, "US061_Proj", "");
    CHECK(nav.mode() == NavMode::Binder);

    /* Remapped NavSwitchView ('v') switches Binder -> Outliner; old Tab does not */
    nav.handle_key({NavKeyCode::Tab, 0, false, false});
    CHECK(nav.mode() == NavMode::Binder);
    nav.handle_key({NavKeyCode::Char, 'v', false, false});
    CHECK(nav.mode() == NavMode::Outliner);

    /* Remapped NavNewFile ('a') enters create-scene prompt */
    nav.handle_key({NavKeyCode::Char, 'a', false, false});
    CHECK(nav.creating_scene());
    nav.handle_key({NavKeyCode::Escape, 0, false, false});

    km.reset_defaults();
}

static void test_us062_dynamic_footers(void)
{
    KeymapTable &km = keymap_global();
    km.reset_defaults();

    CHECK(HomeScreenModel::format_footer(80).find("New: [N]") != std::string::npos);
    CHECK(HomeScreenModel::format_footer(80).find("Menu: [Ctrl+M]") != std::string::npos);
    CHECK(BinderModel::format_footer(80).find("Outliner: [Tab]") != std::string::npos);
    CHECK(OutlinerModel::format_footer(80).find("Flag: [S]") != std::string::npos);

    KeyCombo c_alt_m, c_a, c_v, c_q;
    CHECK(keymap_parse_combo("Alt+M", c_alt_m));
    CHECK(keymap_parse_combo("A", c_a));
    CHECK(keymap_parse_combo("V", c_v));
    CHECK(keymap_parse_combo("Q", c_q));

    CHECK(km.set(KeyAction::GlobalMenu, c_alt_m));
    CHECK(km.set(KeyAction::NavNewFile, c_a));
    CHECK(km.set(KeyAction::NavSwitchView, c_v));
    CHECK(km.set(KeyAction::NavCycleFlag, c_q));

    CHECK(HomeScreenModel::format_footer(80).find("New: [A]") != std::string::npos);
    CHECK(HomeScreenModel::format_footer(80).find("Menu: [Alt+M]") != std::string::npos);
    CHECK(BinderModel::format_footer(80).find("File: [A]") != std::string::npos);
    CHECK(BinderModel::format_footer(80).find("Outliner: [V]") != std::string::npos);
    CHECK(OutlinerModel::format_footer(80).find("Binder: [V]") != std::string::npos);
    CHECK(OutlinerModel::format_footer(80).find("Flag: [Q]") != std::string::npos);

    km.reset_defaults();
}

static void test_us091_split_and_reference_keymap_dispatch(void)
{
    KeymapTable &km = keymap_global();
    km.reset_defaults();

    /* Ctrl+1..4 and Ctrl+/ must dispatch even when kb_layout_shortcut_char() returns 0 */
    CHECK(km.dispatch(KeyContext::Editor, KEYMAP_MOD_CTRL, 0x1E, 0) == KeyAction::EditorSplitNone);
    CHECK(km.dispatch(KeyContext::Editor, KEYMAP_MOD_CTRL, 0x1F, 0) == KeyAction::EditorSplitHalf);
    CHECK(km.dispatch(KeyContext::Editor, KEYMAP_MOD_CTRL, 0x20, 0) == KeyAction::EditorSplitCycle);
    CHECK(km.dispatch(KeyContext::Editor, KEYMAP_MOD_CTRL, 0x21, 0) == KeyAction::EditorSplitSwap);
    CHECK(km.dispatch(KeyContext::Editor, KEYMAP_MOD_CTRL, 0x2B, 0) == KeyAction::EditorSwitchPane);
    CHECK(km.dispatch(KeyContext::Editor, KEYMAP_MOD_ALT,  0x13, 'p') == KeyAction::EditorPinPicker);
    CHECK(km.dispatch(KeyContext::Inspector, KEYMAP_MOD_CTRL, 0x0E, 'k') == KeyAction::InspectorPinPicker);
    CHECK(km.dispatch(KeyContext::Global, KEYMAP_MOD_CTRL, 0x38, 0) == KeyAction::GlobalHelp);
}

static void test_us094_binder_mtime_sort_desc(const std::string &sd_root)
{
    std::string proj = sd_root + "/SortProject";
    mkdir_p(proj);
    auto write_with_mtime = [&](const char *name, time_t t) {
        std::string p = proj + "/" + name;
        FILE *f = fopen(p.c_str(), "wb");
        assert(f != nullptr);
        fprintf(f, "---\ntitle: %s\n---\n\nbody\n", name);
        fclose(f);
        struct utimbuf ub{t, t};
        assert(utime(p.c_str(), &ub) == 0);
    };
    write_with_mtime("older.md", 1700001000);
    write_with_mtime("tie_b.md", 1700002000);
    write_with_mtime("tie_a.md", 1700002000);
    write_with_mtime("newer.md", 1700003000);

    BinderModel bm;
    bm.load(proj, "SortProject", "");
    CHECK(bm.rows().size() == 4);
    CHECK(bm.rows()[0].rel_path == "newer.md");
    CHECK(bm.rows()[1].rel_path == "tie_a.md");
    CHECK(bm.rows()[2].rel_path == "tie_b.md");
    CHECK(bm.rows()[3].rel_path == "older.md");
}

int main(void)
{
    char tmpl[] = "/tmp/pocketscribe_phase5.XXXXXX";
    assert(mkdtemp(tmpl) != nullptr);
    std::string sd_root(tmpl);

    test_us017_cold_boot_and_esc_routing(sd_root);
    test_us018_us019_cards_binder_outliner_and_new_scene(sd_root);
    test_us021_binder_create_file_and_folder(sd_root);
    test_us022_binder_move_file(sd_root);
    test_rd008_sync_refresh_and_git_configured(sd_root);
    test_bl006_hide_word_smith_folder(sd_root);
    test_rd016_wrap_around_navigation(sd_root);
    test_us060_keymap_table_and_persistence(sd_root);
    test_us061_action_dispatch_routing(sd_root);
    test_us062_dynamic_footers();
    test_us091_split_and_reference_keymap_dispatch();
    test_us094_binder_mtime_sort_desc(sd_root);

    std::string cmd = "rm -rf '" + sd_root + "'";
    assert(system(cmd.c_str()) == 0);
    printf("phase5_test: PASS (%d checks)\n", g_checks);
    return 0;
}
