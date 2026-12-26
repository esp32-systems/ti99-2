# What it doesn't do

## What it hasn't got

- **The earlier TI-99/2**, with 24K of ROM.
- **Printers, RS-232, the Wafertape and the others on the Hexbus.** Only disk drives answer.
- **Formatting a disk.** There is no `FORMAT MEDIA`.
- **Sound.** The real one has none either.
- **Joysticks.** Nothing was found about any.

## What differs

- **What a program does to the video chip is seen from the next line**, not in the middle of one.
- **A disk drive takes no time.** A real one did.
- **How much of a line the picture stops the TMS9995 for** is from TI's description and MAME, and wasn't measured on a real one.
- **The bit map** isn't in any TI-99/2 that is known (`usage.md`).

## TI's own faults

These are in the ROMs, so a real one would do them too. MAME, a different emulator, does the third in the same way. The first two were found by following what the ROM does, as MAME can't use a disk here to compare.

- **`PRINT #1,REC 3:` stops the computer**, with `INTERNAL ERR`. Leave `REC` out, and the records are written one after another. `INPUT #1,REC 3:` works.
- **`PRINT EOF(1)` does too.** `IF EOF(1) THEN` and `A=EOF(1)` work.
- **After an `OLD` that fails**, the next one can say `I/O ERROR - 00`. Type it again.
