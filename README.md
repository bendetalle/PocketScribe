# PocketScribe

A fast, minimalist E-Ink pocket writerdeck firmware for the **Xteink X4 v2** (`ESP32-S3`, 4.3" `800×480` E-Ink, BLE keyboard-first).

PocketScribe pairs with **Obsidian + [Word-Smith](https://github.com/Sadsnake1/word-smith)** on desktop (synced via GitHub / Obsidian Git to an iCloud-backed vault) and dual-boots cleanly alongside **[CrossPoint](https://crosspointreader.com/) / CrossInk** e-reader firmware.

## Core Design
- **XType-class typing speed** (≤ 100 ms windowed dirty-rect E-Ink updates; zero background work on the keystroke path).
- **Obsidian + Word-Smith native:** 1:1 nested Markdown folders, YAML frontmatter (`synopsis`, custom properties), and `ws-structure.md` ordering, targets, and flags.
- **Modal + 2-Pane UX:** Project Homescreen, Modal Binder (`Alt+B`), Outliner (`Alt+O`) with instant `Tab` flipping, Linked Frontmatter Inspector, and keyboard-only Pinned Research Reference (`Alt+P`).
- **Dual-Boot & Deep-Sleep Stats:** CrossPoint-compatible 6.25 MB OTA slots (`otadata` at `0xE000`) with one-click OS switching and a zero-power white-background writing stats screen in deep sleep.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the full technical specification and verified codebase audit.

## Credits & Upstream Lineage

PocketScribe stands on the shoulders of the open-source writerdeck and Obsidian communities:
- **[Draftling](https://github.com/clackups/draftling)** by `clackups` (MIT License) — primary firmware fork base (ESP-IDF v6.1+, LVGL 9.6, gap-buffer editor, pure-C `git_sync`, Linux/WASM simulators, and EPD quick-refresh integration).
- **[XType](https://github.com/arussellturner/XType)** by Russell Turner (MIT License) — origin of the fast windowed E-Ink typing LUTs and CrossPoint-compatible dual-boot `otadata` slot switcher.
- **[Word-Smith](https://github.com/Sadsnake1/word-smith)** by `Sadsnake1` (MIT License) — Obsidian writing studio whose `ws-structure.md` and YAML frontmatter format PocketScribe speaks natively.
- **[CrossPoint](https://crosspointreader.com/) / CrossInk** — companion pocket e-reader firmware supported in the alternate dual-boot slot.

## License

PocketScribe's source code is released under the **MIT License** — see [LICENSE](LICENSE). Bundled font derivatives (SIL Open Font License 1.1 and Bitstream Vera) and third-party libraries remain under their respective upstream licenses — see [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) and [NOTICE](NOTICE).
