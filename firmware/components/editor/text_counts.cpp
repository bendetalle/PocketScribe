/* Streaming word / paragraph / line / character counter.
 * Extracted from editor_ui.cpp (US-083 / RD-026). */

#include "text_counts.h"

#include <ctype.h>
#include <string.h>

void counts_init(text_counts_t *c)
{
    memset(c, 0, sizeof(*c));
    c->line_blank = true;
}

void counts_byte(text_counts_t *c, unsigned char ch)
{
    bool space = ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' ||
                 ch == '\f' || ch == '\v';
    if (space) {
        if (c->in_word && c->word_ok) {
            c->words++;
            if (!c->para_counted) { c->paras++; c->para_counted = true; }
        }
        c->in_word = c->word_ok = false;
    } else {
        c->in_word = true;
        if (ch >= 0x80 || isalnum(ch)) c->word_ok = true;
        c->line_blank = false;
    }
    if (ch == '\n') {
        if (c->line_blank) c->para_counted = false;
        c->line_blank = true;
    }
}

void counts_feed(text_counts_t *c, const char *t, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        unsigned char ch = (unsigned char)t[i];
        if ((ch & 0xC0) != 0x80) c->chars++;
        if (ch == '\n') c->lines++;
        counts_byte(c, ch);
    }
    if (len) c->last = t[len - 1];
    c->size += len;
}

void counts_finish(text_counts_t *c)
{
    counts_byte(c, '\n');                  /* ends the last word */
    if (c->size && c->last != '\n') c->lines++;
}
