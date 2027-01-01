# Using it

It is a TI-99/2, the small black and white computer that Texas Instruments showed in 1983 and never sold. It has a TMS9995 at 2.7MHz, 4K of memory and the 32K that plugged in, four disk drives on its Hexbus, and a cassette recorder. `install.md` is for putting a ready made version on. The ROMs have to be found first : see `roms.md`.

## On a PC

```
make -C source/ti99_2 emulator
build/ti99_2
```

It needs a C compiler, CMake and SDL3. `build/ti99_2 --help` lists the options.

| | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | Start one that is on the storage |
| `-disk1 <path>` to `-disk4` | A disk, or a directory, on the storage |
| `-tape <path>` | A tape on the storage |
| `-cartridge <path>` | A cartridge's ROM on the storage |
| `-load <file>` | A tape or a cartridge, from anywhere on the PC |
| `-boot 1` | Go past the title, to BASIC |
| `-no32k` | Without the 32K |
| `-bitmap` | With TI's CF40052 for its video chip : see below |
| `-slow` | Tapes take as long as real ones |
| `-turbo` | The TMS9995 as fast as there is time for |
| `-speed <n>` | Times real speed, 1 to 16. 0 is flat out |
| `-type <text>` | Type this once it is ready. `\n` is ENTER, and `\p` waits for a second |
| `-frames <n>` `-screenshot <file>` `-text` `-dump <file>` | Run for so long, then save the picture, the text or the memory |
| `-storage <dir>` `-headless` `-control [port]` | Where the "SD card" is, no window, and `control.py` |

## Starting

Any key at the title gives a list of one : `1 FOR TI-99/2 BASIC`. Press 1.

It is much like the TI-99/4A's BASIC, without colours, sound or sprites. The screen goes white while it uses a disk or a tape, as it did.

## The emulator's own keys

| | |
| --- | --- |
| Ctrl-F11 | The menu |
| Scroll Lock | The debugger |
| Ctrl-F12 | Turbo |
| Ctrl-Escape | Restart, as if it was turned off and on |

## The debugger

| | |
| --- | --- |
| Scroll Lock | Stop, and run again |
| F5, Escape | Run |
| F7, F8 | One instruction, or over a call |
| F9 | A breakpoint at the top line, or none |
| F2 | Back to where it is |
| F1 | Restart |
| 0-9, A-F | The code's address. With Shift, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab, held | The picture |

## The TI's keys

Letters, numbers and signs give what is on your own keyboard. There are no small letters. These are different :

| PC | TI | PC | TI |
| --- | --- | --- | --- |
| Escape | BREAK, which stops a program | Ctrl | CTRL |
| Alt | FCTN | F1 to F10 | FCTN 1 to FCTN 0 |
| Arrows | FCTN E, S, D and X | Backspace | FCTN S |
| Delete | FCTN 1, DEL | Insert | FCTN 2, INS |
| F12 | FCTN =, QUIT | | |

## The menu

Arrow keys move and change, and RETURN chooses. What you choose is kept in `ti99_2.cfg`, which is in `/software/ti99-2` on the board. In a list, a letter goes to the next name that starts with it.

- **Drive 1** to **4**, **Tape** and **New tape** : `files.md`.
- **Cartridge** restarts it. No real ones are known to have been kept.
- **32K of memory** and **Video chip** need a restart.
- **CPU** : "Turbo" gives it all the time that there is.
- **Tapes** : "Real" makes them take as long as they did.

## The bit map

TI planned another video chip, the CF40052, with a picture of 256 x 192 dots. "Video chip" in the menu puts it in.

- Its picture is TI's design, from their preliminary specification : 6K from `E000`, 32 bytes for each line, the highest bit on the left. The byte at `EF00` turns it on : bit 0 is the bit map, bit 1 a white border, and bit 2 white dots.
- **How the rest of the machine goes with it is our guess.** No TI-99/2 is known to have had one. The picture needs memory up to `F7FF` and a TI-99/2 has it only up to `EFFF`, so there is more here, up to `FFFF`.
- The TMS9995 has memory of its own at `F000` to `F0FB`, which hides what is under it. So a program can't write to most of lines 128 to 135, and they stay black, or white.
- `EF00` is in the picture too, at the left of line 120, so its first 8 dots are whatever the control byte is.
- BASIC keeps its own things where the bit map is, so it is only for machine code.

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts programs, presses keys, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py shot   save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
