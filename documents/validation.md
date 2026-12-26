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
