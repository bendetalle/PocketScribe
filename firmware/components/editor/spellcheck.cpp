#include "spellcheck.h"

#include "ps_fs.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <sys/stat.h>

namespace pocketscribe {

namespace {

/* Compact, original, sorted lowercase ASCII English core dictionary stored
 * in flash .rodata (0 bytes PSRAM). Writers can extend per project via
 * <project>/.pocketscribe/dictionary.txt. */
const char *const kCoreWords[] = {
    "a", "about", "above", "across", "act", "action", "after", "again",
    "against", "age", "ago", "air", "all", "almost", "alone", "along",
    "already", "also", "always", "am", "among", "an", "and", "another",
    "answer", "any", "anyone", "anything", "appear", "are", "area", "arm",
    "around", "arrive", "art", "as", "ask", "at", "away", "back", "bad",
    "be", "because", "become", "bed", "been", "before", "began", "begin",
    "behind", "believe", "below", "best", "better", "between", "big",
    "black", "blue", "body", "book", "both", "boy", "break", "breath",
    "bright", "bring", "brother", "brown", "build", "but", "by", "call",
    "came", "can", "car", "care", "carry", "case", "cat", "catch", "cause",
    "center", "certain", "chair", "change", "chapter", "character", "check",
    "child", "children", "city", "clean", "clear", "close", "cold", "color",
    "come", "coming", "common", "control", "corner", "could", "count",
    "country", "course", "cover", "create", "cross", "cut", "dark", "day",
    "dead", "deep", "desk", "did", "die", "different", "do", "does", "dog",
    "done", "door", "down", "draft", "draw", "dream", "drink", "drive",
    "drop", "dry", "during", "each", "early", "earth", "east", "easy",
    "eat", "edge", "edit", "editor", "end", "enough", "enter", "even",
    "evening", "ever", "every", "everything", "eye", "eyes", "face", "fact",
    "fall", "family", "far", "fast", "father", "fear", "feel", "feet",
    "felt", "few", "field", "fight", "figure", "file", "fill", "final",
    "find", "fine", "finger", "fire", "first", "five", "floor", "fly",
    "focus", "follow", "food", "foot", "for", "force", "forget", "form",
    "found", "four", "free", "friend", "from", "front", "full", "future",
    "game", "gave", "general", "get", "girl", "give", "glass", "go", "god",
    "going", "gold", "gone", "good", "got", "gray", "great", "green",
    "ground", "group", "grow", "guess", "had", "hair", "half", "hall",
    "hand", "hands", "happen", "happy", "hard", "has", "hat", "have", "he",
    "head", "hear", "heard", "heart", "heavy", "held", "hello", "help",
    "her", "here", "herself", "high", "hill", "him", "himself", "his",
    "history", "hold", "home", "hope", "horse", "hot", "hour", "house",
    "how", "however", "human", "hundred", "idea", "if", "important", "in",
    "ink", "inside", "instead", "into", "is", "it", "its", "itself", "job",
    "just", "keep", "kept", "key", "kill", "kind", "knew", "know", "land",
    "large", "last", "late", "laugh", "lay", "lead", "learn", "least",
    "leave", "left", "leg", "less", "let", "letter", "life", "light",
    "like", "line", "list", "listen", "little", "live", "long", "look",
    "looked", "lose", "lost", "lot", "love", "low", "made", "main", "make",
    "man", "many", "mark", "matter", "may", "maybe", "me", "mean", "meet",
    "memory", "men", "might", "mile", "mind", "minute", "miss", "moment",
    "money", "month", "moon", "more", "morning", "most", "mother", "move",
    "much", "music", "must", "my", "myself", "name", "near", "need",
    "never", "new", "next", "nice", "night", "no", "none", "north", "not",
    "note", "nothing", "notice", "now", "number", "of", "off", "often",
    "oh", "old", "on", "once", "one", "only", "open", "or", "order",
    "other", "our", "out", "outside", "over", "own", "page", "pain",
    "paper", "part", "pass", "past", "path", "pause", "pay", "people",
    "perhaps", "person", "pick", "picture", "piece", "place", "plan",
    "play", "please", "pocket", "point", "poor", "possible", "power",
    "press", "pretty", "problem", "project", "pull", "push", "put",
    "question", "quick", "quiet", "quite", "rain", "raise", "ran", "reach",
    "read", "ready", "real", "really", "reason", "receive", "red",
    "remember", "rest", "return", "right", "ring", "rise", "river", "road",
    "rock", "room", "round", "run", "running", "safe", "said", "same",
    "sat", "save", "saw", "say", "scene", "school", "screen", "sea",
    "search", "second", "see", "seem", "seen", "self", "send", "sense",
    "sent", "separate", "set", "seven", "several", "shadow", "shall", "she",
    "ship", "short", "should", "shoulder", "show", "shut", "side", "sight",
    "sign", "silence", "silent", "silver", "simple", "since", "single",
    "sister", "sit", "six", "size", "sky", "sleep", "slow", "small",
    "smile", "smoke", "snow", "so", "soft", "some", "someone", "something",
    "sometimes", "son", "song", "soon", "sorry", "sound", "south", "space",
    "speak", "spell", "spend", "spoke", "stand", "star", "start", "state",
    "stay", "step", "still", "stone", "stood", "stop", "story", "street",
    "strong", "study", "such", "sudden", "sun", "sure", "surface", "sweet",
    "sync", "system", "table", "take", "talk", "tall", "tea", "tell",
    "ten", "text", "than", "thank", "that", "the", "their", "them",
    "themselves", "then", "there", "these", "they", "thing", "think",
    "third", "this", "those", "though", "thought", "thousand", "three",
    "through", "throw", "time", "to", "today", "together", "told",
    "tomorrow", "tone", "tonight", "too", "took", "top", "touch", "toward",
    "town", "tree", "true", "try", "turn", "two", "under", "understand",
    "until", "up", "upon", "us", "use", "used", "very", "voice", "wait",
    "walk", "wall", "want", "warm", "was", "watch", "water", "way", "we",
    "wear", "week", "well", "went", "were", "west", "what", "when",
    "where", "whether", "which", "while", "white", "who", "whole", "whom",
    "whose", "why", "wide", "wife", "will", "win", "wind", "window",
    "wish", "with", "within", "without", "woman", "women", "wonder", "wood",
    "word", "words", "work", "world", "would", "write", "writer", "writing",
    "written", "wrong", "wrote", "year", "yellow", "yes", "yet", "you",
    "young", "your", "yourself",
};

constexpr size_t kCoreWordCount = sizeof(kCoreWords) / sizeof(kCoreWords[0]);

bool core_contains(const std::string &word)
{
    size_t lo = 0, hi = kCoreWordCount;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        int cmp = strcmp(kCoreWords[mid], word.c_str());
        if (cmp == 0) return true;
        if (cmp < 0) lo = mid + 1;
        else hi = mid;
    }
    return false;
}

bool is_word_char(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '\'';
}

/* Bounded Damerau-Levenshtein (optimal string alignment) distance using a
 * 3-row rolling buffer (147 bytes stack — safe on the LVGL task stack).
 * Returns max_dist + 1 early when distance exceeds max_dist. */
int edit_distance(const char *a, size_t alen, const char *b, size_t blen, int max_dist)
{
    if (alen > blen + (size_t)max_dist || blen > alen + (size_t)max_dist) {
        return max_dist + 1;
    }
    if (alen > kSpellMaxWordLen || blen > kSpellMaxWordLen) {
        return max_dist + 1;
    }
    uint8_t r0[kSpellMaxWordLen + 1];
    uint8_t r1[kSpellMaxWordLen + 1];
    uint8_t r2[kSpellMaxWordLen + 1];
    uint8_t *prev2 = r0;
    uint8_t *prev  = r1;
    uint8_t *cur   = r2;

    for (size_t j = 0; j <= blen; j++) prev[j] = (uint8_t)j;

    for (size_t i = 1; i <= alen; i++) {
        cur[0] = (uint8_t)i;
        int row_min = max_dist + 1;
        for (size_t j = 1; j <= blen; j++) {
            int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            int v = std::min({
                (int)prev[j] + 1,
                (int)cur[j - 1] + 1,
                (int)prev[j - 1] + cost
            });
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1]) {
                v = std::min(v, (int)prev2[j - 2] + 1);
            }
            cur[j] = (uint8_t)v;
            if (v < row_min) row_min = v;
        }
        if (row_min > max_dist) return max_dist + 1;
        uint8_t *tmp = prev2;
        prev2 = prev;
        prev = cur;
        cur = tmp;
    }
    return (int)prev[blen];
}

bool ensure_parent_dir(const std::string &path)
{
    size_t slash = path.find_last_of('/');
    if (slash == std::string::npos || slash == 0) return true;
    std::string dir = path.substr(0, slash);
    struct stat st = {};
    if (stat(dir.c_str(), &st) == 0) {
        return S_ISDIR(st.st_mode);
    }
    return mkdir(dir.c_str(), 0755) == 0;
}

} /* namespace */

size_t spellcheck_core_word_count()
{
    return kCoreWordCount;
}

const char *spellcheck_core_word_at(size_t index)
{
    return (index < kCoreWordCount) ? kCoreWords[index] : nullptr;
}

bool spellcheck_normalize_token(const char *raw, size_t len, std::string &out)
{
    out.clear();
    if (!raw || len == 0) return false;

    size_t s = 0, e = len;
    while (s < e && !std::isalpha((unsigned char)raw[s])) s++;
    while (e > s && !std::isalpha((unsigned char)raw[e - 1])) e--;
    size_t n = e - s;
    if (n <= 1 || n > kSpellMaxWordLen) return false;

    out.reserve(n);
    for (size_t i = s; i < e; i++) {
        unsigned char c = (unsigned char)raw[i];
        if (std::isalpha(c)) {
            out.push_back((char)std::tolower(c));
        } else if (c == '\'') {
            /* Ignore contractions as whole tokens to avoid false positives. */
            out.clear();
            return false;
        } else {
            /* Contains digits, symbols, or non-ASCII bytes: skip. */
            out.clear();
            return false;
        }
    }
    return true;
}

std::string SpellGlossary::path_for(const std::string &project_dir)
{
    if (project_dir.empty()) return "";
    if (project_dir.back() == '/') {
        return project_dir + ".pocketscribe/dictionary.txt";
    }
    return project_dir + "/.pocketscribe/dictionary.txt";
}

bool SpellGlossary::load(const std::string &project_dir)
{
    words_.clear();
    std::string path = path_for(project_dir);
    if (path.empty()) return false;
    std::string data;
    if (!ps_fs::read_file(path, data, 64u * 1024u)) return false;

    size_t pos = 0;
    while (pos < data.size()) {
        size_t nl = data.find('\n', pos);
        if (nl == std::string::npos) nl = data.size();
        std::string norm;
        if (spellcheck_normalize_token(data.data() + pos, nl - pos, norm)) {
            if (words_.size() < kSpellMaxGlossaryWords) {
                words_.push_back(norm);
            }
        }
        pos = nl + 1;
    }
    std::sort(words_.begin(), words_.end());
    words_.erase(std::unique(words_.begin(), words_.end()), words_.end());
    return true;
}

bool SpellGlossary::save(const std::string &project_dir) const
{
    std::string path = path_for(project_dir);
    if (path.empty() || !ensure_parent_dir(path)) return false;
    std::string out;
    for (const auto &w : words_) {
        out += w;
        out.push_back('\n');
    }
    return ps_fs::write_atomic(path, out);
}

bool SpellGlossary::contains(const std::string &word) const
{
    return std::binary_search(words_.begin(), words_.end(), word);
}

bool SpellGlossary::add(const std::string &word)
{
    std::string norm;
    if (!spellcheck_normalize_token(word.data(), word.size(), norm)) return false;
    if (words_.size() >= kSpellMaxGlossaryWords) return false;
    auto it = std::lower_bound(words_.begin(), words_.end(), norm);
    if (it != words_.end() && *it == norm) return false;
    words_.insert(it, norm);
    return true;
}

bool spellcheck_is_correct(const std::string &word, const SpellGlossary *glossary)
{
    std::string norm;
    if (!spellcheck_normalize_token(word.data(), word.size(), norm)) {
        return true; /* non-checkable tokens are treated as OK */
    }
    if (core_contains(norm)) return true;
    if (glossary && glossary->contains(norm)) return true;
    return false;
}

std::vector<std::string> spellcheck_suggest(const std::string &word,
                                            const SpellGlossary *glossary,
                                            size_t max_out)
{
    std::vector<std::string> out;
    if (max_out == 0) return out;
    std::string norm;
    if (!spellcheck_normalize_token(word.data(), word.size(), norm)) {
        return out;
    }

    struct Cand {
        int         dist;
        std::string word;
    };
    std::vector<Cand> cands;

    auto consider = [&](const char *cand, size_t cand_len) {
        if (cand_len == 0 || strcmp(cand, norm.c_str()) == 0) return;
        int d = edit_distance(norm.c_str(), norm.size(), cand, cand_len, 2);
        if (d <= 2) {
            cands.push_back(Cand{ d, std::string(cand, cand_len) });
        }
    };

    for (size_t i = 0; i < kCoreWordCount; i++) {
        consider(kCoreWords[i], strlen(kCoreWords[i]));
    }
    if (glossary) {
        for (const auto &gw : glossary->words()) {
            consider(gw.c_str(), gw.size());
        }
    }

    std::sort(cands.begin(), cands.end(), [](const Cand &a, const Cand &b) {
        if (a.dist != b.dist) return a.dist < b.dist;
        return a.word < b.word;
    });

    for (const auto &c : cands) {
        if (!out.empty() && out.back() == c.word) continue;
        out.push_back(c.word);
        if (out.size() >= max_out) break;
    }
    return out;
}

std::string spellcheck_word_at(const char *line, size_t len, int col)
{
    if (!line || len == 0 || col < 0) return "";
    size_t pos = (size_t)col;
    if (pos > len) pos = len;
    if (pos == len || !is_word_char(line[pos])) {
        if (pos > 0 && is_word_char(line[pos - 1])) pos--;
        else return "";
    }
    size_t s = pos, e = pos;
    while (s > 0 && is_word_char(line[s - 1])) s--;
    while (e < len && is_word_char(line[e])) e++;
    return std::string(line + s, e - s);
}

} /* namespace pocketscribe */
