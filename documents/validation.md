# What it was checked with

On the PC, 26th December 2026, unless it says otherwise.

## The tests

`python3 source/tests/ti99_2/run.py` : none is wrong. `development/tests.md` says what they check. The TMS9995 has 537 checks of its own.

## Compared with MAME

Both ran the same programs, with the same ROMs.

| | Here | MAME |
| --- | --- | --- |
| BASIC, adding 1,500 numbers | 774 pictures | 765 |
| BASIC, 300 square roots | 1,067 pictures | 1,027 |

The second is because MAME's `DIV` is quicker than TI's data manual says. About 80 instructions were timed in both, one by one. Those that differ (`DIV`, `DIVS`, `MPYS`, `LDCR`, `STCR`, `X`, and shifts that take their count from R0) are as the manual has them here.

## The rest

- BASIC, with the 32K and without it.
- Tapes : saved, checked and loaded in BASIC, quickly, at real speed and in turbo.
- Disks, in a directory and in an image of a TI-99/4A's disk : programs, each sort of file, adding to one, the end of one, records by number, deleting, and the list of a disk.
- A cartridge of our own, as no real one was found.
- The bit map, by a program of our own.
- The menu, the settings and the debugger, by looking at pictures of them.

## On the board

On an Olimex ESP32-P4-PC, with pictures looked at : the title, BASIC, a program saved and loaded on a directory of the SD card and on a tape made from the menu, the menu, and the debugger.

| | |
| --- | --- |
| Pictures a second | 60.0, and all of them drawn |
| The first core, running the TI | 20% |
| The second core, drawing | About 2.5% |
| Flat out | 5.4 times real speed, 323 pictures a second |
| Turbo | The TMS9995 is 5 times as fast, 13.4MHz |
| Memory left on the chip | 289K |

No keyboard or USB stick was plugged into it for this : keys came from `control.py`. Disk images, a cartridge and the bit map were only tried on the PC.
