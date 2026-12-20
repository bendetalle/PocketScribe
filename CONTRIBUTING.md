# Contributing to PocketScribe

Thank you for your interest in contributing to **PocketScribe**!

PocketScribe is an ESP-IDF v6.1+ / LVGL 9.6 E-Ink writerdeck firmware for the **Xteink X4 v2** (`ESP32-S3`, `800×480` E-Ink, BLE keyboard-first) that stays 100% native to **Obsidian + Word-Smith** over GitHub and dual-boots cleanly alongside **CrossPoint / CrossInk**.

---

## Core Engineering Invariants

1. **Zero Keystroke-Path Overhead (`editor.cpp`):**
   - Preserve `≤ 100 ms` keystroke-to-glass E-Ink typing latency on the Xteink X4 v2 (`UC8279` / `SSD1677` / `UC8179`).
   - Do **not** add SD card I/O, word counting, frontmatter parsing, or UI work to `firmware/components/editor/editor.cpp`'s keystroke insertion path. Keep new UI/data features isolated in sibling modules (`pocketscribe_nav.cpp`, `binder_ui.cpp`, `outliner_ui.cpp`, `inspector_ui.cpp`, `keymap.cpp`, `sleep_stats.cpp`, `dual_boot.cpp`).
2. **Dual-Boot `6.25 MB` Slot Budget:**
   - `pocketscribe.bin` must stay comfortably below `6,553,600` bytes (`0x640000`) to preserve bidirectional dual-boot with CrossPoint / CrossInk (`ota_0` @ `0x10000`, `ota_1` @ `0x650000`, `otadata` @ `0xE000`).
3. **Obsidian + Word-Smith Format Fidelity:**
   - YAML frontmatter writers must always close with `---` (never `...`).
   - `ws-structure.md` and `ws-history.md` writers must preserve `<!-- wordsmith:*:start/end -->` markers and untouched sections verbatim, and always write atomically.
4. **Licensing & Third-Party Attribution:**
   - PocketScribe's original code is **MIT** ([LICENSE](LICENSE)).
   - Never add third-party fonts, dictionaries, or libraries without verifying license compatibility and recording notices in [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) (and [NOTICE](NOTICE) for Apache-2.0 components).
5. **Never Commit Secrets:**
   - `git.cfg`, `wifi.cfg`, `settings.nvs`, and `.env` are gitignored; never hardcode Personal Access Tokens, Wi-Fi passwords, or private repository URLs in source or tests.

---

## Verification Before Opening a Pull Request

Run all applicable checks locally before submitting changes:

### 1. Host ASan / UBSan Unit Test Suites
```bash
sh firmware/components/editor/test/frontmatter/run.sh
sh firmware/components/editor/test/ws_structure/run.sh
sh firmware/components/editor/test/phase2/run.sh
sh firmware/components/editor/test/phase3/run.sh
sh firmware/components/editor/test/phase4/run.sh
sh firmware/components/editor/test/phase5/run.sh
sh firmware/components/git_sync/test/host/run.sh
```

### 2. WebAssembly Browser Simulator (`web_client/`)
Requires Emscripten (`emcc`) and GNU Make (`gmake` on macOS):
```bash
gmake -C web_client -j4
```

### 3. Linux Desktop Build Configuration (`linux/`)
```bash
python3 linux/tools/gen_sdkconfig.py
```

### 4. ESP-IDF Firmware Build (`xteink_x4_classic`)
Requires ESP-IDF v6.1+:
```bash
source ~/esp/esp-idf/export.sh
cd firmware
idf.py --preset xteink_x4_classic build
idf.py --preset xteink_x4_classic size
```

---

## Project Planning & Documentation

Product strategy, roadmap, active user stories, backlog items, and release notes live in `Documentation/` (`strategy.md`, `roadmap.md`, `backlog.md`, `releases.md`, `pm-data.json`). Technical architecture and hardware bring-up guides live in `docs/ARCHITECTURE.md` and `docs/xteink-x4-v2-bringup.md`.
