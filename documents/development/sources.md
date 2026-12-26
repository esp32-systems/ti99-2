# Sources

| Source | |
| --- | --- |
| TI's TMS9995 Data Manual | The CPU, and each instruction's time |
| TI's product, software and I/O chip specifications for the TI-99/2, and its technical diagrams (WHTech) | The memory, the CRU, the keys and the picture |
| TI's preliminary specification of the CF40052 video chip (WHTech) | The bit map : section 2.7 has how it is laid out |
| TI's "Misc BASIC Info" for it (WHTech) | How its programs read a disk's catalogue |
| The ROMs, and what they do | Tapes, the Hexbus's messages, cartridges |
| MAME, run beside this one, and the notes in its driver | To compare. Facts only : none of its code is used |

`hardware.md` has what they said. Where they differ :

- The CF40052's specification has the control byte at `6F00`. The ROMs use `EF00`, and so does this.
- The earlier TI-99/2's documents have any character from `70` end a line. The ROMs here have shapes up to `7F` and use `FF`, so it is from `80`.
- MAME starts with the picture on. TI's I/O chip has it off when it is turned on, and so does this.

## Code from the owner's other projects

The framework is `jupiter-ace`'s and `ti99-4a`'s. The TMS9995, the disk drives, the assembler and some of the debugger are `ti99-8`'s. `ti99_2` is new.

## Code by others

| | |
| --- | --- |
| `display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `common/src/font.c` | From the Neo6502 firmware, MIT |
| `storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF | Downloaded when building |

**The licence is MIT** (`LICENSE`), with the parts by others in `NOTICE`.
