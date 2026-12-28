# Changes

## Not released yet

- **Its directories on the SD card have the same name as the project** : `/ti99_2` is now `/ti99-2`, and `/roms/ti99_2` is `/roms/ti99-2`. Rename yours, or it won't find your files.

## 28th December 2026 : version 1.1

- **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift, on a board that has the launcher.
- **The debugger shows memory as separate bytes**, not run together.
- **`control.py` is the same in every one of these emulators.** What is only for this one is in `machine.py`, beside it. All the commands are in `documents/control.md`. Some have changed : `run` takes its frames in decimal. It can `try` a file from the PC, and `shot` takes PNG or PPM.
- `control.py`'s `cartridge` restarts the console. A cartridge taken out while it was running left the keyboard dead, and a steady note.
- **The debugger's keys are the same in every one of these emulators.** Up and Down move its memory, and Escape runs it. They are all in `documents/usage.md`.
- **The debugger's cycles are those since the frame began**, in decimal.

## 26th December 2026 : version 1.0

- **The first version.** A TI-99/2 with 32K of memory, four Hexbus disk drives, a cassette recorder, cartridges, a menu and a debugger, and TI's planned bit map.
