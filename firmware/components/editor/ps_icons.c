/*
 * Crisp 16x16 1-bit (LV_COLOR_FORMAT_I1) iconography for PocketScribe
 * (RD-010 / US-032).
 *
 * Layout: 8-byte BGRA8888 palette (bit 0 = transparent, bit 1 = opaque black)
 * followed by 16 rows * 2 bytes/row (MSB first).
 */

#include "ps_icons.h"
#include "ps_motif_data.h"

#define PS_ICON_W      16
#define PS_ICON_H      16
#define PS_ICON_STRIDE 2
#define PS_ICON_PAL_BLACK \
    0x00, 0x00, 0x00, 0x00, \
    0x00, 0x00, 0x00, 0xff

/* Notebook / Book icon (16x16):
 *   ..############..
 *   ..##........##..
 *   ..##..####..##..
 *   ..##........##..
 *   ..##..####..##..
 *   ..##........##..
 *   ..##........##..
 *   ..##........##..
 *   ..##........##..
 *   ..##........##..
 *   ..##........##..
 *   ..##........##..
 *   ..##........##..
 *   ..##........##..
 *   ..############..
 *   ................ */
static const uint8_t s_icon_project_data[8 + PS_ICON_STRIDE * PS_ICON_H] = {
    PS_ICON_PAL_BLACK,
    0x3F, 0xFC,
    0x30, 0x0C,
    0x33, 0xCC,
    0x30, 0x0C,
    0x33, 0xCC,
    0x30, 0x0C,
    0x30, 0x0C,
    0x30, 0x0C,
    0x30, 0x0C,
    0x30, 0x0C,
    0x30, 0x0C,
    0x30, 0x0C,
    0x30, 0x0C,
    0x30, 0x0C,
    0x3F, 0xFC,
    0x00, 0x00,
};

/* Closed Folder icon (16x16):
 *   ................
 *   .######.........
 *   .#.....#........
 *   .#############..
 *   .#...........#..
 *   .#...........#..
 *   .#...........#..
 *   .#...........#..
 *   .#...........#..
 *   .#...........#..
 *   .#...........#..
 *   .#...........#..
 *   .#...........#..
 *   .#############..
 *   ................
 *   ................ */
static const uint8_t s_icon_folder_closed_data[8 + PS_ICON_STRIDE * PS_ICON_H] = {
    PS_ICON_PAL_BLACK,
    0x00, 0x00,
    0x7E, 0x00,
    0x41, 0x00,
    0x7F, 0xFC,
    0x40, 0x04,
    0x40, 0x04,
    0x40, 0x04,
    0x40, 0x04,
    0x40, 0x04,
    0x40, 0x04,
    0x40, 0x04,
    0x40, 0x04,
    0x40, 0x04,
    0x7F, 0xFC,
    0x00, 0x00,
    0x00, 0x00,
};

/* Open Folder icon (16x16):
 *   ................
 *   .######.........
 *   .#.....#........
 *   .###########....
 *   .#.........#....
 *   .#..###########.
 *   .#..#.........#.
 *   .#..#.........#.
 *   .#.#.........#..
 *   .#.#.........#..
 *   .##.........#...
 *   .##.........#...
 *   .#.........#....
 *   .##########.....
 *   ................
 *   ................ */
static const uint8_t s_icon_folder_open_data[8 + PS_ICON_STRIDE * PS_ICON_H] = {
    PS_ICON_PAL_BLACK,
    0x00, 0x00,
    0x7E, 0x00,
    0x41, 0x00,
    0x7F, 0xF0,
    0x40, 0x10,
    0x4F, 0xFE,
    0x48, 0x02,
    0x48, 0x02,
    0x50, 0x04,
    0x50, 0x04,
    0x60, 0x08,
    0x60, 0x08,
    0x40, 0x10,
    0x7F, 0xE0,
    0x00, 0x00,
    0x00, 0x00,
};

/* Markdown Scene / Page icon (16x16):
 *   ..#########.....
 *   ..#.......##....
 *   ..#.......#.#...
 *   ..#.......####..
 *   ..#..........#..
 *   ..#..######..#..
 *   ..#..........#..
 *   ..#..######..#..
 *   ..#..........#..
 *   ..#..####....#..
 *   ..#..........#..
 *   ..#..........#..
 *   ..#..........#..
 *   ..#..........#..
 *   ..############..
 *   ................ */
static const uint8_t s_icon_scene_data[8 + PS_ICON_STRIDE * PS_ICON_H] = {
    PS_ICON_PAL_BLACK,
    0x3F, 0xE0,
    0x20, 0x30,
    0x20, 0x28,
    0x20, 0x3C,
    0x20, 0x04,
    0x27, 0xE4,
    0x20, 0x04,
    0x27, 0xE4,
    0x20, 0x04,
    0x27, 0x84,
    0x20, 0x04,
    0x20, 0x04,
    0x20, 0x04,
    0x20, 0x04,
    0x3F, 0xFC,
    0x00, 0x00,
};

/* Sync ON icon (16x16 circular arrows):
 *   ................
 *   .....######.....
 *   ...##......##...
 *   ..#..........#..
 *   ..#........###..
 *   .#..........##..
 *   .#..............
 *   ................
 *   ................
 *   ..............#.
 *   ..##..........#.
 *   ..###........#..
 *   ..#..........#..
 *   ...##......##...
 *   .....######.....
 *   ................ */
static const uint8_t s_icon_sync_on_data[8 + PS_ICON_STRIDE * PS_ICON_H] = {
    PS_ICON_PAL_BLACK,
    0x00, 0x00,
    0x07, 0xE0,
    0x18, 0x18,
    0x20, 0x04,
    0x20, 0x1C,
    0x40, 0x0C,
    0x40, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x02,
    0x30, 0x02,
    0x38, 0x04,
    0x20, 0x04,
    0x18, 0x18,
    0x07, 0xE0,
    0x00, 0x00,
};

/* Sync OFF / Unconfigured icon (16x16 circle with diagonal slash):
 *   ................
 *   .....######.....
 *   ...##......##...
 *   ..#........#.#..
 *   ..#.......#..#..
 *   .#.......#....#.
 *   .#......#.....#.
 *   .#.....#......#.
 *   .#....#.......#.
 *   .#...#........#.
 *   .#..#.........#.
 *   ..##.........#..
 *   ..#..........#..
 *   ...##......##...
 *   .....######.....
 *   ................ */
static const uint8_t s_icon_sync_off_data[8 + PS_ICON_STRIDE * PS_ICON_H] = {
    PS_ICON_PAL_BLACK,
    0x00, 0x00,
    0x07, 0xE0,
    0x18, 0x18,
    0x20, 0x14,
    0x20, 0x24,
    0x40, 0x42,
    0x40, 0x82,
    0x41, 0x02,
    0x42, 0x02,
    0x44, 0x02,
    0x48, 0x02,
    0x30, 0x04,
    0x20, 0x04,
    0x18, 0x18,
    0x07, 0xE0,
    0x00, 0x00,
};

/* Battery icon (16x16):
 *   ................
 *   ................
 *   ................
 *   .############...
 *   .#..........#...
 *   .#.########.#...
 *   .#.########.##..
 *   .#.########.##..
 *   .#.########.##..
 *   .#.########.#...
 *   .#..........#...
 *   .############...
 *   ................
 *   ................
 *   ................
 *   ................ */
static const uint8_t s_icon_battery_data[8 + PS_ICON_STRIDE * PS_ICON_H] = {
    PS_ICON_PAL_BLACK,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x7F, 0xF0,
    0x40, 0x10,
    0x5F, 0xD0,
    0x5F, 0xD8,
    0x5F, 0xD8,
    0x5F, 0xD8,
    0x5F, 0xD0,
    0x40, 0x10,
    0x7F, 0xF0,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
};

/* Keyboard icon (16x16):
 *   ................
 *   ................
 *   ................
 *   .##############.
 *   .#............#.
 *   .#.##.##.##.#.#.
 *   .#............#.
 *   .#.##.##.##.#.#.
 *   .#............#.
 *   .#...######...#.
 *   .#............#.
 *   .##############.
 *   ................
 *   ................
 *   ................
 *   ................ */
static const uint8_t s_icon_kbd_data[8 + PS_ICON_STRIDE * PS_ICON_H] = {
    PS_ICON_PAL_BLACK,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x7F, 0xFE,
    0x40, 0x02,
    0x5B, 0x6A,
    0x40, 0x02,
    0x5B, 0x6A,
    0x40, 0x02,
    0x47, 0xE2,
    0x40, 0x02,
    0x7F, 0xFE,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
    0x00, 0x00,
};

#define PS_DEFINE_ICON(name, arr) \
    const lv_image_dsc_t name = { \
        .header = { \
            .w = PS_ICON_W, \
            .h = PS_ICON_H, \
            .stride = PS_ICON_STRIDE, \
            .cf = LV_COLOR_FORMAT_I1, \
        }, \
        .data_size = sizeof(arr), \
        .data = arr, \
    }

PS_DEFINE_ICON(ps_icon_project,       s_icon_project_data);
PS_DEFINE_ICON(ps_icon_folder_closed, s_icon_folder_closed_data);
PS_DEFINE_ICON(ps_icon_folder_open,   s_icon_folder_open_data);
PS_DEFINE_ICON(ps_icon_scene,         s_icon_scene_data);
PS_DEFINE_ICON(ps_icon_sync_on,       s_icon_sync_on_data);
PS_DEFINE_ICON(ps_icon_sync_off,      s_icon_sync_off_data);
PS_DEFINE_ICON(ps_icon_battery,       s_icon_battery_data);
PS_DEFINE_ICON(ps_icon_kbd,           s_icon_kbd_data);

/* Minimalist 48x36 1-bit sculpted keycap (pilcrow) + ruled folded page motif (RD-009). */
static const uint8_t s_emblem_boot_data[8 + sizeof(kPsMotifBits)] = {
    PS_ICON_PAL_BLACK,
    PS_MOTIF_BYTES
};

const lv_image_dsc_t ps_emblem_boot = {
    .header = {
        .w = PS_MOTIF_W,
        .h = PS_MOTIF_H,
        .stride = PS_MOTIF_STRIDE,
        .cf = LV_COLOR_FORMAT_I1,
    },
    .data_size = sizeof(s_emblem_boot_data),
    .data = s_emblem_boot_data,
};

/* 392x47 1-bit Montserrat PocketScribe wordmark (RD-009). */
static const uint8_t s_wordmark_boot_data[8 + sizeof(kPsWordmarkBits)] = {
    PS_ICON_PAL_BLACK,
    PS_WORDMARK_BYTES
};

const lv_image_dsc_t ps_wordmark_boot = {
    .header = {
        .w = PS_WORDMARK_W,
        .h = PS_WORDMARK_H,
        .stride = PS_WORDMARK_STRIDE,
        .cf = LV_COLOR_FORMAT_I1,
    },
    .data_size = sizeof(s_wordmark_boot_data),
    .data = s_wordmark_boot_data,
};
