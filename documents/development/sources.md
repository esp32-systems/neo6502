# Sources

| Source | |
| --- | --- |
| The Neo6502 firmware, github.com/paulscottrobson/neo6502-firmware, commit a0bc7c9 | All of `components/firmware`, unchanged but for its serial link, which is left out, MIT. Its BASIC and kernel are there as they were built. Also `source/tests/basic` |

## Code from the owner's other projects

| | From | |
| --- | --- | --- |
| `environment`, `runtime`, `scripts`, `control`, `roms`, `display`, `usb`, `hid`, `keyboard`, `sound`, `storage`, `network`, `common`, the menu, settings and turbo | `dragon-beta`, v1.0 | Names changed, C++ added, and the commands are the Neo's |
| `cpu65c02` | `commander-x16`, v1.0 | The debugger without the 65C816 |

`neo` is new, but for `neo_run.c`, which is from `dragon-beta`.

## Code by others

| | |
| --- | --- |
| Parts of the firmware | Its files say who. BASIC's `who` lists them |
| `display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

**The licence is MIT** (`LICENSE`), with the parts by others in `NOTICE`.
