# Ultimate Pinball tables (proof of concept, PC only)

*Ultimate Pinball* (Wildfire Studios, 2003; also sold as *Ultimate Pinball Gold*) holds 40 pinball tables for
Windows. This page records what was found in them, what runs today and what a version for the kit would take.
**Nothing here runs on the kit yet.** The code is in [`tools/winpin`](../../tools/winpin/README.md); you need your
own copy of the game, and its files never go in this repository.

## What the tables are

Each table is one program (about 600 KB), a sound file (`NAME.BNK`, 3 to 6 MB) and three picture files, one per
screen size (`xx_G640.BNK` is the smallest, 1 to 8 MB).

Every program still carries the makers' debug information: the name and source file of every function. With it
the 40 programs can be compared function by function (`tools/winpin/symbols.py compare`, addresses blanked):

| Part | Same in all 40 | Differs |
|---|---|---|
| Engine (`C:\PIN\ENGINE`: physics, lights, drawing, sound) | 83,027 bytes | 896 bytes |
| Makers' library (`C:\LIBRARY`: files, pictures, mixer) | 72,397 bytes | 0 |
| Watcom C runtime | 59,005 bytes | 0 |
| The table's own code (rules, triggers, flippers, modes) | 18,624 bytes | 814,192 bytes in total, about 20 KB a table |

So there is one engine, built into every table, and each table adds its own rules as compiled code. All 40 import
the same 119 Windows functions.

## What runs today

The tables are not rebuilt. An interpreter runs the original program, and a small stand-in answers the Windows
calls. Checked on a PC, with no screen (pictures and sound written to files):

- **Space Ranger** loads, shows its attract mode, starts a one-player game, launches the ball, flips, scores (733,000
  in a scripted minute), drains and serves the next ball. Its sound effects and music play.
- **Eight more tables** (Hunting, Ice Age, New York, Pool, Parallel Universe, Roller Coaster, San Francisco, Zodiac)
  ran the same script with no change to the code and all scored. The other 31 were not tried.
- The interpreter agrees with Unicorn (QEMU's x86) over 1.8 million instructions compared one by one: start-up,
  unpacking the pictures and the attract mode.

Not done: high scores and settings are not kept (writes are refused), the mouse and joystick are absent, only the
640x480 mode was tried, and nobody has played it by hand; all input so far is a script.

## Numbers that decide the kit version (Space Ranger, 640x480 mode, measured on the PC)

| | Measured | What it means for an ESP32-S3 |
|---|---|---|
| Instructions per frame while playing | 120,000 typical, 233,000 at most | about 7 to 14 million a second at 60 frames |
| Share in three drawing routines of the shared engine | 70% (`_drawsprite` 48%, `_DrawPanel800` 18%, `_blitquadtoscreen` 3%) | written once natively, they serve all 40 tables |
| Floating point | 1% of instructions | no problem for single-precision hardware; the interpreter can keep doubles in software |
| Loading (unpacking pictures and sounds) | 305 million instructions | a minute or more interpreted; the unpacker is also shared code |
| Memory the program asks for | 8.8 MB (8.0 to 11.0 MB over the nine tables), plus 0.9 MB for the program | **does not fit** the kit's 8 MB as it is |

Speed looks reachable with a plain interpreter once the shared drawing and unpacking routines are replaced by
native code, found by name. That needs no translator on the kit and no translating ahead of time.

Memory is the open problem. Where Space Ranger's 8.8 MB goes, roughly: pictures, sprites and masks about 4 MB,
sounds held whole in memory about 2.2 MB, file buffers 1.5 MB, colour tint tables 0.6 MB, and two screen buffers
0.9 MB that are ours. The plan is to keep sounds on the card and play them from there, read the picture file without
the big buffers, and draw straight to the kit's screen. Whether that gets a table under about 5 MB is not known
until it is tried.

## Screen

The table picture is 640 pixels wide in the smallest mode and the game shows a 640x480 window of it that follows the
ball, with the score panel at the bottom. Halved, that is exactly the kit's 320x240.

## Sources

Listed in [`tools/winpin/README.md`](../../tools/winpin/README.md).
