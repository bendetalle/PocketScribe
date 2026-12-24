# Third-Party Licenses & Notices

PocketScribe's original source code is released under the **MIT License** (see [LICENSE](LICENSE)).

**Important Scope Note:** Bundled font derivatives (`ps_font_lexend_*.c`, `ps_sleep_font.h`, `ps_motif_data.h`, and `firmware/components/fonts/hires_*.c`) and third-party libraries retain their own upstream licenses and are **not** relicensed under MIT. In particular, Lexend Deca, Montserrat, and Noto Sans Mono bitmap derivatives are **Modified Versions** distributed under the **SIL Open Font License 1.1 (OFL-1.1)**, and Hack bitmap derivatives are governed by the **Bitstream Vera Font License** and **MIT License**.

See also [NOTICE](NOTICE) for Apache License 2.0 attribution notices.

---

## Summary Inventory

| Component | Category | Files / Target | Upstream Source | License |
| :--- | :--- | :--- | :--- | :--- |
| **Draftling** | Upstream firmware base | `firmware/`, `linux/`, `web_client/` | [clackups/draftling](https://github.com/clackups/draftling) | MIT |
| **XType** | E-Ink quick LUTs & dual-boot | `epd_ssd1677_quick.cpp`, `epd_uc8179_quick.cpp`, `display_xteink_epd.cpp`, `dual_boot.cpp`, `partitions_dual.csv` | [arussellturner/XType](https://github.com/arussellturner/XType) | MIT |
| **FreeInk SDK** | Xteink X4 EPD driver & pins | `display_xteink_epd.cpp`, `boards/xteink_x4_classic.h` | [Free-Ink/freeink-sdk](https://github.com/Free-Ink/freeink-sdk) | MIT |
| **Word-Smith** | Plain-text format compatibility | `ws_structure.cpp`, `frontmatter.cpp`, `sleep_stats.cpp` (no source bundled) | [Sadsnake1/word-smith](https://github.com/Sadsnake1/word-smith) | MIT |
| **Lexend Deca** | Bundled prose font derivatives | `firmware/components/editor/ps_font_lexend_{14,16,20,22,26,30}.c` | [googlefonts/lexend](https://github.com/googlefonts/lexend) | SIL OFL 1.1 |
| **Montserrat** | Bundled sleep/wordmark & LVGL UI fonts | `ps_sleep_font.h`, `ps_motif_data.h`, LVGL `LV_FONT_MONTSERRAT_*` | [JulietaUla/Montserrat](https://github.com/JulietaUla/Montserrat) | SIL OFL 1.1 |
| **Noto Sans Mono** | Extended Latin glyph subsets | `firmware/components/fonts/hires_latina_*.c`, `hires_latinx_*.c` | [notofonts/latin-greek-cyrillic](https://github.com/notofonts/latin-greek-cyrillic) | SIL OFL 1.1 |
| **Hack (v3.003)** | Hi-res monospace font derivatives | `firmware/components/fonts/hires_{11,14,16,18}.c`, `hires_cyrillic_*.c`, `hires_latina_*.c`, `hires_latinx_*.c` | [source-foundry/Hack](https://github.com/source-foundry/Hack) | MIT + Bitstream Vera |
| **Greybeard (v1.0.0) / UW ttyp0** | Hebrew bitmap font subsets | `firmware/components/fonts/hires_hebrew_{11,14,16,18}.c` | [flowchartsman/greybeard](https://github.com/flowchartsman/greybeard) | MIT |
| **LVGL (v9.6.0)** | GUI library (ESP-IDF / Web / Linux) | Managed component / build dependency | [lvgl/lvgl](https://github.com/lvgl/lvgl) | MIT |
| **ESP-IDF (>= 6.1.0)** | ESP32-S3 SDK & RTOS | Build/link dependency (firmware) | [espressif/esp-idf](https://github.com/espressif/esp-idf) | Apache-2.0 |
| **espressif/esp_tinyusb (v2.3.0)** | ESP32-S3 USB MSC wrapper | `firmware/components/usb_msc/idf_component.yml` | [espressif/esp-usb](https://github.com/espressif/esp-usb) | Apache-2.0 |
| **espressif/tinyusb (v0.21.0~6)** | USB device stack | `firmware/components/usb_msc/idf_component.yml` | [hathach/tinyusb](https://github.com/hathach/tinyusb) | MIT |
| **miniz (v114)** | Zlib compression (Web / Linux / host tests) | Fetched by `web_client/Makefile`, `linux/Makefile`, `git_sync/test/host/run.sh` | [richgel999/miniz](https://github.com/richgel999/miniz) | MIT / Public Domain |
| **Kconfiglib** | Build-time Kconfig generator (Web / Linux) | Fetched by `web_client/Makefile`, `linux/Makefile` | [ulfalizer/Kconfiglib](https://github.com/ulfalizer/Kconfiglib) | ISC |
| **Linux target system libs** | OpenSSL, Wayland, XCB/X11, libffi | Linked in `linux/` builds only | System packages | Apache-2.0 / MIT |

---

## 1. SIL Open Font License 1.1 (OFL-1.1) Components

The following bundled font assets are **Modified Versions** (rasterized bitmap subsets) governed exclusively by the **SIL Open Font License 1.1** reproduced in full below. They are **not** licensed under MIT.

### 1.1 Lexend Deca
- **Copyright:** `Copyright 2018 The Lexend Project Authors (https://github.com/googlefonts/lexend)`
- **Reserved Font Name:** None
- **Files:** `firmware/components/editor/ps_font_lexend_14.c`, `ps_font_lexend_16.c`, `ps_font_lexend_20.c`, `ps_font_lexend_22.c`, `ps_font_lexend_26.c`, `ps_font_lexend_30.c`
- **Modification Notice:** 4-bit anti-aliased LVGL bitmap glyph subsets generated from `LexendDeca-Regular.ttf` for E-Ink prose rendering.

### 1.2 Montserrat
- **Copyright:** `Copyright 2011 The Montserrat Project Authors (https://github.com/JulietaUla/Montserrat)`
- **Reserved Font Name:** `"Montserrat"`
- **Files:** `firmware/components/editor/private_include/ps_sleep_font.h` (`s_kPsSleepFont16/22/32`), `firmware/components/editor/private_include/ps_motif_data.h` (`PS_WORDMARK_*`), and LVGL built-in Montserrat UI fonts (`CONFIG_LV_FONT_MONTSERRAT_*`)
- **Modification & RFN Compliance Notice:** `ps_sleep_font.h` and `ps_motif_data.h` are 1-bit rasterized Modified Versions for E-Ink sleep/boot rendering and do **not** use the Reserved Font Name `"Montserrat"` as a font file or family name (OFL-1.1 Condition 3).

### 1.3 Noto Sans Mono
- **Copyright:** `Copyright 2015 Google LLC (https://github.com/notofonts/latin-greek-cyrillic)`
- **Reserved Font Name:** `"Noto"`
- **Files:** Extended Latin glyph subsets merged into `firmware/components/fonts/hires_latina_{11,14,16,18}.c` and `firmware/components/fonts/hires_latinx_{11,14,16,18}.c` (see `firmware/components/fonts/tools/gen_latina.sh` and `gen_latinx.sh`)
- **Modification & RFN Compliance Notice:** These files are 1-bit rasterized Modified Versions (`hires_latina_*`, `hires_latinx_*`) and do **not** use the Reserved Font Name `"Noto"` as a font file or family name (OFL-1.1 Condition 3).

### Full Text of the SIL Open Font License, Version 1.1

```text
SIL OPEN FONT LICENSE Version 1.1 - 26 February 2007

PREAMBLE
The goals of the Open Font License (OFL) are to stimulate worldwide
development of collaborative font projects, to support the font creation
efforts of academic and linguistic communities, and to provide a free and
open framework in which fonts may be shared and improved in partnership
with others.

The OFL allows the licensed fonts to be used, studied, modified and
redistributed freely as long as they are not sold by themselves. The
fonts, including any derivative works, can be bundled, embedded,
redistributed and/or sold with any software provided that any reserved
names are not used by derivative works. The fonts and derivatives,
however, cannot be released under any other type of license. The
requirement for fonts to remain under this license does not apply
to any document created using the fonts or their derivatives.

DEFINITIONS
"Font Software" refers to the set of files released by the Copyright
Holder(s) under this license and clearly marked as such. This may
include source files, build scripts and documentation.

"Reserved Font Name" refers to any names specified as such after the
copyright statement(s).

"Original Version" refers to the collection of Font Software components as
distributed by the Copyright Holder(s).

"Modified Version" refers to any derivative made by adding to, deleting,
or substituting -- in part or in whole -- any of the components of the
Original Version, by changing formats or by porting the Font Software to a
new environment.

"Author" refers to any designer, engineer, programmer, technical
writer or other person who contributed to the Font Software.

PERMISSION & CONDITIONS
Permission is hereby granted, free of charge, to any person obtaining
a copy of the Font Software, to use, study, copy, merge, embed, modify,
redistribute, and sell modified and unmodified copies of the Font
Software, subject to the following conditions:

1) Neither the Font Software nor any of its individual components,
in Original or Modified Versions, may be sold by itself.

2) Original or Modified Versions of the Font Software may be bundled,
redistributed and/or sold with any software, provided that each copy
contains the above copyright notice and this license. These can be
included either as stand-alone text files, human-readable headers or
in the appropriate machine-readable metadata fields within text or
binary files as long as those fields can be easily viewed by the user.

3) No Modified Version of the Font Software may use the Reserved Font
Name(s) unless explicit written permission is granted by the corresponding
Copyright Holder. This restriction only applies to the primary font name as
presented to the users.

4) The name(s) of the Copyright Holder(s) or the Author(s) of the Font
Software shall not be used to promote, endorse or advertise any
Modified Version, except to acknowledge the contribution(s) or to
recognize the explicit permission of the Copyright Holder(s).

5) The Font Software, modified or unmodified, in part or in whole,
must be distributed entirely under this license, and must not be
distributed under any other license. The requirement for fonts to
remain under this license does not apply to any document created
using the Font Software.

TERMINATION
This license becomes null and void if any of the above conditions are
not met.

DISCLAIMER
THE FONT SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO ANY WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT
OF COPYRIGHT, PATENT, TRADEMARK, OR OTHER RIGHT. IN NO EVENT SHALL THE
COPYRIGHT HOLDER BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
INCLUDING ANY GENERAL, SPECIAL, INDIRECT, INCIDENTAL, OR CONSEQUENTIAL
DAMAGES, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE USE OR INABILITY TO USE THE
FONT SOFTWARE OR FROM OTHER DEALINGS IN THE FONT SOFTWARE.
```

---

## 2. Hack Font (MIT License + Bitstream Vera Font License)

- **Files:** `firmware/components/fonts/hires_{11,14,16,18}.c`, `hires_cyrillic_{11,14,16,18}.c`, `hires_latina_{11,14,16,18}.c`, `hires_latinx_{11,14,16,18}.c`
- **Upstream:** [source-foundry/Hack](https://github.com/source-foundry/Hack) (v3.003)

### Hack MIT License Notice

```text
Copyright (c) 2018 Source Foundry Authors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### Bitstream Vera Font License (Required Upstream Notice for Hack / DejaVu)

```text
Copyright (c) 2003 by Bitstream, Inc. All Rights Reserved. Bitstream Vera is
a trademark of Bitstream, Inc.

Permission is hereby granted, free of charge, to any person obtaining a copy
of the fonts accompanying this license ("Fonts") and associated
documentation files (the "Font Software"), to reproduce and distribute the
Font Software, including without limitation the rights to use, copy, merge,
publish, distribute, and/or sell copies of the Font Software, and to permit
persons to whom the Font Software is furnished to do so, subject to the
following conditions:

The above copyright and trademark notices and this permission notice shall
be included in all copies of one or more of the Font Software typefaces.

The Font Software may be modified, altered, or added to, and in particular
the designs of glyphs or characters in the Fonts may be modified and
additional glyphs or characters may be added to the Fonts, only if the fonts
are renamed to names not containing either the words "Bitstream" or the word
"Vera".

This License becomes null and void to the extent applicable to Fonts or Font
Software that has been modified and is distributed under the "Bitstream
Vera" names.

The Font Software may be sold as part of a larger software package but no
copy of one or more of the Font Software typefaces may be sold by itself.

THE FONT SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
OR IMPLIED, INCLUDING BUT NOT LIMITED TO ANY WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF COPYRIGHT, PATENT,
TRADEMARK, OR OTHER RIGHT. IN NO EVENT SHALL BITSTREAM OR THE GNOME
FOUNDATION BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, INCLUDING
ANY GENERAL, SPECIAL, INDIRECT, INCIDENTAL, OR CONSEQUENTIAL DAMAGES,
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF
THE USE OR INABILITY TO USE THE FONT SOFTWARE OR FROM OTHER DEALINGS IN THE
FONT SOFTWARE.

Except as contained in this notice, the names of Gnome, the Gnome
Foundation, and Bitstream Inc., shall not be used in advertising or
otherwise to promote the sale, use or other dealings in this Font Software
without prior written authorization from the Gnome Foundation or Bitstream
Inc., respectively. For further information, contact: fonts at gnome dot
org.
```

---

## 3. MIT-Licensed Upstream Projects & Dependencies

The following projects are distributed under the standard **MIT License** (see full MIT license text in [LICENSE](LICENSE)):

- **Draftling** — `Copyright (c) 2025 clackups` ([github.com/clackups/draftling](https://github.com/clackups/draftling))
  Upstream ESP-IDF / LVGL firmware base, gap-buffer editor, smart-HTTP `git_sync` engine, E-Ink backend, and Linux/WASM simulators.
- **XType** — `Copyright (c) 2026 Russell Turner` ([github.com/arussellturner/XType](https://github.com/arussellturner/XType))
  Fast windowed E-Ink typing LUTs (`epd_ssd1677_quick.cpp`, `epd_uc8179_quick.cpp`, `display_xteink_epd.cpp`) and CrossPoint-compatible `BootRecord` `otadata` dual-boot slot switching (`dual_boot.cpp`, `partitions_dual.csv`).
- **FreeInk SDK** — `Copyright (c) FreeInk contributors` ([github.com/Free-Ink/freeink-sdk](https://github.com/Free-Ink/freeink-sdk))
  Xteink X4 pin assignments, panel controller detection probe, and `SSD1677`/`UC8179`/`UC8279` register sequences (`boards/xteink_x4_classic.h`, `display_xteink_epd.cpp`).
- **Word-Smith** — `Copyright (c) 2026 Sadsnake1` ([github.com/Sadsnake1/word-smith](https://github.com/Sadsnake1/word-smith))
  No source code bundled; PocketScribe implements plain-text format compatibility with Word-Smith's `ws-structure.md`, `ws-history.md`, and YAML frontmatter conventions.
- **Greybeard (v1.0.0)** — `Copyright (c) 2021 flowchartsman` ([github.com/flowchartsman/greybeard](https://github.com/flowchartsman/greybeard)), derived from **UW ttyp0** (`Copyright (c) 2012-2015 Uwe Waldmann`, permissive MIT-style license). Hebrew bitmap glyph subsets in `firmware/components/fonts/hires_hebrew_{11,14,16,18}.c`.
- **LVGL (v9.6.0)** — `Copyright (c) 2025 LVGL Kft` ([github.com/lvgl/lvgl](https://github.com/lvgl/lvgl)). Built-in LVGL font assets (e.g., FontAwesome symbols and Montserrat) retain their upstream notices per LVGL's `COPYRIGHTS.md`.
- **TinyUSB (`espressif/tinyusb` v0.21.0~6)** — `Copyright (c) 2012-2026, hathach (tinyusb.org)` ([github.com/hathach/tinyusb](https://github.com/hathach/tinyusb)).
- **miniz (v114)** — `Copyright (c) 2013-2014 RAD Game Tools and Valve Software; Copyright (c) 2010-2014 Rich Geldreich and Tenacious Software LLC` ([github.com/richgel999/miniz](https://github.com/richgel999/miniz)) — MIT License / Public Domain (used in `web_client`, `linux`, and host unit tests).
- **Linux target X11 / Wayland / FFI libraries** (Linux desktop build only): Wayland / `wayland-protocols`, `libxcb`, `libXau`, `libXdmcp`, and `libffi` (MIT License).
- **ESP Web Tools** — `Copyright (c) ESPHome` ([github.com/esphome/esp-web-tools](https://github.com/esphome/esp-web-tools)) — MIT License. Loaded at runtime from `unpkg.com` by `web_flasher/index.html` (no code vendored in this repository).

---

## 4. ISC-Licensed Build Dependency

### Kconfiglib (Web & Linux Simulator Builds Only)

- **Upstream:** [ulfalizer/Kconfiglib](https://github.com/ulfalizer/Kconfiglib)

```text
Copyright (c) 2011-2019, Ulf Magnusson

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
```

---

## 5. Apache License 2.0 Dependencies

The following components are linked into firmware or Linux desktop builds under the **Apache License, Version 2.0** (see [NOTICE](NOTICE) and `http://www.apache.org/licenses/LICENSE-2.0`):

- **ESP-IDF (`>= 6.1.0`)** — `Copyright (c) Espressif Systems (Shanghai) Co., Ltd.` ([github.com/espressif/esp-idf](https://github.com/espressif/esp-idf))
- **espressif/esp_tinyusb (`v2.3.0`)** — `Copyright (c) Espressif Systems (Shanghai) Co., Ltd.` ([github.com/espressif/esp-usb](https://github.com/espressif/esp-usb))
- **OpenSSL** (Linux desktop build and host test targets only) — `Copyright (c) The OpenSSL Project Authors` ([openssl.org](https://www.openssl.org/))
