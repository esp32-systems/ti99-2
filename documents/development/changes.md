# Changes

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
