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
- The 65816 runs one opcode after another in one loop (`cpu.c`, `cpu_runSpan`), and reads or writes two bytes next to each
  other with one look at the page map. The S-DD1's ROM windows are in the page map too; a DMA still gets unpacked data.
- The chips' functions have no weak stand-ins any more (`cart.c`): with them the linker left the DSP-1 and others out of
  the kit's build, and Super Mario Kart stayed black.
- The sound processor can run on the chip's second core (`snes.c`, `snes_publishApu`). Picture and sound stay the same to
  the bit, because the main core waits wherever the two processors can see each other. The helper goes before the task
  that draws the screen; behind it, it was stopped for milliseconds with the lock in its hand.
- The picture can be drawn on the second core too (`picture.c`). The main core writes down what the game does to the
  picture chip, and a task plays that list back and draws, while the game already goes on. When the game reads something
  only the picture chip knows, or the list is full, the main core does the rest of the list itself, so the pictures stay
  the same to the bit. In frames without a picture the main core does it all.
- The sound chip makes its samples in batches of up to 32, voice after voice, and only at once when the sound processor
  touches something a batch reads or writes (`dsp.c`, `dsp_flush`). The samples stay the same to the bit.
- A sound program's waiting loop is found while it runs and its laps are charged at once (`apu.c`, `apu_idleCycles`).
- While a game talks to the sound processor's ports the main core keeps the lock (`snes.c`, `apu_uses`): Gradius III asks
  up to 1,350 times a frame while it loads a stage's music.
- The app plays all 534 samples a frame (640 in PAL games) at 32,040 a second. Taking 533 of them for 32,000 a second left
  a hole in every frame, 19 dB under a tone of 2 kHz.
- The kit's app runs the core from the PSRAM instead of the flash (`retro-core/main/fast_code.c`).
- More than 10,000 cycles of sound processor time in one go are no longer dropped (`snes.c`).
- The window calculation is our own (`ppu.c`, `PpuWindows_Calc`).
- ExHiROM boards, over 4 MB (Trials of Mana, Tales of Phantasia), after LakeSnes's own later version (`cart.c`).
- A sound processor instruction takes effect when its time is over (`apu.c`). It took effect when the instruction began,
  which broke handshakes that leave no pause between two values (Rendering Ranger R2).
- The instruction after a write to $420B, or one to $4200 that lets an NMI through, runs before the interrupt
  (`cpu.h`, `uninterrupted`): Super Ninja Boy, WWF WrestleMania.
- A playing voice follows ADSR or GAIN by the register's present value, not by its value at key-on (`dsp.c`): Super
  Bomberman 2 waits for a fade made that way.
- A save state read and wrote one byte past the DMA registers' memory (`dma.c`).
- Memory is taken from the heap when a game starts, so the other emulators in this app keep theirs.

## Chips in cartridges
DSP-1, Cx4 (Mega Man X2, X3), SA-1 (Kirby Super Star, Super Mario RPG) and S-DD1 (Star Ocean, Street Fighter Alpha 2)
run on a PC. SPC7110 is there too but was never tried. The last three did not run with Snes9x 2005.

## What is not there
Super FX, DSP-2, DSP-3, DSP-4, OBC1 and ST01x chips; mouse and Super Scope. Of these Snes9x 2005 had
DSP-2 to DSP-4 and OBC1, so Top Gear 3000 (DSP-4) and Metal Combat (OBC1) no longer work as they did. Save states made with Snes9x cannot be
loaded: the app says so, and a new save renames the old file to `<name>.sav.snes9x`.

## Tests
`tools/tests/snes/build.sh` builds a PC program that plays a game without a window, prints one number for all its
pictures and one for its sound, and checks the save states; `all.sh` does that for a folder of games. 259 of 263 games ran that
way for 3,000 pictures; the other four need the Super FX chip. `build.sh` also compares the batches and the skipped
waiting loops with the plain way, on random tunes and random sound programs (`dsp.c`, `spc.c`). The sound
processor and the drawing have a thread each there, as on the kit; `ALONE=1` runs everything in one, and must give the same
numbers. `tools/lafvin/snes_qemu.py` runs the kit's app in Espressif's QEMU.
On a console, a build with `SNESSPEED=1` prints where the time goes (`retro-core/main/snes_speedtest.h`).
