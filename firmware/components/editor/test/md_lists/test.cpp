#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "editor.h"
#include "editor_format.h"
#include "keymap.h"

/* Minimal stub of the editor.h buffer API so we can compile and test the real
 * md_editor.cpp under ASan/UBSan without touching editor.cpp or LVGL. */
namespace {
std::string g_buf;
size_t g_cur = 0;
bool g_sel = false;
int g_checks = 0;

void reset_doc(const std::string &text, size_t cur = 0, bool sel = false)
{
    g_buf = text;
    g_cur = cur;
    g_sel = sel;
}

void line_bounds(int line_num, size_t &start, size_t &end)
{
    int line = 0;
    size_t i = 0;
    while (line < line_num && i < g_buf.size()) {
        if (g_buf[i] == '\n') line++;
        i++;
    }
    start = i;
    end = start;
    while (end < g_buf.size() && g_buf[end] != '\n') end++;
}
} // namespace

extern "C" {

void md_parse_line(const char *line, size_t len, md_line_info_t *info, bool in_code)
{
    (void)line; (void)len; (void)in_code;
    memset(info, 0, sizeof(*info));
}

bool md_is_code_fence(const char *line, size_t len)
{
    (void)line; (void)len;
    return false;
}

int editor_get_line_count(void)
{
    int lines = 1;
    for (char c : g_buf) {
        if (c == '\n') lines++;
    }
    return lines;
}

size_t editor_get_cursor(void) { return g_cur; }

void editor_get_cursor_pos(int *line, int *col)
{
    int l = 0;
    size_t line_start = 0;
    for (size_t i = 0; i < g_cur && i < g_buf.size(); i++) {
        if (g_buf[i] == '\n') {
            l++;
            line_start = i + 1;
        }
    }
    if (line) *line = l;
    if (col) *col = (int)(g_cur - line_start);
}

const char *editor_get_line(int line_num, size_t *out_len)
{
    return editor_get_line_off(line_num, out_len, nullptr);
}

const char *editor_get_line_off(int line_num, size_t *out_len, size_t *out_off)
{
    static std::string scratch;
    size_t start = 0, end = 0;
    line_bounds(line_num, start, end);
    scratch = g_buf.substr(start, end - start);
    if (out_len) *out_len = scratch.size();
    if (out_off) *out_off = start;
    return scratch.c_str();
}

bool editor_selection_active(void) { return g_sel; }
bool editor_delete_selection(void) { return false; }

void editor_move_home(void)
{
    while (g_cur > 0 && g_buf[g_cur - 1] != '\n') g_cur--;
}

void editor_move_right(void)
{
    if (g_cur < g_buf.size()) g_cur++;
}

void editor_delete_back(void)
{
    if (g_cur > 0) {
        g_buf.erase(g_cur - 1, 1);
        g_cur--;
    }
}

void editor_delete_forward(void)
{
    if (g_cur < g_buf.size()) {
        g_buf.erase(g_cur, 1);
    }
}

bool editor_insert_newline(void)
{
    g_buf.insert(g_cur, 1, '\n');
    g_cur++;
    return true;
}

bool editor_insert_text(const char *text, size_t len)
{
    g_buf.insert(g_cur, text, len);
    g_cur += len;
    return true;
}

} // extern "C"

#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL at %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        exit(1); \
    } \
    g_checks++; \
} while (0)

static void test_tab_indent_outdent()
{
    /* Indent bullet with cursor inside text preserves logical position. */
    reset_doc("- hello", 4); /* "- he|llo" */
    CHECK(md_tab_shift(false, false));
    CHECK(g_buf == "  - hello");
    CHECK(g_cur == 6);

    /* Indent second level (task list). */
    reset_doc("  - [ ] task", 12);
    CHECK(md_tab_shift(false, false));
    CHECK(g_buf == "    - [ ] task");
    CHECK(g_cur == 14);

    /* Outdent removes 2 spaces. */
    CHECK(md_tab_shift(true, false));
    CHECK(g_buf == "  - [ ] task");
    CHECK(g_cur == 12);

    /* Outdent removes 1 tab. */
    reset_doc("\t- item", 7);
    CHECK(md_tab_shift(true, false));
    CHECK(g_buf == "- item");
    CHECK(g_cur == 6);

    /* Outdent at column 0 is handled no-op. */
    reset_doc("- item", 6);
    CHECK(md_tab_shift(true, false));
    CHECK(g_buf == "- item");
    CHECK(g_cur == 6);

    /* Outdent when cursor is inside removed indent clamps to line start. */
    reset_doc("  - item", 1);
    CHECK(md_tab_shift(true, false));
    CHECK(g_buf == "- item");
    CHECK(g_cur == 0);

    /* Max indent cap (64 spaces). */
    std::string max_line(64, ' ');
    max_line += "- deep";
    reset_doc(max_line, max_line.size());
    CHECK(md_tab_shift(false, false));
    CHECK(g_buf == max_line);

    /* Non-list line returns false. */
    reset_doc("plain paragraph", 5);
    CHECK(!md_tab_shift(false, false));
    CHECK(!md_tab_shift(true, false));

    /* Append-only or active selection returns false. */
    reset_doc("- item", 6, false);
    CHECK(!md_tab_shift(false, true));
    reset_doc("- item", 6, true);
    CHECK(!md_tab_shift(false, false));
}

static void test_task_enter_and_empty_exit()
{
    /* Continue unchecked task item with matching indent. */
    reset_doc("  - [ ] buy ink", 15);
    CHECK(md_editor_format.handle_enter(false));
    CHECK(g_buf == "  - [ ] buy ink\n  - [ ] ");
    CHECK(g_cur == g_buf.size());

    /* Continue checked task item with fresh UNCHECKED item. */
    reset_doc("- [x] done item", 15);
    CHECK(md_editor_format.handle_enter(false));
    CHECK(g_buf == "- [x] done item\n- [ ] ");

    /* Empty task item exits list (with trailing space). */
    reset_doc("- [ ] ", 6);
    CHECK(md_editor_format.handle_enter(false));
    CHECK(g_buf.empty());
    CHECK(g_cur == 0);

    /* Empty task item exits list (without trailing space). */
    reset_doc("- [x]", 5);
    CHECK(md_editor_format.handle_enter(false));
    CHECK(g_buf.empty());
    CHECK(g_cur == 0);

    /* Shift+Enter returns false (no continuation). */
    reset_doc("- [ ] item", 10);
    CHECK(!md_editor_format.handle_enter(true));

    /* Regular bullet continuation preserved. */
    reset_doc("  * item", 8);
    CHECK(md_editor_format.handle_enter(false));
    CHECK(g_buf == "  * item\n  * ");
}

static void test_checkbox_toggle()
{
    /* Toggle [ ] -> [x] preserving cursor offset. */
    reset_doc("- [ ] draft ch1", 12);
    CHECK(md_toggle_checkbox(false));
    CHECK(g_buf == "- [x] draft ch1");
    CHECK(g_cur == 12);

    /* Toggle [x] -> [ ]. */
    CHECK(md_toggle_checkbox(false));
    CHECK(g_buf == "- [ ] draft ch1");
    CHECK(g_cur == 12);

    /* Toggle uppercase [X] -> [ ] on indented line. */
    reset_doc("line1\n  * [X] revise", 19);
    CHECK(md_toggle_checkbox(false));
    CHECK(g_buf == "line1\n  * [ ] revise");
    CHECK(g_cur == 19);

    /* Non-trailing-space checkbox toggles cleanly. */
    reset_doc("- [ ]", 5);
    CHECK(md_toggle_checkbox(false));
    CHECK(g_buf == "- [x]");
    CHECK(g_cur == 5);

    /* Non-task lines & append-only return false. */
    reset_doc("- regular bullet", 5);
    CHECK(!md_toggle_checkbox(false));
    reset_doc("plain text", 3);
    CHECK(!md_toggle_checkbox(false));
    reset_doc("- [ ] task", 5);
    CHECK(!md_toggle_checkbox(true));
}

static void test_keymap_binding()
{
    pocketscribe::KeymapTable km;
    CHECK(km.get_str(pocketscribe::KeyAction::EditorToggleCheckbox) == "Ctrl+D");
    const auto *meta = pocketscribe::keymap_find_action_by_id("editor.toggle_checkbox");
    CHECK(meta != nullptr);
    CHECK(meta->action == pocketscribe::KeyAction::EditorToggleCheckbox);
    CHECK(meta->context == pocketscribe::KeyContext::Editor);
}

int main(void)
{
    test_tab_indent_outdent();
    test_task_enter_and_empty_exit();
    test_checkbox_toggle();
    test_keymap_binding();
    printf("md_lists host tests: ALL PASSED (%d checks)\n", g_checks);
    return 0;
}
