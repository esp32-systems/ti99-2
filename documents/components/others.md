# The rest

- What all the emulators share (the display, USB, storage, network and so on) is a submodule, `source/shared`, from https://github.com/esp32-systems/components. Clone with `--recurse-submodules`, or the build fetches it. A part in `source/components` is used before one that is there.
- `tms9995` is from `ti99-8`, whose TMS9995 has nothing on its chip. This one has its memory and its decrementer, and its times are checked against each line of the tables in TI's data manual. `test/` checks it, and needs no ROMs.
- `display`, `keyboard`, `hid`, `usb`, `storage`, `roms`, `network`, `common` and `control` : from `jupiter-ace`. `source/runtime` is what stands in for the board on the PC, with SDL3.
- `source/ti99_2/main.c` has the options and the main loop, `input.c` the special keys, `menu.c` the menu, and `settings.c` what is kept.
- `control` answers `scripts/control.py`, by USB or by TCP.
- `scripts/as9995` is the assembler, from `ti99-8`. The tests use it.
- A new library part goes in both `source/components/CMakeLists.txt` and `source/runtime/CMakeLists.txt`.
