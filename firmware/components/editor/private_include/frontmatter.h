#pragma once

/* frontmatter.h -- Word-Smith-compatible YAML frontmatter splitter,
 * parser, and lossless writer for PocketScribe.
 *
 * Word-Smith invariant (verified against word-smith/src/core/text-engine.ts):
 *   - Frontmatter opens ONLY on line 1 matching /^---\s*$/
 *   - Frontmatter closes ONLY on a subsequent line matching /^---\s*$/
 *   - YAML "..." is NEVER used as a closer (breaks Word-Smith word counts).
 *   - Clearing a key DELETES it rather than writing an empty value.
 *   - Unknown keys, YAML lists, multiline scalars, and comments are
 *     preserved verbatim in original order on write-back.
 */

#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

namespace pocketscribe {

struct FmEntry {
    std::string key;       /* empty for comments / blank lines */
    std::string raw_lines; /* verbatim lines (without trailing newline) */
    bool        is_kv = false;
};

struct FrontmatterDoc {
    bool                 has_frontmatter = false;
    size_t               body_offset     = 0;     /* byte offset where prose starts */
    bool                 use_crlf        = false; /* detected line ending style */
    std::vector<FmEntry> entries;
};

/* Fast O(frontmatter) scan: returns byte offset where prose begins (0 if no
 * valid --- ... --- frontmatter block starts on line 1). */
size_t fm_find_body_offset(const char *data, size_t len);

/* Parse frontmatter from a Markdown document buffer. */
FrontmatterDoc fm_parse(const char *data, size_t len);

/* Get a scalar property value (unquoted). Returns false if key is absent. */
bool fm_get(const FrontmatterDoc &doc, const std::string &key, std::string &out_value);

/* Get list values (e.g. tags: [a, b] or block sequence). */
std::vector<std::string> fm_get_list(const FrontmatterDoc &doc, const std::string &key);

/* Check if a key exists. */
bool fm_has(const FrontmatterDoc &doc, const std::string &key);

/* Set a scalar property value. If value is empty, DELETES the key instead
 * of writing an empty string. Updates in-place if present, else appends. */
void fm_set(FrontmatterDoc &doc, const std::string &key, const std::string &value);

/* Delete a key if present. Returns true if a key was removed. */
bool fm_delete(FrontmatterDoc &doc, const std::string &key);

/* Serialize frontmatter block including opening and closing --- fences.
 * Returns empty string if there are no entries. Always closes with ---. */
std::string fm_serialize(const FrontmatterDoc &doc);

/* Reassemble full Markdown file from updated frontmatter + original prose body. */
std::string fm_write_document(const FrontmatterDoc &doc, const char *orig_data, size_t orig_len);

/* Count prose words in a Markdown document, excluding YAML frontmatter,
 * fenced code blocks (``` / ~~~), and $$ math blocks (matching Word-Smith). */
uint32_t fm_count_prose_words(const char *data, size_t len);

} /* namespace pocketscribe */
