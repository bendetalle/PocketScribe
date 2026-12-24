#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace pocketscribe {

/* Canonical modifier flags matching ble_keyboard.h (L/R collapsed). */
constexpr uint8_t KEYMAP_MOD_CTRL  = 0x01;
constexpr uint8_t KEYMAP_MOD_SHIFT = 0x02;
constexpr uint8_t KEYMAP_MOD_ALT   = 0x04;
constexpr uint8_t KEYMAP_MOD_GUI   = 0x08;

enum class KeyKind : uint8_t {
    None    = 0,
    Char    = 1, /* lowercase ASCII char ('a'..'z', '0'..'9', '/', etc.) */
    Special = 2, /* HID special keycode (KB_KEY_F1, KB_KEY_TAB, etc.) */
};

struct KeyCombo {
    uint8_t mod  = 0;
    KeyKind kind = KeyKind::None;
    uint8_t code = 0; /* ASCII char if Char, HID keycode if Special */

    bool is_valid() const { return kind != KeyKind::None && code != 0; }
    bool operator==(const KeyCombo &o) const {
        return mod == o.mod && kind == o.kind && code == o.code;
    }
    bool operator!=(const KeyCombo &o) const { return !(*this == o); }
};

enum class KeyContext : uint8_t {
    Global    = 0,
    Editor    = 1,
    Nav       = 2,
    Inspector = 3,
};

enum class KeyAction : uint16_t {
    None = 0,

    /* Global actions (work across Editor, Nav, and Inspector) */
    GlobalMenu,
    GlobalHelp,
    GlobalSync,
    GlobalSleep,
    GlobalRefresh,

    /* Editor actions */
    EditorSave,
    EditorFind,
    EditorFindReplace,
    EditorFocusMode,
    EditorUndo,
    EditorRedo,
    EditorSelectAll,
    EditorCopy,
    EditorCut,
    EditorPaste,
    EditorHomescreen,
    EditorBinder,
    EditorOutliner,
    EditorPinPicker,
    EditorFileInfo,
    EditorSplitNone,
    EditorSplitHalf,
    EditorSplitCycle,
    EditorSplitSwap,
    EditorSwitchPane,
    EditorCycleLayout,
    EditorToggleRefreshMode,

    /* Navigation modal actions (Homescreen / Binder / Outliner) */
    NavNewFile,
    NavNewFolder,
    NavMoveItem,
    NavDeleteItem,
    NavEditItem,
    NavCycleFlag,
    NavReorderUp,
    NavReorderDown,
    NavSwitchView,

    /* Split-pane Inspector actions */
    InspectorEdit,
    InspectorPinPicker,
    InspectorUnpin,

    Count
};

struct KeyActionMeta {
    KeyAction   action;
    KeyContext  context;
    const char *id;
    const char *label;
    const char *default_combo;
};

struct KeymapLoadResult {
    bool        loaded_from_file = false;
    int         applied_count    = 0;
    int         ignored_count    = 0;
    int         conflict_count   = 0;
    std::string warning;
};

/* Parse/format helpers (e.g. "Ctrl+Shift+H", "Alt+B", "Ctrl+/", "F1"). */
bool keymap_parse_combo(const std::string &text, KeyCombo &out);
std::string keymap_format_combo(const KeyCombo &combo);

/* Convert raw ble_keyboard modifier bitmask (KB_MOD_L/R*) to KEYMAP_MOD_*. */
uint8_t keymap_normalize_mods(uint8_t raw_mod, bool altgr_layout);

/* Validation & reserved-key guard. */
bool keymap_is_reserved_combo(KeyContext ctx, const KeyCombo &combo, std::string *reason = nullptr);

/* Action metadata lookup. */
const KeyActionMeta *keymap_action_meta(KeyAction action);
const KeyActionMeta *keymap_find_action_by_id(const std::string &id);
size_t keymap_action_count();
const KeyActionMeta *keymap_action_at(size_t index);

class KeymapTable {
public:
    KeymapTable();

    void reset_defaults();

    KeyCombo get(KeyAction action) const;
    std::string get_str(KeyAction action) const;

    /* Set binding with validation & conflict check.
     * Returns false on invalid/reserved combo or conflict (unless allow_conflict=true). */
    bool set(KeyAction action, const KeyCombo &combo,
             std::string *error = nullptr, bool allow_conflict = false);

    /* Returns KeyAction::None if no conflict with action in same context or Global. */
    KeyAction find_conflict(KeyAction action, const KeyCombo &combo) const;

    /* Match a single action or dispatch within a context. */
    bool matches(KeyAction action, uint8_t norm_mod, uint8_t raw_keycode, char shortcut_char) const;
    KeyAction dispatch(KeyContext ctx, uint8_t norm_mod, uint8_t raw_keycode, char shortcut_char) const;

    /* Load/save <sd_root>/.pocketscribe/keymap.json atomically. */
    KeymapLoadResult load(const std::string &sd_root);
    bool save(const std::string &sd_root) const;

private:
    static constexpr size_t kCount = static_cast<size_t>(KeyAction::Count);
    KeyCombo bindings_[kCount];
};

/* Global singleton used by firmware UI modules. */
KeymapTable &keymap_global();

} // namespace pocketscribe
