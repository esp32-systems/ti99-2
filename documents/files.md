# Disks and tapes

## Disks

The TI-99/2's disk drives were on its Hexbus. There are four, `HEXBUS.101` to `HEXBUS.104`, which are "Drive 1" to "Drive 4" in the menu. Each has a directory in it, or an image of a TI-99/4A's disk.

- **A directory** : choose it, and then "(this directory)". Each file in it is a file on the disk. They are TIFILES files, which most TI programs on the PC use, so files can be copied in and out.
- **An image** is a `.dsk` file, with the disk's sectors in order. What is saved goes into it when the program closes the file. A new one can be made with the TI-99/4A emulator.

If nothing is chosen, they are the directories `dsk1` to `dsk4`, in `ti99_2`, which are made when something is saved.

### From BASIC

```
SAVE HEXBUS.101.PROG
OLD HEXBUS.101.PROG
DELETE "HEXBUS.101.PROG"
```

```
10 OPEN #1:"HEXBUS.101.DATA",OUTPUT
20 PRINT #1:"HELLO"
30 CLOSE #1
40 OPEN #1:"HEXBUS.101.DATA",INPUT
50 IF EOF(1) THEN 90
60 INPUT #1:A$
70 PRINT A$
80 GOTO 50
90 CLOSE #1
```

To list a disk :

```
10 OPEN #1:"HEXBUS.101.",INPUT,INTERNAL,FIXED 38
20 INPUT #1:A$,A,B,C
30 PRINT A$;A;B;C
40 IF ASC(A$)<>0 THEN 20
```

That is a name, a sort, a size in sectors, and the length of a record each time. 1 and 2 are files to display, 3 and 4 internal ones, and 5 a program. The first line is the disk itself, with its size and what is left.

`HEXBUS.CA.101`, opened as `INPUT,DISPLAY,FIXED 28`, has the same as lines of text.

A BASIC program saved here won't load into a TI-99/4A, nor one of its into this. Files of data will.

## Tapes

A tape is a recording, `.wav`. "New tape, to save on" makes an empty one and puts it in. Then :

```
SAVE CS1
OLD CS1
```

The TI says when to press the recorder's buttons. There are none here : just press Enter each time. The tape turns while the TI is using it. When it gets to the end it goes back to the start, so what was just saved can be checked and loaded. "Rewind it" goes back to the start.

No recording of a real TI-99/2's tape was found to try.
