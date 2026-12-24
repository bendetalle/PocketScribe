/* Markdown editing behaviour -- see editor_format.h. */

#include <cstring>
#include "editor_format.h"

static void md_scan_init(fmt_scan_t *sc)
{
    sc->in_code = false;
}

static void md_parse(fmt_scan_t *sc, const char *lt, size_t ll, md_line_info_t *mi)
{
    int line = sc->line++;
    if (!mi) {
        if (md_is_code_fence(lt, ll)) sc->in_code = !sc->in_code;
        return;
    }
    md_parse_line(lt, ll, mi, sc->in_code);
    if (mi->type == MD_LINE_CODE_FENCE) sc->in_code = !sc->in_code;

    /* A hard break at the end of a block (before an empty line, a
     * heading, a new list item, ... or the end of the document) breaks
     * nothing. Paragraph text continues a paragraph, a list item (as
     * its continuation line) or a blockquote; a quote line continues a
     * blockquote. */
    if (mi->type != MD_LINE_PARAGRAPH && mi->type != MD_LINE_BLOCKQUOTE &&
        mi->type != MD_LINE_BULLET && mi->type != MD_LINE_NUMBERED) return;
    if (line + 1 >= editor_get_line_count()) return;
    size_t nll;
    const char *nx = editor_get_line(line + 1, &nll);
    static md_line_info_t next;     /* too large for the LVGL task stack */
    md_parse_line(nx, nll, &next, sc->in_code);
    mi->next_continues = next.type == MD_LINE_PARAGRAPH ||
        (mi->type == MD_LINE_BLOCKQUOTE && next.type == MD_LINE_BLOCKQUOTE);
}

static void hide_range(fmt_marks_t *m, size_t from, size_t to)
{
    if (to > from) memset(m->hide + from, 1, to - from);
}

/* Raw byte offset, within the line, of the cell that shows a hard line
 * break at the end of content [off, end): an unescaped trailing
 * backslash, or the last of two or more trailing spaces after some
 * text. -1 if the content does not end with one. */
static long hard_break_cell(const char *lt, size_t off, size_t end)
{
    size_t bs = 0;
    while (end - bs > off && lt[end - 1 - bs] == '\\') bs++;
    if (bs & 1) return (long)end - 1;
    size_t sp = 0;
    while (end - sp > off && lt[end - 1 - sp] == ' ') sp++;
    if (sp >= 2 && end - sp > off) return (long)end - 1;
    return -1;
}

static void md_mark(const md_line_info_t *mi, bool reveal, fmt_marks_t *m)
{
    /* A hard line break -- the next line continues the same paragraph
     * on a new row -- is shown as a return arrow in place of its
     * marker, even on the cursor line (1:1, like the bullet). Not while
     * the cursor sits in the trailing run of spaces / backslashes,
     * though: there the user is still typing (or the line already had
     * an invisible trailing space and one more was just added before
     * it), and the break only means something once Enter takes the
     * cursor to the next line. The scan (md_parse) has already checked
     * the line type and that the next line continues the block. */
    if (mi->next_continues) {
        const char *lt = mi->content - m->content_off;
        long cell = hard_break_cell(lt, m->content_off, m->content_end);
        if (cell >= 0 && m->cursor >= 0) {
            size_t run = m->content_end;
            while (run > m->content_off &&
                   (lt[run - 1] == ' ' || lt[run - 1] == '\\')) run--;
            if ((size_t)m->cursor >= run) cell = -1;
        }
        if (cell >= 0) m->rflags[cell] |= DECO_BREAK;
    }

    switch (mi->type) {
    case MD_LINE_H1: case MD_LINE_H2: case MD_LINE_H3: case MD_LINE_H4:
        if (!reveal) hide_range(m, 0, m->content_off);
        for (size_t b = m->content_off; b < m->content_end; b++) m->rflags[b] |= DECO_BOLD;
        break;
    case MD_LINE_BLOCKQUOTE:
    case MD_LINE_CODE_FENCE:
        /* The quote bar / code box already mark these lines. */
        if (!reveal) hide_range(m, 0, m->content_off);
        break;
    case MD_LINE_BULLET:
        /* The "-" / "*" / "+" marker sits two bytes before the content;
         * it is replaced by a drawn bullet even on the cursor line (1:1,
         * so the mapping is unaffected). */
        if (m->content_off >= 2) m->rflags[m->content_off - 2] |= DECO_BULLET;
        m->bullet_level = (uint8_t)(mi->indent_level > 255 ? 255 : mi->indent_level);
        break;
    case MD_LINE_HR:
        if (!reveal) {
            hide_range(m, 0, m->ll);
            m->hr = true;
        }
        break;
    default:
        break;
    }
}

static void md_layout(lv_obj_t *label, md_line_type_t type, int32_t w)
{
    (void)label;
    (void)type;
    (void)w;
}

/* Single-line classification (no surrounding code-fence context):
 * only plain paragraphs and empty lines without inline spans, tabs or
 * a hard line break display their raw text verbatim. */
static bool md_line_is_plain(const char *lt, size_t ll)
{
    static md_line_info_t mi;
    md_parse_line(lt, ll, &mi, false);
    if (mi.type != MD_LINE_PARAGRAPH && mi.type != MD_LINE_EMPTY) return false;
    if (mi.span_count > 0) return false;
    if (mi.type == MD_LINE_PARAGRAPH &&
        hard_break_cell(lt, (size_t)(mi.content - lt), ll) >= 0) return false;
    return memchr(lt, '\t', ll) == NULL;
}

static constexpr size_t MD_MAX_LIST_INDENT = 64;

/* Parse optional leading spaces/tabs + '-', '*', or '+' + ' ' + optional
 * task-list checkbox ("[ ]", "[x]", or "[X]" followed by ' ' or EOL). */
static bool md_parse_list_prefix(const char *lt, size_t ll,
                                 size_t *out_indent, char *out_marker,
                                 bool *out_is_task, bool *out_checked,
                                 size_t *out_prefix_len)
{
    if (!lt || ll == 0) return false;
    size_t indent = 0;
    while (indent < ll && (lt[indent] == ' ' || lt[indent] == '\t')) indent++;
    if (indent + 1 >= ll) return false;
    char marker = lt[indent];
    if ((marker != '-' && marker != '*' && marker != '+') || lt[indent + 1] != ' ') {
        return false;
    }

    size_t prefix_len = indent + 2;
    bool is_task = false;
    bool checked = false;
    if (prefix_len + 3 <= ll &&
        lt[prefix_len] == '[' &&
        (lt[prefix_len + 1] == ' ' || lt[prefix_len + 1] == 'x' || lt[prefix_len + 1] == 'X') &&
        lt[prefix_len + 2] == ']') {
        if (prefix_len + 3 == ll) {
            is_task = true;
            checked = (lt[prefix_len + 1] != ' ');
            prefix_len += 3;
        } else if (lt[prefix_len + 3] == ' ') {
            is_task = true;
            checked = (lt[prefix_len + 1] != ' ');
            prefix_len += 4;
        }
    }

    if (out_indent) *out_indent = indent;
    if (out_marker) *out_marker = marker;
    if (out_is_task) *out_is_task = is_task;
    if (out_checked) *out_checked = checked;
    if (out_prefix_len) *out_prefix_len = prefix_len;
    return true;
}

static bool md_enter(bool shift)
{
    if (shift) return false;

    int line = 0, col = 0;
    editor_get_cursor_pos(&line, &col);
    size_t ll = 0;
    const char *lt = editor_get_line(line, &ll);
    size_t indent = 0, prefix_len = 0;
    char marker = '-';
    bool is_task = false, checked = false;
    if (!md_parse_list_prefix(lt, ll, &indent, &marker, &is_task, &checked, &prefix_len)) {
        return false;
    }
    (void)checked;
    if ((size_t)col < prefix_len) return false;

    /* If the list/task line has no text after the prefix, clear the prefix
     * (exit list) on Enter. */
    bool only_ws = true;
    for (size_t i = prefix_len; i < ll; i++) {
        if (lt[i] != ' ' && lt[i] != '\t') {
            only_ws = false;
            break;
        }
    }
    if (only_ws && !editor_selection_active()) {
        for (int i = 0; i < col; i++) editor_delete_back();
        return true;
    }

    /* Copy prefix out of lt BEFORE mutating the editor buffer (lt points
     * into s_buf and is invalidated by edits). Clamp indent so marker and
     * optional " [ ] " always remain intact. */
    char prefix[72];
    const size_t suffix_len = is_task ? 6 : 2; /* "- [ ] " vs "- " */
    size_t copy_indent = indent;
    if (copy_indent > sizeof(prefix) - suffix_len) copy_indent = sizeof(prefix) - suffix_len;
    if (copy_indent > 0) memcpy(prefix, lt, copy_indent);
    prefix[copy_indent] = marker;
    prefix[copy_indent + 1] = ' ';
    if (is_task) memcpy(prefix + copy_indent + 2, "[ ] ", 4);
    size_t out_prefix_len = copy_indent + suffix_len;

    editor_delete_selection();
    if (!editor_insert_newline()) return false;

    editor_insert_text(prefix, out_prefix_len);
    return true;
}

static void md_move_cursor_to_offset(size_t target_off)
{
    editor_move_home();
    size_t cur = editor_get_cursor();
    while (cur < target_off) {
        size_t prev = cur;
        editor_move_right();
        cur = editor_get_cursor();
        if (cur <= prev) break; /* safety guard at EOF */
    }
}

bool md_tab_shift(bool shift, bool append_only)
{
    if (append_only || editor_selection_active()) return false;

    int line = 0, col = 0;
    editor_get_cursor_pos(&line, &col);
    size_t ll = 0, line_off = 0;
    const char *lt = editor_get_line_off(line, &ll, &line_off);
    size_t indent = 0;
    if (!md_parse_list_prefix(lt, ll, &indent, nullptr, nullptr, nullptr, nullptr)) {
        return false;
    }

    size_t orig_off = editor_get_cursor();
    if (!shift) {
        if (indent >= MD_MAX_LIST_INDENT) return true;
        editor_move_home();
        if (!editor_insert_text("  ", 2)) return true;
        md_move_cursor_to_offset(orig_off + 2);
        return true;
    }

    /* Outdent: remove 1 leading tab or up to 2 leading spaces. */
    if (indent == 0) return true;
    size_t remove_n = 0;
    if (lt[0] == '\t') {
        remove_n = 1;
    } else {
        while (remove_n < 2 && remove_n < indent && lt[remove_n] == ' ') remove_n++;
    }
    if (remove_n == 0) return true;

    editor_move_home();
    for (size_t i = 0; i < remove_n; i++) editor_delete_forward();
    size_t target_off = (orig_off > line_off + remove_n) ? (orig_off - remove_n) : line_off;
    md_move_cursor_to_offset(target_off);
    return true;
}

bool md_toggle_checkbox(bool append_only)
{
    if (append_only) return false;

    int line = 0, col = 0;
    editor_get_cursor_pos(&line, &col);
    size_t ll = 0, line_off = 0;
    const char *lt = editor_get_line_off(line, &ll, &line_off);
    size_t indent = 0;
    bool is_task = false, checked = false;
    if (!md_parse_list_prefix(lt, ll, &indent, nullptr, &is_task, &checked, nullptr) ||
        !is_task) {
        return false;
    }

    size_t orig_off = editor_get_cursor();
    size_t mark_off = line_off + indent + 3; /* byte inside [ ] */
    md_move_cursor_to_offset(mark_off);
    editor_delete_forward();
    editor_insert_text(checked ? " " : "x", 1);
    md_move_cursor_to_offset(orig_off);
    return true;
}

static bool md_tab(bool append_only)
{
    return md_tab_shift(false, append_only);
}

static const fmt_help_row_t md_help[] = {
    { "# Title",      "Heading 1" },
    { "## .. ####",   "Headings 2 to 4" },
    { "**bold**",     "Bold (also __bold__)" },
    { "*italic*",     "Italic (also _italic_)" },
    { "***both***",   "Bold italic" },
    { "~~text~~",     "Strikethrough" },
    { "`code`",       "Inline code" },
    { "- item",       "Bullet list (Tab / Shift+Tab to nest)" },
    { "- [ ] task",   "To-do checkbox (Ctrl+D to toggle)" },
    { "1. item",      "Numbered list" },
    { "> text",       "Blockquote" },
    { "```",          "Start / end a code block" },
    { "---",          "Horizontal rule" },
    { "\\*",          "Backslash: type a marker literally" },
    { "text\\",       "Line break (also two spaces at the end)" },
    { NULL, NULL },
};

extern const editor_format_t md_editor_format = {
    md_scan_init,
    md_parse,
    md_mark,
    md_layout,
    md_line_is_plain,
    md_enter,
    md_tab,
    "Markdown formatting",
    md_help,
    NULL,
    NULL,
    NULL,
};
