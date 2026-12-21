#pragma once

#include <stddef.h>
#include <stdbool.h>

/* Streaming word / paragraph / line / character counter shared by
 * File Info (Alt+I) and Word Goal (Ctrl+T). */
typedef struct {
    unsigned words, paras, lines, chars;
    size_t   size;
    bool     in_word, word_ok, line_blank, para_counted;
    char     last;
} text_counts_t;

void counts_init(text_counts_t *c);
void counts_byte(text_counts_t *c, unsigned char ch);
void counts_feed(text_counts_t *c, const char *t, size_t len);
void counts_finish(text_counts_t *c);
