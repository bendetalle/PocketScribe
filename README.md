# PocketScribe

A fast, minimalist E-Ink pocket writerdeck firmware for the **Xteink X4 v2** (`ESP32-S3`, 4.26" `800×480` E-Ink, BLE keyboard-first).

PocketScribe pairs natively with **Obsidian + [Word-Smith](https://github.com/Sadsnake1/word-smith)** over GitHub (pure Markdown, nested folders, YAML frontmatter, `ws-structure.md`, and `ws-history.md`) and dual-boots cleanly alongside **[CrossPoint](https://crosspointreader.com/) / CrossInk** e-reader firmware in 6.25 MB OTA slots.

---

## Core Features
- **XType-class E-Ink typing speed:** `≤ 100 ms` keystroke-to-glass windowed dirty-rect updates (`20 MHz` SPI + `600 ms` `Settle` pass on `UC8279`/`SSD1677`/`UC8179`) with zero background work on the keystroke path and 6 anti-aliased **Lexend Deca** prose sizes (`14–30 px`).
- **Obsidian + Word-Smith native:** Lossless two-way recursive GitHub HTTPS sync (3-way merge, `.pocketscribe/` excluded), strict `---` YAML frontmatter hiding/editing, `ws-structure.md` scene ordering/targets/flags, and optional sibling `Word-Smith/` companion sync.
- **Scrivener-lite keyboard UX:** Project Homescreen, Folder Binder (`Ctrl+E` / `Alt+B`), Scene Outliner (`Ctrl+U` / `Alt+O`) with instant `Tab` flipping, Focus Mode (`Ctrl+H`), Split-Pane Linked Frontmatter Inspector & Pinned Reference (`Ctrl+2`/`Ctrl+3`, `Ctrl+K`/`Alt+P`), Markdown auto-bullets, and customizable shortcuts (`.pocketscribe/keymap.json`).
- **Dual-Boot & Zero-Power Sleep Stats:** CrossPoint-compatible `6.25 MB` `ota_0`/`ota_1` partition layout (`otadata` @ `0xE000`) with one-click OS switching and a crisp white-background writing stats screen (`Today`, `Session`, `Streak`, word count, battery) in deep sleep.

---

## Installing Prebuilt Firmware

### Browser Flasher (Recommended — Zero Install)
1. Open the GitHub Pages **PocketScribe Web Flasher** (`https://bendetalle.github.io/PocketScribe/`) in **Google Chrome** or **Microsoft Edge** (WebSerial required).
2. Connect your **Xteink X4 v2** over USB-C.
3. Click **Install PocketScribe**, pick the serial port, and wait ~30 seconds.

### Manual Download & Verification
Download the latest release assets from [GitHub Releases](https://github.com/bendetalle/PocketScribe/releases):
- **`pocketscribe-<tag>-xteink_x4_classic-app.bin`** (app-only, flash to `0x10000` / `ota_0`) — **dual-boot safe** when keeping an existing CrossPoint/CrossInk partition table and NVS intact.
- **`pocketscribe-<tag>-xteink_x4_classic-full.bin`** (merged full-flash, flash to `0x0`) — clean first-time install including `bootloader` (`0x0`), `partition-table` (`0x8000`), `ota_data_initial` (`0xE000`), and `pocketscribe.bin` (`0x10000`). Note: flashing the full image overwrites existing partition data.

Verify integrity before flashing:
```bash
shasum -a 256 -c SHA256SUMS.txt
```
(On Linux, use `sha256sum -c SHA256SUMS.txt`.)

---

## Building, Flashing & Testing

### 1. Xteink X4 v2 Firmware (ESP-IDF v6.1+)
```bash
source ~/esp/esp-idf/export.sh
cd firmware
idf.py --preset xteink_x4_classic build
idf.py --preset xteink_x4_classic size
```
For full pin maps, SPI clock tuning, and **CrossPoint / CrossInk dual-boot `esptool` flashing**, see [docs/xteink-x4-v2-bringup.md](docs/xteink-x4-v2-bringup.md).

### 2. WebAssembly Browser Simulator (`web_client/`)
Requires Emscripten (`emcc`) and GNU Make (`gmake` on macOS):
```bash
gmake -C web_client -j4
python3 web_client/tools/serve.py
```

### 3. Linux Desktop Build (`linux/`)
```bash
gmake -C linux -j4
```
See [linux/README.md](linux/README.md) for Wayland/X11 dependencies and packaging details.

### 4. Host Unit Tests (ASan / UBSan)
```bash
sh firmware/components/editor/test/frontmatter/run.sh
sh firmware/components/editor/test/ws_structure/run.sh
sh firmware/components/editor/test/phase2/run.sh
sh firmware/components/editor/test/phase3/run.sh
sh firmware/components/editor/test/phase4/run.sh
sh firmware/components/editor/test/phase5/run.sh
sh firmware/components/git_sync/test/host/run.sh
```

---

## Documentation & Contributing
- Technical architecture & upstream provenance: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)
- Xteink X4 v2 hardware bring-up & dual-boot guide: [docs/xteink-x4-v2-bringup.md](docs/xteink-x4-v2-bringup.md)
- Contribution guidelines & invariants: [CONTRIBUTING.md](CONTRIBUTING.md)

---

## Credits, Upstream Lineage & Community Inspiration

PocketScribe stands on the shoulders of the open-source writerdeck, e-reader, and Obsidian communities:
- **[Draftling](https://github.com/clackups/draftling)** by `clackups` (MIT License) — primary firmware fork base (ESP-IDF v6.1+, LVGL 9.6, gap-buffer editor, pure-C smart-HTTP `git_sync`, Linux/WASM simulators, and EPD quick-refresh integration).
- **[XType](https://github.com/arussellturner/XType)** by Russell Turner (MIT License) — origin of the fast windowed E-Ink typing LUTs and CrossPoint-compatible dual-boot `otadata` slot switcher.
- **[FreeInk SDK](https://github.com/Free-Ink/freeink-sdk)** (MIT License) — Xteink X4 pin maps, panel controller detection probe, and `SSD1677`/`UC8179`/`UC8279` register sequences.
- **[Word-Smith](https://github.com/Sadsnake1/word-smith)** by `Sadsnake1` (MIT License) — Obsidian writing studio whose `ws-structure.md`, `ws-history.md`, and YAML frontmatter format PocketScribe speaks natively.
- **[CrossPoint](https://crosspointreader.com/) / CrossInk** — companion pocket e-reader firmware supported in the alternate dual-boot OTA slot.
- **[MicroSlate](https://github.com/Josh-writes/microslate-firmware)** by Josh — fellow open-source X4 writerdeck community inspiration (no source code or assets bundled in PocketScribe).

---

## License

PocketScribe's source code is released under the **MIT License** — see [LICENSE](LICENSE). Bundled font derivatives (SIL Open Font License 1.1 and Bitstream Vera) and third-party libraries remain under their respective upstream licenses — see [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) and [NOTICE](NOTICE).
