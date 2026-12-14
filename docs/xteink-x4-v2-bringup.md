# Xteink X4 v2 ("Classic") Hardware Bring-Up, Dual-Boot & SPI Benchmark Guide

## 1. Verified Xteink X4 v2 Pin Map (`boards/xteink_x4_classic.h`)

Cross-checked against XType `[env:x4c]` / FreeInk SDK (`xteink-x4c-support.md`):

| Subsystem | Pins / Addresses | Notes |
| :--- | :--- | :--- |
| **Power Rail Latch** | `GPIO1` (`XTEINK_POWER_LATCH_PIN`) | Driven HIGH at boot for EPD + SD rail |
| **E-Paper SPI (`SPI2_HOST`)** | `SCLK=12`, `MOSI=11`, `CS=13`, `DC=14`, `RST=10`, `BUSY=18` | Auto-detects `SSD1677` / `UC8179` / `UC8279`; Quick LUTs enabled by default |
| **I2C Bus (CW2017 Gauge)** | `SDA=39`, `SCL=38`, addr `0x63` | Shared I2C bus |
| **MicroSD (SDMMC 1-bit)** | `CLK=41`, `CMD=42`, `D0=40`, `SD_POWER_EN=6` (active-low) | Power-cycled before mount |
| **Buttons (Active-Low RTC)** | `Power=3` (Wake/F1), `Up=0`, `Down=7`, `Left=5`, `Right=2`, `Enter=8`, `Esc=9` | Internal pull-ups, 5-sample debounce |

---

## 2. Building PocketScribe for Xteink X4 v2 & Checking Binary Size

With ESP-IDF v5.x/v6.x sourced (`. $IDF_PATH/export.sh`):

```bash
cd firmware

# 1. Build Xteink X4 Classic (X4 v2) preset (uses CrossPoint-aligned 6.25 MB dual-boot table)
idf.py --preset xteink_x4_classic build

# 2. Verify binary size fits safely under the 6.25 MB (0x640000 = 6,553,600 bytes) ota_0/ota_1 slot
idf.py --preset xteink_x4_classic size
```

### Benchmarking Windowed SPI Clock (`5 MHz` vs `20 MHz`)
- Default (`CONFIG_DRAFTLING_XTEINK_SPI_CLOCK_MHZ=5`): matches OEM firmware and avoids full-frame bulk-transfer artifacts.
- To benchmark XType's 20 MHz windowed SPI speed on physical X4 v2 hardware without editing C++ source:
  ```bash
  idf.py --preset xteink_x4_classic menuconfig
  # -> Draftling -> Xteink X4 EPD SPI clock (MHz) -> 20
  idf.py --preset xteink_x4_classic build flash monitor
  ```
  Drop back to `5` MHz if lower-panel fading appears during full-frame updates.

---

## 3. Dual-Boot Flashing Alongside CrossPoint / CrossInk (`partitions_dual.csv`)

Both `firmware/partitions_xteink_x4_classic.csv` and `firmware/partitions_dual.csv` match CrossPoint/XType's exact 16 MB dual-boot layout (`BL-004`):
- `nvs`: `0x9000` (`0x5000` = 20 KB, shared across both firmwares)
- `otadata`: `0xE000` (`0x2000` = two 4 KB `BootRecord` sectors)
- `app0` (`ota_0`): `0x10000` (`0x640000` = 6.25 MB)
- `app1` (`ota_1`): `0x650000` (`0x640000` = 6.25 MB)
- `spiffs`: `0xC90000` (`0x360000`)
- `coredump`: `0xFF0000` (`0x10000`)

### Flash PocketScribe (`ota_0`) + CrossPoint (`ota_1`) Over USB
```bash
PORT="$(ls /dev/cu.usbmodem* | head -1)"
BUILD="firmware/build/xteink_x4_classic"
CROSSPOINT_BIN="/path/to/crosspoint-x4c.bin"

# 1. Blank otadata (0xE000..0xFFFF) so the bootloader starts ota_0 cleanly
esptool.py --chip esp32s3 --port "$PORT" --after no-reset erase_region 0xE000 0x2000

# 2. Flash bootloader, dual-boot partition table, PocketScribe (ota_0), and CrossPoint (ota_1)
esptool.py --chip esp32s3 --port "$PORT" --baud 921600 write_flash \
  0x0      "$BUILD/bootloader/bootloader.bin" \
  0x8000   "$BUILD/partition_table/partition-table.bin" \
  0x10000  "$BUILD/pocketscribe.bin" \
  0x650000 "$CROSSPOINT_BIN"
```

Once flashed, open **F1 -> System & Storage -> Switch to `<CrossPoint>`** inside PocketScribe to write the next verified `BootRecord` (`state = 0xFFFFFFFF`, no rollback loop) into the inactive `otadata` sector and reboot cleanly into the alternate slot.
