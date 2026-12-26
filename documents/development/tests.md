# The tests

`python3 source/tests/ti99_2/run.py` needs `build/ti99_2` and a C compiler. Names of its parts after it, such as `Picture Hold`, run only those. GitHub runs the first part, which needs no ROMs, as it assembles some small ones of its own.

**Without ROMs** :

- The TMS9995 : 537 checks of what each instruction does, and its clocks.
- Memory, with and without the 32K, the ROM's two banks, and with the CF40052.
- How much the picture stops the CPU, full, empty, and with short lines.
- How long pictures take, by the TMS9995's own decrementer.
- Every pixel of a picture, for each value of the control byte, and of a bit map. Lines 128 to 135 of that aren't looked at.
- 41 of the keys.

**With TI's** :

- BASIC, and typing every character.
- A cartridge's program.
- Programs, files and the catalogue, in a directory and in an image.
- Tapes, quickly, at real speed and in turbo.
