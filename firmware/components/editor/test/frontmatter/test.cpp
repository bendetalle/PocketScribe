/* Host unit tests for frontmatter.cpp (US-002 / BL-002). */

#include "frontmatter.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

using namespace pocketscribe;

static void test_basic_split_and_strict_fence()
{
    const char *md =
        "---\n"
        "synopsis: She reads the forged telegram.\n"
        "pov: Elena\n"
        "tags:\n"
        "  - noir\n"
        "  - vienna\n"
        "---\n"
        "\n"
        "The rain drummed against the cafe window.\n";

    size_t len = strlen(md);
    size_t off = fm_find_body_offset(md, len);
    assert(off > 0);
    assert(std::string(md + off) == "\nThe rain drummed against the cafe window.\n");

    FrontmatterDoc doc = fm_parse(md, len);
    assert(doc.has_frontmatter);
    assert(doc.body_offset == off);
    assert(!doc.use_crlf);

    std::string val;
    assert(fm_get(doc, "synopsis", val) && val == "She reads the forged telegram.");
    assert(fm_get(doc, "pov", val) && val == "Elena");
    assert(!fm_get(doc, "nonexistent", val));

    auto tags = fm_get_list(doc, "tags");
    assert(tags.size() == 2);
    assert(tags[0] == "noir");
    assert(tags[1] == "vienna");
}

static void test_dots_closer_rejected_bl002()
{
    /* BL-002: Word-Smith only closes frontmatter on ---, NEVER on ... */
    const char *md =
        "---\n"
        "synopsis: Broken closer\n"
        "...\n"
        "Prose that Word-Smith would count as zero words.\n";

    size_t len = strlen(md);
    assert(fm_find_body_offset(md, len) == 0);
    FrontmatterDoc doc = fm_parse(md, len);
    assert(!doc.has_frontmatter);
    assert(doc.body_offset == 0);
}

static void test_edit_preserves_unknown_keys_and_strict_fence()
{
    const char *md =
        "---\n"
        "# Scene metadata\n"
        "pov: Elena\n"
        "synopsis: Old synopsis\n"
        "custom_prop: keep me verbatim\n"
        "tags:\n"
        "  - act1\n"
        "  - suspense\n"
        "---\n"
        "The rain drummed against the cafe window.\n";

    size_t len = strlen(md);
    FrontmatterDoc doc = fm_parse(md, len);
    fm_set(doc, "synopsis", "New synopsis: forged telegram #urgent");

    std::string out = fm_write_document(doc, md, len);
    /* Must close with --- and NEVER ... */
    assert(out.find("...") == std::string::npos);
    assert(out.find("# Scene metadata\n") != std::string::npos);
    assert(out.find("pov: Elena\n") != std::string::npos);
    assert(out.find("custom_prop: keep me verbatim\n") != std::string::npos);
    assert(out.find("tags:\n  - act1\n  - suspense\n") != std::string::npos);
    assert(out.find("---\nThe rain drummed against the cafe window.\n") != std::string::npos);

    /* Re-parse and verify round-trip of quoted value */
    FrontmatterDoc doc2 = fm_parse(out.c_str(), out.size());
    assert(doc2.has_frontmatter);
    std::string syn;
    assert(fm_get(doc2, "synopsis", syn));
    assert(syn == "New synopsis: forged telegram #urgent");
    assert(std::string(out.c_str() + doc2.body_offset) ==
           "The rain drummed against the cafe window.\n");
}

static void test_clear_deletes_key_never_empty_string()
{
    const char *md =
        "---\n"
        "pov: Elena\n"
        "synopsis: Temporary note\n"
        "---\n"
        "Body text.\n";

    size_t len = strlen(md);
    FrontmatterDoc doc = fm_parse(md, len);
    fm_set(doc, "synopsis", "");

    assert(!fm_has(doc, "synopsis"));
    std::string out = fm_write_document(doc, md, len);
    assert(out.find("synopsis") == std::string::npos);
    assert(out == "---\npov: Elena\n---\nBody text.\n");

    /* Clearing the final key removes the frontmatter block completely */
    fm_set(doc, "pov", "");
    std::string out2 = fm_write_document(doc, md, len);
    assert(out2 == "Body text.\n");
}

static void test_add_frontmatter_to_plain_markdown()
{
    const char *md = "Chapter one begins in rain.\n";
    size_t len = strlen(md);
    FrontmatterDoc doc = fm_parse(md, len);
    assert(!doc.has_frontmatter);
    assert(doc.body_offset == 0);

    fm_set(doc, "synopsis", "Opening scene");
    std::string out = fm_write_document(doc, md, len);
    assert(out == "---\nsynopsis: Opening scene\n---\nChapter one begins in rain.\n");
}

static void test_crlf_and_prose_word_count()
{
    const char *md =
        "---\r\n"
        "synopsis: Five words in frontmatter here\r\n"
        "---\r\n"
        "One two three.\r\n"
        "```cpp\r\n"
        "int not_counted = 42;\r\n"
        "```\r\n"
        "$$\r\n"
        "E = mc^2\r\n"
        "$$\r\n"
        "Four five.\r\n";

    size_t len = strlen(md);
    FrontmatterDoc doc = fm_parse(md, len);
    assert(doc.has_frontmatter);
    assert(doc.use_crlf);
    assert(fm_count_prose_words(md, len) == 5);

    fm_set(doc, "status", "Draft");
    std::string out = fm_write_document(doc, md, len);
    assert(out.find("status: Draft\r\n---\r\nOne two three.\r\n") != std::string::npos);
}

int main()
{
    test_basic_split_and_strict_fence();
    test_dots_closer_rejected_bl002();
    test_edit_preserves_unknown_keys_and_strict_fence();
    test_clear_deletes_key_never_empty_string();
    test_add_frontmatter_to_plain_markdown();
    test_crlf_and_prose_word_count();
    printf("frontmatter host tests: ALL PASSED\n");
    return 0;
}
