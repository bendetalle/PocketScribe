/* Host unit tests for ws_structure.cpp (US-003 / BL-003). */

#include "ws_structure.h"
#include "frontmatter.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

using namespace pocketscribe;

static const char *SAMPLE_NOVEL_FIXTURE =
    "# My Private Vault Notes\n"
    "Keep this header outside the markers.\n\n"
    "<!-- wordsmith:structure:start -->\n"
    "This file is Word-Smith\xE2\x80\x99s manuscript structure.\n"
    "\n"
    "### colors: folders\n"
    "\n"
    "- Sample Novel/Manuscript \xE2\x80\x94 amber\n"
    "- Sample Novel/Research \xE2\x80\x94 sage\n"
    "\n"
    "### columns: user\n"
    "\n"
    "- synopsis\n"
    "- pov \xE2\x80\x94 text\n"
    "\n"
    "### goals: notes\n"
    "\n"
    "- Sample Novel/Manuscript/Act 1 - Opening.md \xE2\x80\x94 2000 \xC2\xB7 draft\n"
    "- Sample Novel/Manuscript/Test 2.md \xE2\x80\x94 1500 \xC2\xB7 revise\n"
    "\n"
    "### order: Sample Novel\n"
    "\n"
    "- Sample Novel/Manuscript/Act 1 - Opening.md\n"
    "- Sample Novel/Manuscript/Test 2.md\n"
    "- Sample Novel/Research/Timeline.md\n"
    "\n"
    "### targets: folders\n"
    "\n"
    "- Sample Novel/Manuscript \xE2\x80\x94 80000\n"
    "\n"
    "<!-- wordsmith:structure:end -->\n"
    "\n"
    "Footer note outside markers.\n";

static void write_text(const std::string &path, const std::string &text)
{
    FILE *f = fopen(path.c_str(), "wb");
    assert(f != nullptr);
    assert(fwrite(text.data(), 1, text.size(), f) == text.size());
    fclose(f);
}

static std::string read_text(const std::string &path)
{
    FILE *f = fopen(path.c_str(), "rb");
    assert(f != nullptr);
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    std::string s((size_t)sz, '\0');
    if (sz > 0) assert(fread(&s[0], 1, (size_t)sz, f) == (size_t)sz);
    fclose(f);
    return s;
}

static void test_sample_novel_fixture_roundtrip()
{
    WsStructureDoc doc = ws_parse(SAMPLE_NOVEL_FIXTURE, strlen(SAMPLE_NOVEL_FIXTURE));
    assert(doc.has_markers);
    assert(!doc.legacy_export_markers);

    /* Order preserves spaces and nested paths under ### order: Sample Novel (BL-003) */
    auto order = ws_get_order(doc, "Sample Novel");
    assert(order.size() == 3);
    assert(order[0] == "Sample Novel/Manuscript/Act 1 - Opening.md");
    assert(order[1] == "Sample Novel/Manuscript/Test 2.md");
    assert(order[2] == "Sample Novel/Research/Timeline.md");

    /* Goals split at LAST separator so "Act 1 - Opening.md" parses cleanly */
    WsNoteGoal g1 = ws_get_note_goal(doc, "Sample Novel/Manuscript/Act 1 - Opening.md");
    assert(g1.target == 2000);
    assert(g1.flag == "draft");

    WsNoteGoal g2 = ws_get_note_goal(doc, "Sample Novel/Manuscript/Test 2.md");
    assert(g2.target == 1500);
    assert(g2.flag == "revise");

    /* Folder target & user columns */
    assert(ws_get_folder_target(doc, "Sample Novel/Manuscript") == 80000);
    auto cols = ws_get_user_columns(doc);
    assert(cols.size() == 2);
    assert(cols[0] == "synopsis");
    assert(cols[1] == "pov");

    /* Reorder Test 2.md up by 1 */
    assert(ws_move_in_order(doc, "Sample Novel", "Sample Novel/Manuscript/Test 2.md", -1));

    /* Write atomically to temp file and verify markers & untouched sections */
    char tmpl[] = "/tmp/ws_struct_test.XXXXXX";
    assert(mkdtemp(tmpl) != nullptr);
    std::string ws_path = std::string(tmpl) + "/ws-structure.md";
    assert(ws_save_file_atomic(doc, ws_path));

    std::string saved = read_text(ws_path);
    assert(saved.find("<!-- wordsmith:structure:start -->") != std::string::npos);
    assert(saved.find("<!-- wordsmith:structure:end -->") != std::string::npos);
    assert(saved.find("# My Private Vault Notes\nKeep this header outside the markers.") != std::string::npos);
    assert(saved.find("Footer note outside markers.\n") != std::string::npos);
    assert(saved.find("- Sample Novel/Manuscript \xE2\x80\x94 amber\n") != std::string::npos);
    assert(saved.find("- pov \xE2\x80\x94 text\n") != std::string::npos);
    assert(saved.find("- synopsis\n") != std::string::npos);

    /* Re-parse saved file and check new order */
    WsStructureDoc doc2 = ws_load_file(ws_path);
    auto order2 = ws_get_order(doc2, "Sample Novel");
    assert(order2.size() == 3);
    assert(order2[0] == "Sample Novel/Manuscript/Test 2.md");
    assert(order2[1] == "Sample Novel/Manuscript/Act 1 - Opening.md");
    assert(order2[2] == "Sample Novel/Research/Timeline.md");

    /* Emptying a section must NOT emit an empty ### header */
    ws_set_order(doc2, "Sample Novel", {});
    std::string saved_empty = ws_serialize(doc2);
    assert(saved_empty.find("### order: Sample Novel") == std::string::npos);

    std::string cmd = "rm -rf '" + std::string(tmpl) + "'";
    assert(system(cmd.c_str()) == 0);
}

static void test_incremental_index_cache()
{
    char tmpl[] = "/tmp/ws_index_test.XXXXXX";
    assert(mkdtemp(tmpl) != nullptr);
    std::string root = tmpl;

    assert(mkdir((root + "/Manuscript").c_str(), 0755) == 0);
    assert(mkdir((root + "/Research").c_str(), 0755) == 0);

    write_text(root + "/ws-structure.md", SAMPLE_NOVEL_FIXTURE);
    write_text(root + "/Manuscript/Act 1 - Opening.md",
               "---\nsynopsis: Storm at the station.\npov: Elena\n---\nThe rain fell hard tonight.\n");
    write_text(root + "/Manuscript/Test 2.md",
               "---\nsynopsis: Telegram discovered.\n---\nOne two three four.\n");
    write_text(root + "/Research/Timeline.md",
               "1912: Train arrives in Vienna.\n");

    WsStructureDoc ws = ws_load_file(root + "/ws-structure.md");
    ProjectIndex idx = index_load(root);
    assert(idx.entries.empty());

    /* First refresh parses all 3 .md files (skipping ws-structure.md) */
    IndexRefreshStats s1 = index_refresh(root, idx, &ws, "Sample Novel");
    assert(s1.total_files == 3);
    assert(s1.reparsed == 3);
    assert(s1.cached_hits == 0);
    assert(idx.entries.size() == 3);

    const auto &e1 = idx.entries["Manuscript/Act 1 - Opening.md"];
    assert(e1.title == "Act 1 - Opening");
    assert(e1.synopsis == "Storm at the station.");
    assert(e1.status == "draft");    /* from ws-structure.md goals: notes */
    assert(e1.target == 2000);       /* from ws-structure.md goals: notes */
    assert(e1.words == 5);
    assert(e1.body_offset > 0);

    /* Save and reload .pocketscribe/index.json */
    assert(index_save(root, idx));
    ProjectIndex idx2 = index_load(root);
    assert(idx2.entries.size() == 3);
    assert(idx2.entries["Manuscript/Act 1 - Opening.md"].synopsis == "Storm at the station.");

    /* Second refresh with unchanged files: 100% cache hits, 0 reparsed */
    IndexRefreshStats s2 = index_refresh(root, idx2, &ws, "Sample Novel");
    assert(s2.total_files == 3);
    assert(s2.cached_hits == 3);
    assert(s2.reparsed == 0);

    /* Modify ONLY Test 2.md (change size) -> only 1 entry reparsed */
    write_text(root + "/Manuscript/Test 2.md",
               "---\nsynopsis: Updated telegram note.\n---\nOne two three four five six.\n");
    IndexRefreshStats s3 = index_refresh(root, idx2, &ws, "Sample Novel");
    assert(s3.total_files == 3);
    assert(s3.cached_hits == 2);
    assert(s3.reparsed == 1);
    assert(idx2.entries["Manuscript/Test 2.md"].synopsis == "Updated telegram note.");
    assert(idx2.entries["Manuscript/Test 2.md"].words == 6);

    /* Delete Research/Timeline.md -> removed from index */
    assert(unlink((root + "/Research/Timeline.md").c_str()) == 0);
    IndexRefreshStats s4 = index_refresh(root, idx2, &ws, "Sample Novel");
    assert(s4.total_files == 2);
    assert(s4.removed == 1);
    assert(idx2.entries.size() == 2);

    std::string cmd = "rm -rf '" + root + "'";
    assert(system(cmd.c_str()) == 0);
}

int main()
{
    test_sample_novel_fixture_roundtrip();
    test_incremental_index_cache();
    printf("ws_structure host tests: ALL PASSED\n");
    return 0;
}
