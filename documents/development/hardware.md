# The hardware

- A crystal of 10.738635MHz. The TMS9995 has a quarter of it, 2.68MHz, and the video chip's dots are half of it. A line is 342 dots, which is exactly 171 of the CPU's clocks, and 262 lines make 59.92 pictures a second.
- Everything off the CPU is 8 bits wide, and each byte waits for one clock.

## Memory

| | |
| --- | --- |
| `0000` | ROM, 16K. The 128 characters' shapes are at `1C00`, 8 bytes each |
| `4000` | ROM, 8K, one of two. CRU bit `E000` chooses |
| `6000` | The cartridge port : its ROM, or the 32K of RAM |
| `E000` | 4K of RAM. The picture is at `EC00`, and its control byte at `EF00` |
| `F000`-`F0FB` | RAM on the TMS9995 |
| `FFFA` | Its decrementer. `FFFC` to `FFFF` are RAM on it |

The ROM looks for RAM when it starts, from `E000` down, so it finds the 32K by itself.

## The picture

It is 32 x 24 characters, black and white, read from the CPU's memory. The video chip stops the CPU (HOLD) from the first character of each line until the last one. A character over `7F` ends its line : the rest is blank, and the CPU goes on. BASIC puts `FF` there.

As it finishes the last line, it interrupts (level 4). Turning the picture off makes it white, and the CPU is never stopped.

`EF00` : bit 0 hides the characters, or on a CF40052 is the bit map ; bit 1 is a white border ; bit 2 is white characters on black.

## The CRU

| | |
| --- | --- |
| `E000`-`E00A` | Written : a row of keys, the one that is 0. The first is the ROM's bank too |
| `E000`-`E00E` | Read : the keys in that row, 0 if down |
| `E00E` | Written : the picture, on or off |
| `E800`-`E806` | The Hexbus's four data lines |
| `E808` `E80A` | Its HSK and BAV |
| `E80C` | Read : HSK is low, and it isn't the computer that has it so |
| `E80E` | The tape, in and out |
| `1EE0`-`1EFE` | The TMS9995's own flags |

## The Hexbus

BAV is low for a whole message. Half a byte is sent at a time, the low half first : it is put on the data lines, and HSK goes low. The one that is listening keeps HSK low until it has it.

The computer sends the device, the command, the file's number, the record, the size of its buffer and of the data (two bytes each, the low one first), and the data. The device answers with how much data there is, that, and a status. `ti2_drive.c` lists the commands.

## Tapes

FM : the signal changes at the start of each bit, and in the middle of a 1. The ROM times it with the decrementer. The program can't turn the recorder on or off.
