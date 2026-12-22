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
| **Bet 4** | **Open-Source Release & Daily-Driver Reliability** | Harden PocketScribe's firmware, licensing, security, concurrency, and active power efficiency into a trustworthy, community-ready open-source release on Xteink X4 hardware. |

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

### `OKR-04` (Bet 4 — Committed, Cycle 2)
**Objective:** Harden PocketScribe into a trustworthy, community-ready open-source daily driver on the Xteink X4.

| Key Result | Verb | Metric | Baseline | Target | Current | Score | Paired Quality Guardrail | Linked Initiative |
| :--- | :--- | :--- | :--- | :--- | :--- | :---: | :--- | :--- |
| **OKR-04.1** | Resolve | pre-public licensing, privacy, security, and concurrency audit backlog items (`BL-029`–`BL-043`) | 0 of 15 resolved (0%) | 15 of 15 resolved (100%) | 15 of 15 resolved (`BL-029` graduated in `RD-023` / `v0.17.0`; `BL-030`–`BL-033` graduated in `RD-024`; `BL-034`–`BL-040` graduated in `RD-025`; `BL-041`–`BL-043` graduated in `RD-026` / `v0.20.2`) | 1.00 | Zero changes to `editor.cpp` keystroke path and 100% pass rate across host ASan/UBSan, WASM, and ESP-IDF builds | `RD-023`, `RD-024`, `RD-025`, `RD-026` |
| **OKR-04.2** | Reduce | active drafting power draw and BLE reconnect wake-to-type latency on Xteink X4 v2 | No PM / tickless idle (`+3 dBm` BLE TX, ~1–3 s reconnect discovery) | Tickless idle + BLE modem sleep (`-9 dBm` default TX) & `< 250 ms` cached-GATT wake | `RD-019` shipped (`US-084`–`US-086`, `BL-024` & `BL-028` Done) | 1.00 | Zero regression in `≤ 100 ms` keystroke-to-glass E-Ink latency or BLE keystroke reliability | `RD-019` |
| **OKR-04.3** | Eliminate | manual PAT and `git.cfg` setup steps required for new writers to connect GitHub sync | Manual fine-grained PAT creation + SD card `git.cfg` editing | 100% on-device QR OAuth Device Flow (`< 60 s` setup) | `RD-018` (`v0.22.0`) shipped: native RFC 8628 GitHub QR Sign-In + repo/`Word-Smith/` picker verified on X4 v2 (`US-087`–`US-089` Done) | 1.00 | Zero backend relay servers required; 100% backward compatibility with manual `git.cfg` PATs | `RD-018` |
