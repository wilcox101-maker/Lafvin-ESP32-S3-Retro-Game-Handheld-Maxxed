# Game Boy Advance on the LAFVIN kit

A new app, `gbsp`, plays GBA games. Sources, sums and emulator runs are marked as such below.

## On the kit so far (the owner, 2026-12-29)

Screen kept at 80 MHz, picture scaled to fit, card on SPI. Words in quotes are the owner's.

| Game | Result |
|---|---|
| Apotris (4 MB) | "runs great" |
| Butano Fighter (3.4 MB) | "played decent"; serial log: 48 to 60 frames a second emulated, 20 to 30 drawn |
| Varooom 3D (8 MB) | runs, "maybe slow"; serial log: about 72% of full speed, about 15 drawn |

The same three games in Espressif's QEMU emulator, not photos of the kit. Apotris is by akouzoukos; Butano Fighter
and Varooom 3D are by Gustavo Valiente.

![Apotris, Butano Fighter and Varooom 3D](images/gba-homebrew.png)

One panic on a game menu pick in Butano Fighter on the first image; its text was not captured and it did not
repeat. That image's log showed 2.4 KB of the GBA task's 20 KB stack left after the plain menus, so the stack is
now 28 KB (10.7 KB left after save and both resets). Best-supported cause, not a proven one.

### Where a frame's time goes

Measured on the kit (image .15, 2026-12-29, Butano Fighter, 3.4 MB, scaled to fit, screen at 80 MHz, frameskip
Auto), averages over five seconds:

| Scene | Game speed | Drawn | Drawn frame | Skipped frame | Waiting for sound | Waits for the picture |
|---|---|---|---|---|---|---|
| calm | 59.9 fps | 30.0 fps | 9.8 ms | 6.1 ms | 8.3 ms a frame | 149, 0.9 ms a frame |
| busy | 51.3 fps | 18.8 fps | 25.8 ms (longest 32.6) | 9.6 ms | 3.5 ms a frame | 5,422, 4.9 ms a frame |

The busy scene ran slow while the processor still had time over. Sound paces the game, and the sound driver held
four buffers of 180 samples, 22 ms at 32,768 Hz. A drawn frame of 25.8 ms runs that dry, and the time is lost for
good: the quick frames after it can only fill the queue again, not catch up. A model with nothing in it but the
figures above gives 52.4 fps with four buffers (51.3 measured) and 59.7 with six or more. So the GBA app now asks
for eight, 44 ms (`rg_audio_set_largest_submit` in `main.c`). The price is 2.9 KB of internal memory and sound up
to 22 ms later. The 59.7 is an estimate until bench row 123 is run.

The same log showed calm scenes at 30 drawn frames for minutes, although a drawn frame took 10 ms and all 60 had
room. The automatic frame skipping remembered what drawing every frame had cost in the last busy scene and never
tried again. It now tries again half a minute after it last had to skip more, and less often while that fails
(`gbsp_frameskip_controller.h`; the kit's figures replayed in `tools/tests/test_gba_frameskip.c`). Whether the
second core keeps up with 60 pictures a second is not known: Scaling Off sends half the data Fit does.

The rest of a busy drawn frame is mostly the first core waiting for the second: the picture is drawn line by line
on the second core (`gba_render` in `video.cpp`), which also scales and sends frames to the screen, and the first
core stops whenever the game changes video memory while queued lines still need the old contents: about 58 times
in each drawn frame of the busy scene. In the emulated chip those waits are all for the sprite list (OAM): in its
busy scenes the game rewrites it on almost every line, and the renderer kept two copies. Image .16 keeps 64. Same run before and after, 5,400 frames: up to 12,943 sprite list waits in
five seconds before, 6 in the whole run after, and all 18 picture checksums the same.

On the kit, image .16 took Butano Fighter (Fit) from 94% speed, 56 fps and 67% busy to 100%, 60 fps and 61% busy
(the game menu's own line, one reading of each image; the scene need not have been the same).

**Varooom 3D** is held up differently (kit log, image .15): the game's own code takes a steady 12 ms a frame, but
the second core needs 13 to 25 ms for one picture, so a drawn frame takes 26 to 39 ms, a skipped one 10 to 13 ms,
and the game runs at 41 to 53 fps. Fit and Off are equal in the same scene. Two changes after image .16:

- The first core used to wait at the end of every drawn frame until the picture was complete. Now it goes on with
  the skipped frames, the second core finishes the picture meanwhile, and only the next drawn frame waits. Safe
  because each line is drawn from its own copy of the registers, sprite list, palette and video memory, and none
  of those copies is written during a skipped frame. That wait now counts as work for the automatic frame skipping.
- Sprite list and palette copies share one ring of 192 (1 KB each; 64 or 6 if that is not free), so either kind can
  have one for every line of a frame. With the drawing slowed down on purpose, Butano Fighter still waited four
  times a drawn frame for its 32 palette copies; now it does not wait.

Image .16, scaling Off, shows what is there to win: in its two slow windows the game ran at 41.2 and 47.5 fps, and
each frame spent 4.0 and 4.3 ms waiting for the picture, 5.4 and 2.4 ms reading the card and about 14 ms on the
game itself. Without the first of these the same figures give about 49 and 60 fps. That is an estimate; the rest of
the slow window is card reads, because the 8 MB game has a 3 MB cache.

What the two changes bring on the kit is not measured. Checked in the emulated chip with `GBATEST_SKIP=2`: checksums of all
500 pictures drawn in 1,500 frames are the same before and after, in all three free games, with save, load and both
resets (Varooom 3D only showed its menus there; with `GBATEST_START=2` it races, and 2,500 pictures are the same as
those of the one-core renderer); Varooom 3D and Butano Fighter also with no frames skipped. The same checksums came out with every line
slowed by 0.3 ms, which makes the drawing run into the skipped frames every time.

With `Debug log` on (game menu, About, Debug; it stays on for the next game too) the app prints every five
seconds, in release builds too:

    perf: emu 59.74 fps, draw 29.97 fps, exec D/S/max 9.50/6.26/45.29 ms, ...
    split: per frame cpu 8.06 ms, held up by picture 0.12 ms (3408 waits), card 0.49 ms (13 pages), ...

A `waits:` line after them divides the waits for the picture by what the game was changing: video memory,
sprites, palette.

`cpu` is what is left of the emulator's time after the waits for the picture and the card reads are taken off.

### Card reads in games over 3 MB

The kit keeps 96 pieces of 32 KB of a game in memory. One more piece from the card took about 40 ms in the windows
of the .16 log with the most card time (1.1 s for 27 pieces), longer than two frames, so each is a visible hitch.

gpSP drops the piece it loaded longest ago. It cannot tell that a piece is in use, because a loaded piece is read
directly, without passing the cache code; so the pieces a game needs all the time went out with the rest and came
back from the card. Now the older half stays in memory but is unmapped. A piece the game touches again is found
there and put back without a read, and only pieces left alone go. VAX/VMS and Berkeley Unix did the same on a
processor that could not tell them which pages were in use (Babaoglu and Joy, "Converting a swap-based system to do
paging in an architecture lacking page-referenced bits", SOSP 1981).

Same scripted run in the emulated chip, before and after (`gba_memory.c`, `gamepak_keep_page`):

| Game | Frames | Card reads before | after | of these, read before in the same run |
|---|---|---|---|---|
| Varooom 3D, several races | 12,600 | 140 | 106 | 26, now 1 |
| Butano Fighter | 3,600 | 23 | 16 | not counted |
| Apotris | 3,600 | 0 | 0 | 0 |

Every picture is the same (4,200 in Varooom 3D). What is left in Varooom 3D is parts of the game read for the first
time. Not measured on the kit; there the `split:` line shows pieces read and pieces kept.

### A game that hangs: check the file first

One of the owner's games (a European release, 8 MB on the cartridge) hung with looping sound whenever Start
skipped its opening. The emulator was sound; the file was 4,194,304 bytes, half the game. Traced in QEMU: the
game's own sound code looks tunes up in a table at file offset 0x46E0B8, the emulator answers past the end of
the file with the same filler a real console gives with no cartridge chip there, and the game's music routine
follows that for ever. Checked on the way and found intact: the ROM pages held in memory (compared with the file
every 15 frames, `GBATEST_ROMSUM=1`), with the real and the built-in BIOS, the translator and the interpreter.
Sources: the No-Intro list in the libretro-database project (size and CRC32 of every release) and the Game Boy
hardware database entry for that cartridge (a 64 Mbit ROM chip).

`tools/lafvin/check_romset.py <roms folder> <folder of No-Intro .dat lists>` compares every game on a card with
those lists and reports files that are cut short, smaller than the listed copy, altered or unlisted. It reads
only. A file is called cut short only when it shows so itself (a GBA game code, or a Mega Drive header that
declares more than the file holds); an older dump that stops where the game data ends, where the list records
the whole chip, passes when filling it up gives the listed checksum.

Not tried yet: the owner's own games, Scaling Off for comparison, saves across a power cycle, long play.

## Where it comes from

| Part | Source | Licence |
|---|---|---|
| GBA emulator core | gpSP by Exophase, with later work by notaz, davidgfnet and the libretro team | GPL-2.0-or-later |
| ARM to Xtensa code translator ("dynarec") for the ESP32-S3, the `xjit` executor, the second-core renderer and the sound shortcut | pjcau, with Shirian credited in the gpSP port; read from the mirror `ashkan89/xtensa-68000-dynarec` at `7c38b859` | GPL-2.0 |
| The Retro-Go app around it (`gbsp/`) | `DynaMight1124/retro-go` at `55b3277e`, copied from there | GPL-2.0 |
| Built-in BIOS | the open replacement BIOS that ships with gpSP (`bios/open_gba_bios.bin`); it is not Nintendo's | GPL-2.0 |

Changed here: `main/rg_compat.h` (this fork's Retro-Go is older than the one the app was written for),
`main/gbsp_shoulders.h` (L and R), the picture default, the build files (ESP32-S3 only; the RISC-V and plain-ESP32
parts were left out), the self-test, and a QEMU target.

Looked at and not used: `pcgamer404/gba4esp32` and 44gba (GPL-3.0, an interpreter, 13 to 23 frames a second by their
own figures), `ashkan89/retro-go` (GPL-3.0), mGBA (too slow on this chip in every report found).

## What speed to expect

**Measured by others, same chip and memory** (ESP32-S3 N16R8 at 240 MHz, from the dynarec's own results table; their
screen is an ILI9488 on an 8-bit parallel bus): 56 to 60 frames a second in play in 11 of 12 games tried, among them
Sonic Advance, Metal Slug Advance and a Turtles game; Mario Kart Super Circuit 44 to 51 in races; Need for Speed
Underground fell back to the slow mode, 13. A second report (Circuit Digest, a hand-built S3 console with the same
translator) gives Pokemon Emerald 56 to 62 and Golden Sun 35 to 50.

**Measured on the kit by the owner, 2026-12-29** (the firmware's own speed test, MENU > Bench, screen kept at
80 MHz, card in SPI mode): a full 320x240 picture in 16.5 ms; card reads 1,020 KB/s, writes 479 KB/s. From those:
a fitted GBA picture (320x213) is about 14.6 ms, inside the 16.7 ms a 60 Hz game allows, and one 32 KB piece of
a large game is about 31 ms of reading, so roughly two pictures lost each time play reaches new ground. No GBA
game has been run on the kit yet.

**Estimated for this kit, not measured.** Two things differ from those boards:

- *The screen link.* ST7789 on SPI at 40 MHz carries 5 MB a second. A 240x160 picture is 76.8 KB, so 15.4 ms: about
  60 a second at best, with nothing to spare. Stretched to fit (320x213) it is 136 KB, 27 ms: at most about 37.
  So at 40 MHz GBA starts unscaled (Options > Scaling: Off); the frameskip then drops pictures, not game speed.
  At 80 MHz both times halve (7.7 and 13.6 ms), so once the 80 MHz setting is kept in MENU > Bench, GBA starts
  scaled to fit instead. A scaling the player picks by hand is left alone. The owner tried 80 MHz on the kit on
  2026-12-29 and found the picture good in a short look; row 27 is the full check.
- *The card.* After the translator's code caches (3 MB) and the emulator's own memory, 3 MB of the 8 MB PSRAM is
  left to hold the game. Games up to about 3 MB sit in memory whole. Larger ones are read from the card in 32 KB
  pieces as play reaches them, so expect short pauses when a game enters new ground, worse on a slow card.

## Buttons

The kit has no shoulder buttons, so inside GBA games **OPTION is L and MENU is R**. Hold both for half a second to
choose between the game menu and the options. Options > Emulator options > L / R buttons switches this off, which
gives MENU and OPTION their usual jobs back and leaves the game without L and R. Host test:
`tools/tests/test_gba_shoulders.c`.

A Bluetooth LE pad can bring real shoulder buttons: the button set-up (Options > Bluetooth pad) now also asks
for **L** and **R**, and the GBA app uses them as the GBA's own. A set-up saved before this keeps working, with
L and R unset until it is run again. The kit's OPTION and MENU go on standing in for L and R unless that is
switched off. (The firmware's "USB gamepad" makes the kit a gamepad for a PC; it does not read a USB pad.)

## Games and files

- Games go in `roms/gba` on the card as plain `.gba` files. `tools/lafvin/build_romset.py` unpacks zipped ones.
- Saves are kept the way every Retro-Go app keeps them; save states work from the game menu.
- A real BIOS is optional: `retro-go/bios/gba_bios.bin`. None is in this repository and none is needed to start.
- Options > Emulator options > Fast CPU (dynarec): the first two minutes of a game run on probation. A game that
  crashes in them starts in the slow mode next time by itself.
- No game files are in this repository.

## Flash layout: one flash over USB

`gbsp` is a sixth app partition, 1.5 MB at 0xB10000, straight after the updater. The table before it is unchanged.
The updater refuses an image whose partition table differs from the one on the chip (`rg_update.c`), so a board on
an earlier image takes this one **once over USB**; after that, card and Wi-Fi updates work again.

## What was run

On a PC, in Espressif's QEMU (`esp_develop` 9.2.2) emulating an ESP32-S3, through `tools/lafvin/gba_qemu.sh`. That
script builds the app for the `lafvin-qemu` target (same code, a screen driver that keeps the picture in memory,
quad PSRAM because QEMU's octal model stops this firmware at start-up), puts a game on an emulated flash card,
plays scripted button presses and writes the pictures out as PNG files.

| Game (free homebrew, not in this repository) | Mode | Result |
|---|---|---|
| Butano Fighter (3.4 MB, larger than the cache) | translator | 1,800 frames, no crash, picture right |
| Varooom 3D (8 MB) | translator | 1,800 frames, no crash, picture right |
| Apotris (4 MB) | translator | 1,800 frames, no crash, picture right, game in play |
| Butano Fighter | slow mode (`GBAJIT=0`) | 900 frames, no crash |

This shows the translator, the executable-PSRAM mapping, the ROM paging and the Retro-Go glue work on the S3's
instruction set. It says **nothing about speed** (QEMU's timing is not the chip's), sound quality, the real screen
or the real card. Those are bench rows 43 to 50.

    . $IDF_PATH/export.sh
    GBATEST_FRAMES=1800 tools/lafvin/gba_qemu.sh /path/to/game.gba 150 /tmp/out

`GBATEST_SKIP=2` always leaves out two frames after a drawn one, so two builds draw the same frames and their
`GBATEST pictures … hash` lines can be compared.

The table above was run as development builds. With `GBAREL=1` the script builds with the release settings the kit's
image uses, so code that is left out of release builds is left out of the test too (a development-only function
called from release code once broke the kit build without any emulator run noticing). Run that way on 2026-12-29,
each with save, load and both resets from the game menu:

| Game | Mode | Result with `GBAREL=1` |
|---|---|---|
| Butano Fighter | translator | 1,800 frames, no crash |
| Varooom 3D | translator | 1,800 frames, no crash |
| Apotris | translator | 1,800 frames, no crash |
| Butano Fighter | slow mode (`GBAJIT=0`) | 900 frames, no crash |

The slow-mode build had stopped compiling when the frame-time log line went in (it read two ROM paging counters
that only exist with the translator); that is fixed. The kit always runs the translator, so it was never affected.

    GBAREL=1 GBATEST_FRAMES=1800 tools/lafvin/gba_qemu.sh /path/to/game.gba 200 /tmp/out

## Ideas not done yet

- Use the 3.4 MB of flash left after `gbsp` as a second, read-only home for the game being played, so large games
  stop reading from the card mid-play.
- Smaller translator caches for large games (more room for the game itself).
- Find idle loops automatically; gpSP's list (`gba_over.h`) knows about 200 games.
