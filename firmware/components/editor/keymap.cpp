/* keymap.cpp -- Action-dispatch keymap table & .pocketscribe/keymap.json (US-060). */
#include "keymap.h"
#include "ps_fs.h"
#include "ps_json.h"

#include <cctype>
#include <cstdio>
#include <cstring>
#include <strings.h>
#include <sys/stat.h>
#include <utility>
#include <vector>

namespace pocketscribe {

/* HID keycodes matching ble_keyboard.h (kept self-contained for host tests). */
namespace {
constexpr uint8_t HID_ENTER     = 0x28;
constexpr uint8_t HID_ESCAPE    = 0x29;
constexpr uint8_t HID_BACKSPACE = 0x2A;
constexpr uint8_t HID_TAB       = 0x2B;
constexpr uint8_t HID_SPACE     = 0x2C;
constexpr uint8_t HID_F1        = 0x3A;
constexpr uint8_t HID_F12       = 0x45;
constexpr uint8_t HID_HOME      = 0x4A;
constexpr uint8_t HID_PAGEUP    = 0x4B;
constexpr uint8_t HID_DELETE    = 0x4C;
constexpr uint8_t HID_END       = 0x4D;
constexpr uint8_t HID_PAGEDOWN  = 0x4E;
constexpr uint8_t HID_RIGHT     = 0x4F;
constexpr uint8_t HID_LEFT      = 0x50;
constexpr uint8_t HID_DOWN      = 0x51;
constexpr uint8_t HID_UP        = 0x52;
constexpr uint8_t HID_KP_ENTER  = 0x58;

constexpr uint8_t RAW_LCTRL  = 0x01;
constexpr uint8_t RAW_LSHIFT = 0x02;
constexpr uint8_t RAW_LALT   = 0x04;
constexpr uint8_t RAW_LGUI   = 0x08;
constexpr uint8_t RAW_RCTRL  = 0x10;
constexpr uint8_t RAW_RSHIFT = 0x20;
constexpr uint8_t RAW_RALT   = 0x40;
constexpr uint8_t RAW_RGUI   = 0x80;
} // namespace

static const KeyActionMeta kActionTable[] = {
    /* Global */
    { KeyAction::GlobalMenu,         KeyContext::Global,    "global.menu",          "Menu",                  "Ctrl+M" },
    { KeyAction::GlobalHelp,         KeyContext::Global,    "global.help",          "Help",                  "Ctrl+/" },
    { KeyAction::GlobalSync,         KeyContext::Global,    "global.sync",          "Synchronize",           "Ctrl+G" },
    { KeyAction::GlobalSleep,        KeyContext::Global,    "global.sleep",         "Sleep now",             "Ctrl+P" },
    { KeyAction::GlobalRefresh,      KeyContext::Global,    "global.refresh",       "Full E-Ink refresh",    "Ctrl+R" },

    /* Editor */
    { KeyAction::EditorSave,         KeyContext::Editor,    "editor.save",          "Save",                  "Ctrl+S" },
    { KeyAction::EditorFind,         KeyContext::Editor,    "editor.find",          "Find",                  "Ctrl+F" },
    { KeyAction::EditorFindReplace,  KeyContext::Editor,    "editor.find_replace",  "Find & Replace",        "Ctrl+Shift+H" },
    { KeyAction::EditorFocusMode,    KeyContext::Editor,    "editor.focus_mode",    "Focus Mode",            "Ctrl+H" },
    { KeyAction::EditorUndo,         KeyContext::Editor,    "editor.undo",          "Undo",                  "Ctrl+Z" },
    { KeyAction::EditorRedo,         KeyContext::Editor,    "editor.redo",          "Redo",                  "Ctrl+Y" },
    { KeyAction::EditorSelectAll,    KeyContext::Editor,    "editor.select_all",    "Select All",            "Ctrl+A" },
    { KeyAction::EditorCopy,         KeyContext::Editor,    "editor.copy",          "Copy",                  "Ctrl+C" },
    { KeyAction::EditorCut,          KeyContext::Editor,    "editor.cut",           "Cut",                   "Ctrl+X" },
    { KeyAction::EditorPaste,        KeyContext::Editor,    "editor.paste",         "Paste",                 "Ctrl+V" },
    { KeyAction::EditorHomescreen,   KeyContext::Editor,    "editor.homescreen",    "Homescreen",            "Alt+H" },
    { KeyAction::EditorBinder,       KeyContext::Editor,    "editor.binder",        "Folder Binder",         "Alt+B" },
    { KeyAction::EditorOutliner,     KeyContext::Editor,    "editor.outliner",      "Scene Outliner",        "Alt+O" },
    { KeyAction::EditorPinPicker,    KeyContext::Editor,    "editor.pin_picker",    "Pin Reference",         "Alt+P" },
    { KeyAction::EditorFileInfo,     KeyContext::Editor,    "editor.file_info",     "File Info",             "Alt+I" },
    { KeyAction::EditorSplitNone,    KeyContext::Editor,    "editor.split_none",    "Single Pane",           "Ctrl+1" },
    { KeyAction::EditorSplitHalf,    KeyContext::Editor,    "editor.split_half",    "Split 50/50",           "Ctrl+2" },
    { KeyAction::EditorSplitCycle,   KeyContext::Editor,    "editor.split_cycle",   "Split 2/3 <-> 1/3",     "Ctrl+3" },
    { KeyAction::EditorSplitSwap,    KeyContext::Editor,    "editor.split_swap",    "Swap Panes",            "Ctrl+4" },
    { KeyAction::EditorSwitchPane,   KeyContext::Editor,    "editor.switch_pane",   "Switch Pane",           "Ctrl+Tab" },
    { KeyAction::EditorCycleLayout,  KeyContext::Editor,    "editor.cycle_layout",  "Cycle Keyboard Layout", "Ctrl+L" },

    /* Nav */
    { KeyAction::NavNewFile,         KeyContext::Nav,       "nav.new_file",         "New File / Beat",       "N" },
    { KeyAction::NavNewFolder,       KeyContext::Nav,       "nav.new_folder",       "New Folder",            "F" },
    { KeyAction::NavMoveItem,        KeyContext::Nav,       "nav.move_item",        "Move File",             "M" },
    { KeyAction::NavDeleteItem,      KeyContext::Nav,       "nav.delete_item",      "Delete",                "X" },
    { KeyAction::NavEditItem,        KeyContext::Nav,       "nav.edit_item",        "Edit",                  "E" },
    { KeyAction::NavCycleFlag,       KeyContext::Nav,       "nav.cycle_flag",       "Cycle Flag",            "S" },
    { KeyAction::NavReorderUp,       KeyContext::Nav,       "nav.reorder_up",       "Move Up",               "Alt+Up" },
    { KeyAction::NavReorderDown,     KeyContext::Nav,       "nav.reorder_down",     "Move Down",             "Alt+Down" },
    { KeyAction::NavSwitchView,      KeyContext::Nav,       "nav.switch_view",      "Switch Binder/Outliner","Tab" },

    /* Inspector */
    { KeyAction::InspectorEdit,      KeyContext::Inspector, "inspector.edit",       "Edit Field",            "Enter" },
    { KeyAction::InspectorPinPicker, KeyContext::Inspector, "inspector.pin_picker", "Pin Note",              "Ctrl+K" },
    { KeyAction::InspectorUnpin,     KeyContext::Inspector, "inspector.unpin",      "Unpin",                 "U" },
};

static constexpr size_t kActionTableLen = sizeof(kActionTable) / sizeof(kActionTable[0]);

struct SpecialKeyName {
    uint8_t     keycode;
    const char *name;
    const char *alias;
};

static const SpecialKeyName kSpecialKeys[] = {
    { HID_ENTER,     "Enter",     "Return" },
    { HID_ESCAPE,    "Esc",       "Escape" },
    { HID_BACKSPACE, "Backspace", "Bksp" },
    { HID_TAB,       "Tab",       nullptr },
    { HID_SPACE,     "Space",     nullptr },
    { HID_DELETE,    "Delete",    "Del" },
    { HID_UP,        "Up",        nullptr },
    { HID_DOWN,      "Down",      nullptr },
    { HID_LEFT,      "Left",      nullptr },
    { HID_RIGHT,     "Right",     nullptr },
    { HID_HOME,      "Home",      nullptr },
    { HID_END,       "End",       nullptr },
    { HID_PAGEUP,    "PageUp",    "PgUp" },
    { HID_PAGEDOWN,  "PageDown",  "PgDn" },
};

static std::string trim_copy(const std::string &s)
{
    size_t a = 0;
    while (a < s.size() && std::isspace((unsigned char)s[a])) a++;
    size_t b = s.size();
    while (b > a && std::isspace((unsigned char)s[b - 1])) b--;
    return s.substr(a, b - a);
}

bool keymap_parse_combo(const std::string &text, KeyCombo &out)
{
    out = KeyCombo{};
    std::string trimmed = trim_copy(text);
    if (trimmed.empty()) return false;

    /* Split on '+' while preserving a trailing '+' key (e.g. "Ctrl++"). */
    std::vector<std::string> tokens;
    size_t i = 0;
    while (i < trimmed.size()) {
        size_t plus = trimmed.find('+', i);
        if (plus == std::string::npos) {
            tokens.push_back(trim_copy(trimmed.substr(i)));
            break;
        }
        if (plus == i && i + 1 == trimmed.size()) {
            tokens.push_back("+");
            break;
        }
        std::string tok = trim_copy(trimmed.substr(i, plus - i));
        if (tok.empty()) {
            /* Handle "Ctrl++" where '+' is the key token after separator. */
            if (plus + 1 == trimmed.size()) {
                tokens.push_back("+");
                break;
            }
            return false;
        }
        tokens.push_back(tok);
        i = plus + 1;
        if (i == trimmed.size()) {
            tokens.push_back("+");
            break;
        }
    }

    if (tokens.empty()) return false;

    uint8_t mod = 0;
    for (size_t t = 0; t + 1 < tokens.size(); t++) {
        const std::string &m = tokens[t];
        if (strcasecmp(m.c_str(), "Ctrl") == 0 || strcasecmp(m.c_str(), "Control") == 0) {
            mod |= KEYMAP_MOD_CTRL;
        } else if (strcasecmp(m.c_str(), "Shift") == 0) {
            mod |= KEYMAP_MOD_SHIFT;
        } else if (strcasecmp(m.c_str(), "Alt") == 0) {
            mod |= KEYMAP_MOD_ALT;
        } else if (strcasecmp(m.c_str(), "Gui") == 0 || strcasecmp(m.c_str(), "Win") == 0 ||
                   strcasecmp(m.c_str(), "Cmd") == 0 || strcasecmp(m.c_str(), "Super") == 0) {
            mod |= KEYMAP_MOD_GUI;
        } else {
            return false;
        }
    }

    const std::string &key = tokens.back();
    if (key.empty()) return false;

    if (key.size() == 1) {
        unsigned char c = (unsigned char)key[0];
        if (c < 0x21 || c > 0x7E) return false;
        out.mod  = mod;
        out.kind = KeyKind::Char;
        out.code = (uint8_t)std::tolower(c);
        return true;
    }

    /* Function keys F1..F12 */
    if ((key[0] == 'F' || key[0] == 'f') && key.size() <= 3) {
        int fnum = 0;
        bool ok = true;
        for (size_t k = 1; k < key.size(); k++) {
            if (!std::isdigit((unsigned char)key[k])) { ok = false; break; }
            fnum = fnum * 10 + (key[k] - '0');
        }
        if (ok && fnum >= 1 && fnum <= 12) {
            out.mod  = mod;
            out.kind = KeyKind::Special;
            out.code = (uint8_t)(HID_F1 + (fnum - 1));
            return true;
        }
    }

    for (const auto &sk : kSpecialKeys) {
        if (strcasecmp(key.c_str(), sk.name) == 0 ||
            (sk.alias && strcasecmp(key.c_str(), sk.alias) == 0)) {
            out.mod  = mod;
            out.kind = KeyKind::Special;
            out.code = sk.keycode;
            return true;
        }
    }

    return false;
}

std::string keymap_format_combo(const KeyCombo &combo)
{
    if (!combo.is_valid()) return "";
    std::string out;
    if (combo.mod & KEYMAP_MOD_CTRL)  out += "Ctrl+";
    if (combo.mod & KEYMAP_MOD_ALT)   out += "Alt+";
    if (combo.mod & KEYMAP_MOD_SHIFT) out += "Shift+";
    if (combo.mod & KEYMAP_MOD_GUI)   out += "Gui+";

    if (combo.kind == KeyKind::Char) {
        char c = (char)combo.code;
        if (c >= 'a' && c <= 'z') c = (char)std::toupper((unsigned char)c);
        out.push_back(c);
        return out;
    }

    if (combo.code >= HID_F1 && combo.code <= HID_F12) {
        char buf[8];
        snprintf(buf, sizeof(buf), "F%d", (int)(combo.code - HID_F1 + 1));
        out += buf;
        return out;
    }

    for (const auto &sk : kSpecialKeys) {
        if (sk.keycode == combo.code) {
            out += sk.name;
            return out;
        }
    }
    return "";
}

uint8_t keymap_normalize_mods(uint8_t raw_mod, bool altgr_layout)
{
    uint8_t out = 0;
    if (raw_mod & (RAW_LCTRL | RAW_RCTRL))   out |= KEYMAP_MOD_CTRL;
    if (raw_mod & (RAW_LSHIFT | RAW_RSHIFT)) out |= KEYMAP_MOD_SHIFT;
    if (raw_mod & (altgr_layout ? RAW_LALT : (RAW_LALT | RAW_RALT))) {
        out |= KEYMAP_MOD_ALT;
    }
    if (raw_mod & (RAW_LGUI | RAW_RGUI))     out |= KEYMAP_MOD_GUI;
    return out;
}

bool keymap_is_reserved_combo(KeyContext ctx, const KeyCombo &combo, std::string *reason)
{
    if (!combo.is_valid()) {
        if (reason) *reason = "Empty or invalid key";
        return true;
    }

    if (combo.kind == KeyKind::Special && combo.mod == 0) {
        uint8_t c = combo.code;
        if (c == HID_ESCAPE || c == HID_UP || c == HID_DOWN ||
            c == HID_LEFT || c == HID_RIGHT || c == HID_BACKSPACE ||
            c == HID_DELETE || c == HID_PAGEUP || c == HID_PAGEDOWN ||
            c == HID_HOME || c == HID_END) {
            if (reason) *reason = "Core navigation key cannot be rebound";
            return true;
        }
        if (c == HID_ENTER && ctx != KeyContext::Inspector) {
            if (reason) *reason = "Enter is reserved for selection/newlines";
            return true;
        }
        if ((c == HID_SPACE || c == HID_TAB) &&
            (ctx == KeyContext::Global || ctx == KeyContext::Editor)) {
            if (reason) *reason = "Space/Tab are reserved in Global/Editor contexts";
            return true;
        }
    }

    if ((ctx == KeyContext::Global || ctx == KeyContext::Editor) &&
        combo.kind == KeyKind::Char && (combo.mod & (KEYMAP_MOD_CTRL | KEYMAP_MOD_ALT | KEYMAP_MOD_GUI)) == 0) {
        if (reason) *reason = "Global/Editor shortcuts require Ctrl, Alt, or Gui";
        return true;
    }

    return false;
}

const KeyActionMeta *keymap_action_meta(KeyAction action)
{
    for (size_t i = 0; i < kActionTableLen; i++) {
        if (kActionTable[i].action == action) return &kActionTable[i];
    }
    return nullptr;
}

const KeyActionMeta *keymap_find_action_by_id(const std::string &id)
{
    for (size_t i = 0; i < kActionTableLen; i++) {
        if (id == kActionTable[i].id) return &kActionTable[i];
    }
    return nullptr;
}

size_t keymap_action_count() { return kActionTableLen; }

const KeyActionMeta *keymap_action_at(size_t index)
{
    return index < kActionTableLen ? &kActionTable[index] : nullptr;
}

KeymapTable::KeymapTable() { reset_defaults(); }

void KeymapTable::reset_defaults()
{
    for (size_t i = 0; i < kCount; i++) bindings_[i] = KeyCombo{};
    for (size_t i = 0; i < kActionTableLen; i++) {
        KeyCombo c;
        if (keymap_parse_combo(kActionTable[i].default_combo, c)) {
            bindings_[static_cast<size_t>(kActionTable[i].action)] = c;
        }
    }
}

KeyCombo KeymapTable::get(KeyAction action) const
{
    size_t idx = static_cast<size_t>(action);
    return idx < kCount ? bindings_[idx] : KeyCombo{};
}

std::string KeymapTable::get_str(KeyAction action) const
{
    return keymap_format_combo(get(action));
}

KeyAction KeymapTable::find_conflict(KeyAction action, const KeyCombo &combo) const
{
    if (!combo.is_valid()) return KeyAction::None;
    const KeyActionMeta *meta = keymap_action_meta(action);
    if (!meta) return KeyAction::None;

    for (size_t i = 0; i < kActionTableLen; i++) {
        const auto &other = kActionTable[i];
        if (other.action == action) continue;
        if (other.context != meta->context &&
            other.context != KeyContext::Global &&
            meta->context != KeyContext::Global) {
            continue;
        }
        if (bindings_[static_cast<size_t>(other.action)] == combo) {
            return other.action;
        }
    }
    return KeyAction::None;
}

bool KeymapTable::set(KeyAction action, const KeyCombo &combo,
                      std::string *error, bool allow_conflict)
{
    const KeyActionMeta *meta = keymap_action_meta(action);
    if (!meta) {
        if (error) *error = "Unknown action";
        return false;
    }
    if (keymap_is_reserved_combo(meta->context, combo, error)) {
        return false;
    }
    KeyAction conflict = find_conflict(action, combo);
    if (conflict != KeyAction::None && !allow_conflict) {
        const KeyActionMeta *cm = keymap_action_meta(conflict);
        if (error) {
            *error = std::string("Conflicts with ") + (cm ? cm->label : "another action");
        }
        return false;
    }
    bindings_[static_cast<size_t>(action)] = combo;
    return true;
}

/* Fallback ASCII mapping for non-letter HID keycodes (digits 1..0, numpad
 * digits, and common punctuation) when kb_layout_shortcut_char() returns 0. */
static char hid_fallback_char(uint8_t raw_keycode)
{
    if (raw_keycode >= 0x1E && raw_keycode <= 0x26)
        return (char)('1' + (raw_keycode - 0x1E));
    if (raw_keycode == 0x27) return '0';
    if (raw_keycode >= 0x59 && raw_keycode <= 0x61)
        return (char)('1' + (raw_keycode - 0x59));
    if (raw_keycode == 0x62) return '0';
    switch (raw_keycode) {
    case 0x2D: return '-';
    case 0x2E: return '=';
    case 0x2F: return '[';
    case 0x30: return ']';
    case 0x31: return '\\';
    case 0x33: return ';';
    case 0x34: return '\'';
    case 0x35: return '`';
    case 0x36: return ',';
    case 0x37: return '.';
    case 0x38: return '/';
    default:   return 0;
    }
}

bool KeymapTable::matches(KeyAction action, uint8_t norm_mod,
                          uint8_t raw_keycode, char shortcut_char) const
{
    KeyCombo c = get(action);
    if (!c.is_valid()) return false;
    if (c.mod != norm_mod) return false;
    if (c.kind == KeyKind::Char) {
        char ch = shortcut_char ? shortcut_char : hid_fallback_char(raw_keycode);
        if (ch == 0) return false;
        return (uint8_t)std::tolower((unsigned char)ch) == c.code;
    }
    if (c.code == HID_ENTER && raw_keycode == HID_KP_ENTER) return true;
    return raw_keycode == c.code;
}

KeyAction KeymapTable::dispatch(KeyContext ctx, uint8_t norm_mod,
                                uint8_t raw_keycode, char shortcut_char) const
{
    for (size_t i = 0; i < kActionTableLen; i++) {
        if (kActionTable[i].context != ctx) continue;
        if (matches(kActionTable[i].action, norm_mod, raw_keycode, shortcut_char)) {
            return kActionTable[i].action;
        }
    }
    return KeyAction::None;
}

/* ---- Minimal self-contained JSON helpers ---- */
static bool read_file_bytes(const std::string &path, std::string &out)
{
    return ps_fs::read_file(path, out, 256u * 1024u);
}

static bool write_file_atomic(const std::string &path, const std::string &content)
{
    return ps_fs::write_atomic(path, content);
}

static std::string json_escape(const std::string &s)
{
    std::string out;
    out.reserve(s.size() + 4);
    for (unsigned char c : s) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (c < 0x20) {
                char buf[8];
                snprintf(buf, sizeof(buf), "\\u%04x", (unsigned)c);
                out += buf;
            } else {
                out.push_back((char)c);
            }
            break;
        }
    }
    return out;
}

static void skip_ws(const std::string &s, size_t &i)
{
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n'))
        i++;
}

static bool parse_json_string(const std::string &s, size_t &i, std::string &out)
{
    const char *p = s.data() + i;
    const char *end = s.data() + s.size();
    bool ok = ps_json::parse_string(p, end, out);
    i = (size_t)(p - s.data());
    return ok;
}

static bool skip_json_value(const std::string &s, size_t &i)
{
    const char *p = s.data() + i;
    const char *end = s.data() + s.size();
    bool ok = ps_json::skip_value(p, end);
    i = (size_t)(p - s.data());
    return ok;
}

static std::string keymap_dir(const std::string &sd_root)
{
    if (!sd_root.empty() && sd_root.back() == '/') return sd_root + ".pocketscribe";
    return sd_root + "/.pocketscribe";
}

static std::string keymap_path(const std::string &sd_root)
{
    return keymap_dir(sd_root) + "/keymap.json";
}

KeymapLoadResult KeymapTable::load(const std::string &sd_root)
{
    reset_defaults();
    KeymapLoadResult res;
    if (sd_root.empty()) return res;

    std::string content;
    if (!read_file_bytes(keymap_path(sd_root), content)) {
        return res;
    }
    res.loaded_from_file = true;

    size_t i = 0;
    skip_ws(content, i);
    if (i >= content.size() || content[i] != '{') {
        res.warning = "Invalid keymap.json root; using defaults";
        res.ignored_count++;
        return res;
    }
    i++;

    bool found_bindings = false;
    while (i < content.size()) {
        skip_ws(content, i);
        if (i >= content.size()) break;
        if (content[i] == '}') break;
        if (content[i] == ',') { i++; continue; }

        std::string key;
        if (!parse_json_string(content, i, key)) {
            res.warning = "Malformed keymap.json; partial defaults used";
            res.ignored_count++;
            return res;
        }
        skip_ws(content, i);
        if (i >= content.size() || content[i] != ':') {
            res.warning = "Malformed keymap.json; partial defaults used";
            res.ignored_count++;
            return res;
        }
        i++;
        skip_ws(content, i);

        if (key == "bindings" && i < content.size() && content[i] == '{') {
            found_bindings = true;
            i++;
            /* Stage incoming bindings first so order-dependent swaps (A <-> B)
             * do not falsely collide with defaults not yet overwritten. */
            std::vector<std::pair<KeyAction, KeyCombo>> staged;
            auto staged_conflict = [&](KeyAction act, const KeyCombo &combo) -> bool {
                const auto *meta = keymap_action_meta(act);
                if (!meta) return false;
                for (const auto &entry : staged) {
                    if (entry.first == act) continue;
                    const auto *other = keymap_action_meta(entry.first);
                    if (!other) continue;
                    if (other->context != meta->context &&
                        other->context != KeyContext::Global &&
                        meta->context != KeyContext::Global) {
                        continue;
                    }
                    if (entry.second == combo) return true;
                }
                return false;
            };
            while (i < content.size()) {
                skip_ws(content, i);
                if (i >= content.size()) break;
                if (content[i] == '}') { i++; break; }
                if (content[i] == ',') { i++; continue; }

                std::string act_id;
                if (!parse_json_string(content, i, act_id)) {
                    res.ignored_count++;
                    break;
                }
                skip_ws(content, i);
                if (i >= content.size() || content[i] != ':') {
                    res.ignored_count++;
                    break;
                }
                i++;
                std::string combo_str;
                if (!parse_json_string(content, i, combo_str)) {
                    if (!skip_json_value(content, i)) break;
                    res.ignored_count++;
                    continue;
                }

                const KeyActionMeta *meta = keymap_find_action_by_id(act_id);
                KeyCombo combo;
                if (!meta || !keymap_parse_combo(combo_str, combo) ||
                    keymap_is_reserved_combo(meta->context, combo)) {
                    res.ignored_count++;
                    continue;
                }
                if (staged_conflict(meta->action, combo)) {
                    res.conflict_count++;
                    if (res.warning.empty()) {
                        res.warning = std::string("Keymap conflict ignored for ") + meta->id;
                    }
                    continue;
                }
                bool replaced = false;
                for (auto &entry : staged) {
                    if (entry.first == meta->action) {
                        entry.second = combo;
                        replaced = true;
                        break;
                    }
                }
                if (!replaced) staged.push_back({meta->action, combo});
            }
            /* Fixed-point check: reject any staged entry that collides with
             * an un-staged action's default, while preserving swaps (A <-> B)
             * where both actions are present in staged. */
            bool changed = true;
            while (changed) {
                changed = false;
                for (auto it = staged.begin(); it != staged.end(); ) {
                    const auto *meta = keymap_action_meta(it->first);
                    bool conflicts_default = false;
                    if (meta) {
                        for (size_t k = 0; k < kActionTableLen; k++) {
                            const auto &other = kActionTable[k];
                            if (other.action == it->first) continue;
                            bool other_staged = false;
                            for (const auto &s : staged) {
                                if (s.first == other.action) { other_staged = true; break; }
                            }
                            if (other_staged) continue;
                            if (other.context != meta->context &&
                                other.context != KeyContext::Global &&
                                meta->context != KeyContext::Global) {
                                continue;
                            }
                            if (bindings_[static_cast<size_t>(other.action)] == it->second) {
                                conflicts_default = true;
                                break;
                            }
                        }
                    }
                    if (conflicts_default) {
                        res.conflict_count++;
                        if (res.warning.empty() && meta) {
                            res.warning = std::string("Keymap conflict ignored for ") + meta->id;
                        }
                        it = staged.erase(it);
                        changed = true;
                    } else {
                        ++it;
                    }
                }
            }
            for (const auto &entry : staged) {
                bindings_[static_cast<size_t>(entry.first)] = entry.second;
                res.applied_count++;
            }
        } else {
            if (!skip_json_value(content, i)) {
                res.ignored_count++;
                break;
            }
        }
    }

    if (!found_bindings && res.warning.empty()) {
        res.warning = "No bindings object in keymap.json; using defaults";
    }
    return res;
}

bool KeymapTable::save(const std::string &sd_root) const
{
    if (sd_root.empty()) return false;
    std::string dir = keymap_dir(sd_root);
    mkdir(dir.c_str(), 0755);

    std::string out = "{\n  \"version\": 1,\n  \"bindings\": {\n";
    for (size_t i = 0; i < kActionTableLen; i++) {
        const auto &meta = kActionTable[i];
        std::string val = get_str(meta.action);
        out += "    \"" + json_escape(meta.id) + "\": \"" + json_escape(val) + "\"";
        if (i + 1 < kActionTableLen) out += ",";
        out += "\n";
    }
    out += "  }\n}\n";
    return write_file_atomic(keymap_path(sd_root), out);
}

KeymapTable &keymap_global()
{
    static KeymapTable s_table;
    return s_table;
}

} // namespace pocketscribe
