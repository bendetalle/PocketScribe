# 🧭 PocketScribe — Product Strategy & OKRs

## North Star
A pocket-sized, distraction-free E-Ink writerdeck on the **Xteink X4 v2** with **XType-class typing speed** that stays 100% native to **Obsidian + Word-Smith** and dual-boots cleanly alongside **CrossPoint / CrossInk**.

---

## Strategic Annual Bets

| Bet | Focus | Strategic Thesis |
| :--- | :--- | :--- |
| **Bet 1** | **Zero-Friction Pocket Drafting** | Deliver sub-100 ms E-Ink typing speed and minimalist Scrivener-style outlining on the Xteink X4 v2 without visual clutter. |
| **Bet 2** | **Obsidian & Word-Smith Native Continuity** | Sync nested Markdown folders, YAML frontmatter, and `ws-structure.md` losslessly via GitHub (bridged to iCloud) with zero proprietary formats. |
| **Bet 3** | **Dual-Purpose Hardware Freedom** | Dual-boot seamlessly alongside CrossPoint/CrossInk in 6.25 MB OTA slots and display a zero-power writing stats screen in deep sleep. |

---

## Active Cycle OKRs

### `OKR-01` (Bet 1 — Committed)
**Objective:** Deliver instant, distraction-free pocket drafting and outlining on the Xteink X4.

| Key Result | Verb | Metric | Baseline | Target | Current | Score | Paired Quality Guardrail | Linked Initiative |
| :--- | :--- | :--- | :--- | :--- | :--- | :---: | :--- | :--- |
| **OKR-01.1** | Achieve | keystroke-to-glass E-Ink typing latency | Unmeasured Draftling baseline | ≤ 100 ms (XType parity) | `RD-007` (`v0.7.0`) shipped: physical X4 v2 (`UC8279`) verified at `20 MHz` SPI with dirty-box `0x90` + `600 ms` `Settle` pass | 1.00 | Zero background work (word counts, SD writes, frontmatter parsing) on the keystroke path | `RD-004`, `RD-007` |
| **OKR-01.2** | Deliver | keyboard-driven Binder, Outliner, and 2-pane Reference workflow | 0 views | 100% core views verified | Phases 2, 3 & 5 (`RD-002`, `RD-003`, `RD-005`) delivered (`v0.5.9`, 9 ASan/UBSan suites + LVGL 9.6 WASM passing) | 1.00 | 0 ms added typing latency when secondary pane is open | `RD-002`, `RD-003`, `RD-005` |

### `OKR-02` (Bet 2 — Committed)
**Objective:** Establish seamless two-way continuity between Obsidian Word-Smith and the Xteink X4.

| Key Result | Verb | Metric | Baseline | Target | Current | Score | Paired Quality Guardrail | Linked Initiative |
| :--- | :--- | :--- | :--- | :--- | :--- | :---: | :--- | :--- |
| **OKR-02.1** | Achieve | lossless round-trip sync of nested Obsidian Markdown folders, YAML frontmatter, and `ws-structure.md` | 0% (flat-only sync) | 100% host-verified 3-way merge | `RD-001` (`v0.1.0`) & `RD-008` (`v0.6.0`) shipped: live private GitHub sync validated, 9 ASan/UBSan suites + LVGL 9.6 WASM passing | 1.00 | Zero corrupted `ws-structure.md` markers or broken frontmatter word counts (`---` fence only) | `RD-001`, `RD-008` |

### `OKR-03` (Bet 3 — Committed)
**Objective:** Provide effortless dual-boot hardware switching and zero-power sleep visibility.

| Key Result | Verb | Metric | Baseline | Target | Current | Score | Paired Quality Guardrail | Linked Initiative |
| :--- | :--- | :--- | :--- | :--- | :--- | :---: | :--- | :--- |
| **OKR-03.1** | Deliver | reliable dual-boot slot switching alongside CrossPoint/CrossInk and deep-sleep stats screen | 0% | 100% verified on X4 v2 hardware | `v0.7.0` (`RD-007`) shipped: `pocketscribe.bin` (`0x3347c0` / 49% free in `6.25 MB` slot), bidirectional `CrossPoint` dual-boot, `CW2017`, `SDMMC`, `7` buttons, `BLE`, Wi-Fi GitHub sync, and `Sleep Stats` verified on physical X4 v2 | 1.00 | Firmware binary stays safely under the 6.25 MB `ota_1` slot budget with zero rollback loops | `RD-004`, `RD-007` |
