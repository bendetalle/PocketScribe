#include "spellcheck.h"
#include "keymap.h"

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

static void test_core_sorted()
{
    size_t n = spellcheck_core_word_count();
    CHECK(n > 200);
    for (size_t i = 1; i < n; i++) {
        const char *prev = spellcheck_core_word_at(i - 1);
        const char *cur = spellcheck_core_word_at(i);
        if (strcmp(prev, cur) >= 0) {
            fprintf(stderr, "Core dictionary not strictly sorted at %zu: '%s' >= '%s'\n",
                    i, prev, cur);
            exit(1);
        }
        g_checks++;
    }
}

static void test_lookup_and_normalize()
{
    std::string norm;
    CHECK(spellcheck_normalize_token("\"Chapter!\"", 10, norm));
    CHECK(norm == "chapter");

    CHECK(!spellcheck_normalize_token("a", 1, norm));
    CHECK(!spellcheck_normalize_token("123", 3, norm));
    CHECK(!spellcheck_normalize_token("don't", 5, norm));
    CHECK(!spellcheck_normalize_token("v0.22", 5, norm));

    CHECK(spellcheck_is_correct("Writing"));
    CHECK(spellcheck_is_correct("chapter."));
    CHECK(spellcheck_is_correct("1234")); /* non-checkable ignored */
    CHECK(spellcheck_is_correct("don't")); /* contraction ignored */
    CHECK(!spellcheck_is_correct("wrting"));
    CHECK(!spellcheck_is_correct("chpter"));
}

static void test_suggestions()
{
    auto s1 = spellcheck_suggest("hte");
    CHECK(!s1.empty());
    bool found_the = false;
    for (const auto &w : s1) {
        if (w == "the") found_the = true;
    }
    CHECK(found_the);

    auto s2 = spellcheck_suggest("wrting");
    CHECK(!s2.empty());
    bool found_writing = false;
    for (const auto &w : s2) {
        if (w == "writing") found_writing = true;
    }
    CHECK(found_writing);

    auto s3 = spellcheck_suggest("chpter");
    CHECK(!s3.empty());
    CHECK(s3[0] == "chapter");
    CHECK(s3.size() <= kSpellMaxSuggestions);
}

static void test_glossary(const std::string &proj_dir)
{
    SpellGlossary g;
    CHECK(g.add("Eldoria"));
    CHECK(!g.add("eldoria")); /* deduplicated */
    CHECK(g.add("starforge"));
    CHECK(!g.add("123"));     /* ignored */
    CHECK(g.save(proj_dir));

    SpellGlossary g2;
    CHECK(g2.load(proj_dir));
    CHECK(g2.words().size() == 2);
    CHECK(spellcheck_is_correct("Eldoria", &g2));
    CHECK(!spellcheck_is_correct("Eldoria", nullptr));

    auto sg = spellcheck_suggest("eldora", &g2);
    CHECK(!sg.empty());
    CHECK(sg[0] == "eldoria");
}

static void test_word_at()
{
    const char *line = "Hello, wrting world!";
    size_t len = strlen(line);
    CHECK(spellcheck_word_at(line, len, 0) == "Hello");
    CHECK(spellcheck_word_at(line, len, 8) == "wrting");
    CHECK(spellcheck_word_at(line, len, 13) == "wrting"); /* right edge */
    CHECK(spellcheck_word_at(line, len, 6) == "");       /* space after comma */
}

static void test_keymap()
{
    KeymapTable km;
    CHECK(km.get_str(KeyAction::EditorSpellcheck) == "Ctrl+J");
    const auto *meta = keymap_find_action_by_id("editor.spellcheck");
    CHECK(meta != nullptr);
    CHECK(meta->action == KeyAction::EditorSpellcheck);
}

int main(void)
{
    char tmpl[] = "/tmp/ps_rd017_test_XXXXXX";
    char *dir = mkdtemp(tmpl);
    CHECK(dir != nullptr);
    std::string proj(dir);

    test_core_sorted();
    test_lookup_and_normalize();
    test_suggestions();
    test_glossary(proj);
    test_word_at();
    test_keymap();

    remove(SpellGlossary::path_for(proj).c_str());
    rmdir((proj + "/.pocketscribe").c_str());
    rmdir(proj.c_str());

    printf("spellcheck host tests: ALL PASSED (%d checks)\n", g_checks);
    return 0;
}
