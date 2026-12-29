# ROMs

The TI-99/2 needs its own ROMs, which are four files. They aren't in the repository, or built in.

## Where they go

**`/systems/roms/ti99-2/` on the SD card**. Make the two directories, and put them there.

- If any are missing, the display lists them, and it starts by itself when they are all there.
- Or send them from the PC to a board that is running, even one that is waiting for them : `python3 source/scripts/control.py roms`.
- **On the PC** the "SD card" is the `-storage` directory, so it is `systems/roms/ti99-2/` in that. If it isn't there, `build/roms/ti99-2/`, beside the program, is looked in.

## Which

They have the names that MAME gives them. They are its `ti99_232`, the later TI-99/2, with 32K of ROM.

| File | Bytes | What | SHA-256 |
| --- | --- | --- | --- |
| `rom0000.u2a` | 8192 | From `0000` | `327ea81fbfe7cdeb5ed3cc22f0da5b798a0b6aa0598ee714fae912b6c48e3a54` |
| `rom2000.u12` | 8192 | From `2000` | `cc42ba2ccb2767697f46854b570eaaa03cdcdfff1fecc44f67621b219f92c14d` |
| `rom4000a.u3` | 8192 | From `4000`, the first of two | `3d573f4efafd0dc400739b50b235f5a0829a7f1a10609b507c45e7053be527f0` |
| `rom4000b.u2b` | 8192 | The second | `90d440b275367a0f7ebc7bf8be38e0568f678a2bb06cb3cd01b471544a59d3c9` |

The earlier TI-99/2, with 24K of ROM (`ti99_224`), isn't done.

## May they be published?

**No.** They are Texas Instruments', and nothing was found that allows it, so they aren't in the repository.
