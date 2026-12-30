# SNES for this firmware

LakeSnes, by angelo_wf and contributors (MIT, `LICENSE`), with the picture code snesrev made for their Zelda 3 and Super
Metroid ports (MIT, `LICENSE.snesrev`), in the faster version of the
[snes-retro-go-sd](https://github.com/sylverb/snes-retro-go-sd) project for the Game & Watch (MIT,
`LICENSE.snes-retro-go-sd`), commit 871e35c.
It replaces Snes9x 2005, whose licence does not allow commercial use and so does not go with the GPL code around it.
No code was taken from Snes9x. The old app is `main/main_snes9x.c`, built only with `SNES_OLD_CORE=1` (after a clean).

`snes_core.h` is all the app sees. `src/names.h`, made by `names.sh`, gives the core's names a prefix.

## Changed here
- Only the parts a build for this chip uses are left: branches for the other project's hardware, its measuring code and
  its hand-written ARM code are out.
- The Super FX code (from ZSNES, GPL-2.0) is left out, with tables that had been made from game code. Super FX games
  are refused with a message; they did not run before either.
- The 65816 reads and writes RAM and ROM through the page map without a call (`cpu.c`).
- The sound processor can run on the chip's second core (`snes.c`, `snes_publishApu`). Picture and sound stay the same to
  the bit, because the main core waits wherever the two processors can see each other.
- More than 10,000 cycles of sound processor time in one go are no longer dropped (`snes.c`).
- The window calculation is our own (`ppu.c`, `PpuWindows_Calc`).
- A save state read and wrote one byte past the DMA registers' memory (`dma.c`).
- Memory is taken from the heap when a game starts, so the other emulators in this app keep theirs.

## What is not there
Super FX, DSP-2, DSP-3, DSP-4, OBC1 and ST01x chips; mouse and Super Scope. Save states made with Snes9x cannot be
loaded: the app says so, and a new save renames the old file to `<name>.sav.snes9x`.

## Tests
`tools/tests/snes/build.sh` builds a PC program that plays a game without a window, prints one number for all its
pictures and sound, and checks the save states. `tools/lafvin/snes_qemu.py` runs the kit's app in Espressif's QEMU.
