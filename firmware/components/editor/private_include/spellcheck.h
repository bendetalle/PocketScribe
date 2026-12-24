#pragma once

/* spellcheck.h -- Zero-PSRAM flash-resident offline spellcheck engine &
 * per-project custom glossary (RD-017).
 *
 * Strictly on-demand: never called from editor.cpp or the keystroke hot path.
 * Uses a self-contained sorted .rodata English core list (0 bytes PSRAM,
 * zero external license dependencies) plus an optional per-project custom
 * word list at <project>/.pocketscribe/dictionary.txt (one word per line).
 */

#include <cstddef>
#include <string>
#include <vector>

namespace pocketscribe {

static constexpr size_t kSpellMaxWordLen      = 48u;
static constexpr size_t kSpellMaxSuggestions  = 5u;
static constexpr size_t kSpellMaxGlossaryWords = 1024u;

class SpellGlossary {
public:
    static std::string path_for(const std::string &project_dir);

    void clear() { words_.clear(); }
    bool load(const std::string &project_dir);
    bool save(const std::string &project_dir) const;

    bool contains(const std::string &word) const;
    bool add(const std::string &word);

    const std::vector<std::string> &words() const { return words_; }

private:
    std::vector<std::string> words_; /* sorted, lowercase ASCII */
};

/* Core dictionary introspection (primarily for host unit tests). */
size_t spellcheck_core_word_count();
const char *spellcheck_core_word_at(size_t index);

/* Normalize an ASCII token (strip surrounding punctuation, lowercase).
 * Returns false if the token is empty, too long, or non-checkable
 * (e.g. digits, URLs, short 1-char tokens). */
bool spellcheck_normalize_token(const char *raw, size_t len, std::string &out);

/* True if word is recognized (or non-checkable / ignored). */
bool spellcheck_is_correct(const std::string &word,
                           const SpellGlossary *glossary = nullptr);

/* Return up to max_out (default 5) ranked typo suggestions (Damerau-Levenshtein
 * distance <= 2) from the core dictionary and optional custom glossary. */
std::vector<std::string> spellcheck_suggest(const std::string &word,
                                            const SpellGlossary *glossary = nullptr,
                                            size_t max_out = kSpellMaxSuggestions);

/* Extract the ASCII word touching col on line[0..len). */
std::string spellcheck_word_at(const char *line, size_t len, int col);

} /* namespace pocketscribe */
