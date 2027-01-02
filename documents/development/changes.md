# Changes

## 2nd January 2027 : version 1.5

- **`MOV R0,*R0+` and its like store the register as it was**, not after it has been increased : the same for every instruction that reads a register and then uses it with `*R+`. It was found by MDEX, on the Powertran Cortex, which has the same TMS9995.

## 1st January 2027 : version 1.4

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.3

- **On the SD card, everything but the ROMs is in `/software/ti99-2`**, which was `/ti99-2`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/ti99-2`.
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.2

- **On the SD card, the ROMs go in `/systems/roms/ti99-2`**, which were in `/roms`. **Everything else is in `/ti99-2`**, which was `/ti99_2`. Move yours, or it won't find them.
- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.
- **The menu's lists start in `/ti99-2`**, if it is there and nothing has been chosen yet, and not at the top of the card.
- **The lists of files show everything.** What can't be used here is grey, after the rest.

## 28th December 2026 : version 1.1

- **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift, on a board that has the launcher.
- **The debugger shows memory as separate bytes**, not run together.
- **`control.py` is the same in every one of these emulators.** What is only for this one is in `machine.py`, beside it. All the commands are in `documents/control.md`. Some have changed : `run` takes its frames in decimal. It can `try` a file from the PC, and `shot` takes PNG or PPM.
- `control.py`'s `cartridge` restarts the console. A cartridge taken out while it was running left the keyboard dead, and a steady note.
- **The debugger's keys are the same in every one of these emulators.** Up and Down move its memory, and Escape runs it. They are all in `documents/usage.md`.
- **The debugger's cycles are those since the frame began**, in decimal.

## 26th December 2026 : version 1.0

- **The first version.** A TI-99/2 with 32K of memory, four Hexbus disk drives, a cassette recorder, cartridges, a menu and a debugger, and TI's planned bit map.
