#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string>

/* Pure formatting helpers shared by Help, About/HWInfo, and File Info
 * screens. Extracted from editor_ui.cpp (US-083 / RD-026). */

void ps_format_size(char *buf, size_t len, uint64_t bytes);
void ps_format_mem(char *buf, size_t len, uint64_t bytes);
void ps_format_mac(char *buf, size_t len, const uint8_t *m);
void ps_help_heading(std::string &out, const char *title);
void ps_help_row(std::string &out, int cols, int keycol,
                 const char *key, const char *desc);
