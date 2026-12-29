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
- **All 40 tables** were then put through the same script, with no table-specific code. 38 load, play and score in
  the 640x480 mode, and each gives identical pictures with 4 MB kept as with all memory present.
- **Eval and World War** stop while loading in the 640x480 mode: their `MV_G640.BNK` and `WW_G640.BNK` hold
  800-wide pictures (they are larger than the same tables' `_G800` files), and the game copies 800-byte rows over
  its own data. The reference emulator stops at the same instruction, so this is the game's files, not the
  interpreter. Both tables run in the default 800x600 mode, where they ask for 18 and 22 MB and read the swap
  file heavily at 4 MB kept.
- The interpreter agrees with Unicorn (QEMU's x86) over 1.8 million instructions compared one by one: start-up,
  unpacking the pictures and the attract mode.

Not done: nothing runs on the kit, high scores and settings are not kept (writes are refused), the mouse and joystick are absent, only the
640x480 mode was tried, and nobody has played it by hand; all input so far is a script.

## Numbers that decide the kit version (Space Ranger, 640x480 mode, measured on the PC)

| | Measured | What it means for an ESP32-S3 |
|---|---|---|
| Instructions per frame while playing | 120,000 typical, 233,000 at most | about 7 to 14 million a second at 60 frames |
| Share in three drawing routines of the shared engine | 70% (`_drawsprite` 48%, `_DrawPanel800` 18%, `_blitquadtoscreen` 3%) | written once natively, they serve all 40 tables |
| Floating point | 1% of instructions | no problem for single-precision hardware; the interpreter can keep doubles in software |
| Loading (unpacking pictures and sounds) | 305 million instructions | a minute or more interpreted; the unpacker is also shared code |
| Memory the program asks for | 8.8 MB (8.0 to 11.0 MB over the nine tables), plus 0.9 MB for the program | does not fit the kit's 8 MB whole; **runs in 4 MB with the rest kept in a file**, see below |

Speed looks reachable with a plain interpreter once the shared drawing and unpacking routines are replaced by
native code, found by name. That needs no translator on the kit and no translating ahead of time.

## Memory: 4 MB is enough

Where Space Ranger's 8.8 MB goes, measured by the game's own function names: pictures 5.2 MB (the table picture is
held three times, plus sprites, animations and colour tint tables), sounds 1.5 MB, the screen and one off-screen
picture 0.9 MB, the rest small. Little of it is in use at any moment, so the interpreter now cuts the program's
memory into 4 KB pages, keeps a set number in memory and moves the others to a swap file as needed
(`harness ... -r 4` keeps 4 MB). The game is not changed and does not notice.

Checked: with 4 MB kept, Space Ranger, Hunting, New York and Zodiac each ran 3,800 frames (63 seconds, 45 of them
play) with **the same instruction count, the same pictures (hash over every frame) and the same sound file** as
with all memory present. Space Ranger also ran at 3 MB and 2 MB.

| Table, 4 MB kept | Pages read / written while loading | In 45 s of play: read / written | Frames with more than 4 reads | Worst frame |
|---|---|---|---|---|
| Space Ranger | 1,940 / 1,924 | 199 / 118 | 7 | 17 pages |
| Zodiac | 1,989 / 1,869 | 184 / 50 | 2 | 5 |
| Hunting | 2,743 / 2,583 | 936 / 332 | 73 | 24 |
| New York | 1,945 / 1,880 | 951 / 443 | 71 | 44 |

What that means on the kit is an estimate until it runs there. The kit's card measured about 1,000 KB/s reading
and 480 KB/s writing, so a page costs roughly 4 ms to read and 8 ms to write: about 25 seconds added to loading,
and in play a short stall now and then (17 pages is about 70 ms). Hunting and New York stall more often and want
5 MB or a smarter choice of what to keep. The 4 MB does not count the interpreter's own tables, the kit's screen
buffer and the sound buffer, well under 0.5 MB together.

## Screen

The table picture is 640 pixels wide in the smallest mode and the game shows a 640x480 window of it that follows the
ball, with the score panel at the bottom. Halved, that is exactly the kit's 320x240.

## Sources

Listed in [`tools/winpin/README.md`](../../tools/winpin/README.md).
