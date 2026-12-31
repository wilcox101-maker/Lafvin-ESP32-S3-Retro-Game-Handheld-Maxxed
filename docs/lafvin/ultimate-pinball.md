# Ultimate Pinball tables (Space Ranger plays on a kit; all 40 play on a PC)

*Ultimate Pinball* (Wildfire Studios, 2003; also sold as *Ultimate Pinball Gold*) holds 40 pinball tables for
Windows. This page records what was found in them, what runs today and what a version for the kit would take.
**Of the 40, only Space Ranger has run on a kit so far.** The player is in `retro-core/components/winpin` (the firmware builds it for
the ESP32-S3), its PC test tools in [`tools/winpin`](../../tools/winpin/README.md); you need your own copy of the
game, and its files never go in this repository.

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
- **Eval and World War** now play too, in their 800x600 mode: see "All 40 tables". In the 640x480 mode they stop while loading: their `MV_G640.BNK` and `WW_G640.BNK` hold
  800-wide pictures (they are larger than the same tables' `_G800` files), and the game copies 800-byte rows over
  its own data. The reference emulator stops at the same instruction, so this is the game's files, not the
  interpreter. Both tables run in the default 800x600 mode, where they ask for 18 and 22 MB and read the swap
  file heavily at 4 MB kept.
- The interpreter agrees with Unicorn (QEMU's x86) over 1.8 million instructions compared one by one: start-up,
  unpacking the pictures and the attract mode.

Not done in that first step: the mouse and joystick are absent, only the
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

## On the kit: experimental

**The tab is experimental.** It may load slowly and play below full speed, or not start at all: only Space
Ranger has been tried on a kit. The launcher has an **Ultimate Pinball** tab (`upb`). Copy your own tables into `roms/upb` on the card: for each
table its program, its sounds and its 640x480 pictures, for example `SPACERAN.EXE`, `SPACERAN.BNK` and
`SR_G640.BNK`. The `_G800` and `_G1024` files are not needed. The tab lists every `.EXE` that has a `.BNK` of the
same name, so the game's launcher and uninstaller stay out of the list. **Eval and World War need `MV_G800.BNK` and
`WW_G800.BNK` instead of their `_G640` files**; without it the player says so and goes back to the list.

| Button | Does |
|---|---|
| D-pad left / A | Left / right flipper |
| B or D-pad down | Plunger |
| START | "1": one player, starts the game |
| SELECT / D-pad right / D-pad up | Nudge from the left / from the right / up |
| MENU, OPTION | The usual menus; OPTION shows how much of the table is in memory and the pages moved to and from the card |

How it is put together (`retro-core/main/main_winpin.c`):

- The table gets what the kit has free less 2 MB for menus and the like, about 5.7 MB (4 MB up to image .16); the rest of its 20 MB address space waits in
  `retro-go/cache/winpin.swp` on the card. The folder with the tables is never written to. That file is made once
  at its full 20 MB, closed, and then used again by every table, so a RESET or power cut in the middle of a table
  leaves nothing behind (up to image .14 each run lost about 9 MB on the card: the file grew and was never closed).
  Space lost before is given back by a disk check on a PC.
- A table loads in one stretch of some hundred million instructions. The player runs it in pieces of 25,000
  (`winpin_step`), looks at the buttons after each, and shows the seconds, the instructions and the memory so far.
  **MENU leaves a table while it loads**, straight back to the list; a short tap is enough.
- Kit figures, Space Ranger, 2026-12-29:

  | Image | Load | In play, from the MENU line |
  |---|---|---|
  | 1.46-lafvin.13 | 8 min 11 s (308 million x86 instructions) | speed 19%, 11 pictures a second, busy 100% |
  | 1.46-lafvin.15 | 43 s (20 million) | speed 72%, 22 of 30 pictures a second, busy 89%; "pretty playable" |

  The second number in brackets on that line is the firmware's automatic frame skip, which this player does not use.
- Every four dots of the 640x480 picture become one, straight from the table's own page: see "The picture on the kit".
- The card allows four open files and a table opens its picture file four times over, so the player keeps one real
  file per bank and gives each of the table's handles its own position. The folder is listed once instead of at
  every open (358 times while Space Ranger loads).
- High scores and the table's own options are kept: the table stores them as Windows registry values
  ("Space Ranger_Regular_Score0"), the player keeps those in `retro-go/saves/upb/<TABLE>.EXE.txt`, one
  `name=value` a line, and writes the file within a second of the table changing one (it does so at game over).
  Checked on the PC: a file with a changed first place is read back by the table and saved again unchanged
  (`harness -S FILE`). Entering a name needs a keyboard, so scores go in under the table's default name.
- Not there yet: no save state (MENU says so and offers Sleep and Shut down without one).

Checked on the PC after these changes: Space Ranger, 3,800 frames, 4 MB in memory, run in pieces of 2 million
instructions: the same 680,305,333 instructions and the same hash over every picture as before, and the row reader
gave the same rows as the full picture. The firmware builds for the kit (`retro-core.bin` 1,643,088 bytes; the
player adds 46 KB of code and 38 KB of fixed memory). Kit figures are in the list above; what was done about them is below. Bench rows 82 to 84.

## Native drawing routines

All 40 tables carry the same engine, so its drawing routines can be swapped for native code once and serve every
table. `winpin.c` finds a routine by a hash of its code (the words the Windows loader adjusts are left out), puts a
jump at its start and runs its own version instead. Six are replaced: `_drawsprite`, `_erasesprite`,
`_erasespritedelta`, `_masksprite`, `_shadowsprite` (all `_PINGFX.TSM`) and `_DrawPanel800` (`_dotpanl.TSM`).
`harness -n` runs without them.

Checked on the PC: every table, 3,800 frames of the same scripted game, with and without the native routines:
the hash over every picture is the same for all 40 (Eval and World War stop at the same place either way). Work
per frame in play, average over the 38 tables that play: 161,000 x86 instructions without, 59,000 with (Space
Ranger 131,000 and 53,000; at most 115,000 in one frame). At 60 frames a second that is 3.5 million instructions a
second on average. What is left is the game itself: sound decoding (15%), ball physics and collisions (about 30%),
the draw list. Not measured on a kit.

One thing learned on the way: a table idles unless its sound is drawn off every frame, so `profile.c` now does that
and runs the sound threads too. The profile figures further up were taken before the native routines.

## Native game routines

The same way, fifteen more routines or parts of them, shared by all 40 tables, are native: sound decoding
(`adpcm_decode`), the wall lookup (`collisionmap`, `checkpoint`, `checklines`), `checkmovingparts`, the ball loops of
`computeframe`, the list of changed rectangles (`dq`: insert, sort, draw), `_blitquadtoscreen`, the score panel's
`_Unpack`, and three small library routines. The physics ones do the common case (no wall, no flipper near) and hand
a real hit to the original code, so the bounces are still the game's own. Their sums are single precision, in the
ESP32-S3's hardware: one addition or multiplication rounded at once gives the same bits as the original. The compiler
must not join the two into one step, hence `-ffp-contract=off`.

Checked on the PC, with 4 MB in memory: all 40 tables, two scripts of 3,800 and 5,000 frames, same pictures and same
sound with and without the native routines (Eval and World War stop while loading, as before). Work in play, average over the
38 tables that play: 23,000 x86 instructions a frame, against 156,000 with nothing native (116,000 at most in one frame). The routines share one
buffer and the settings table moved to PSRAM, so the firmware needs less internal RAM than before. **Not run on a
kit.**

## The refresh rate

A table measures the screen's refresh rate when it starts (`ProfileDisplay`) and moves everything by 56 / rate a
picture, always in 6 steps. Up to image .14 the stand-in for the screen's clock let a refresh pass on every look at
it, so the tables measured 26 Hz, moved 2.3 times too far a picture, and a fast ball could step over a trigger: Spider's
ball left the table that way and the program stopped with a bad address. Now refreshes come every 1/60 s of the game's
own time and the tables take 60 Hz. Speeds seen on a kit before this are not comparable with later ones.

## Pictures a second

The step a table takes is a number in its memory (`Frametime`), so the player can change it while the game runs
(`winpin_rate`). When the pictures of two seconds in a row take longer than 1/60 s each, it goes to 30 a second, with
twice the step cut into 12 parts instead of 6: the ball is checked at the same distances and the game keeps its speed. It
goes back to 60 after five seconds in which the work would fit. On the PC the 38 tables need 27,000 x86 instructions a
picture at 30 against 22,000 at 60, so about 40% less a second, and half the drawing.

At 30 Moscow ran out of its 16 MB of address space, which it nearly fills at 60 too, so a table now gets 20 MB.
38 tables then played ten minutes of game time each at 60 on the PC without a stop (with room to spare, to see what
they need): 15.8 MB for Moscow, 14.4 MB or less for the others.

## Loading

Of the 315 million instructions Space Ranger runs before it plays, 94% were in three shared routines: `lzssnextblock`
(unpacks the picture files, 52%), `readblock` (copies out of the unpacker's ring, 23%) and `palette::findcolour`
(nearest of 256 colours, 20%). They are native now, found by hash like the drawing routines and the same bytes in all
40 tables. The first two are replaced only in their inner loop; reading the file, its end and errors stay with the
game's own code. Space Ranger now loads in 25 million instructions.

## The interpreter's speed

A count of the PC build's instructions under cachegrind, with the ESP32-S3's cache sizes (32 KB and 64 KB), showed
why the kit was so slow: about 185 PC instructions for each x86 instruction in play, and hardly any cache misses. So
the time went into the interpreter itself, not into the kit's slow memory. `x86.c` now:

- reads the program through a pointer into its page instead of looking up every byte of it (the page stays in memory
  while the program runs in it; the few instructions that cross into the next page run from a copy);
- needs one look at one table for each memory access, with "in use" and "changed" kept as marks in that table;
- does the common 32-bit instructions in one small loop with a jump table, and hands the rest to `any()`;
- loads and stores 32 bits at any address in one step, which the ESP32-S3 does in hardware (ESP-IDF's `core-isa.h`,
  `XCHAL_UNALIGNED_LOAD_HW`).

That is about 65 PC instructions for each x86 instruction. The sound mixer lost its double precision arithmetic, which
the ESP32-S3 does in software, and now always takes the exact source sample (the old one was one off now and then).

Checked on the PC: 3 million random instruction sequences on random registers and memory, with and without a swap
file, gave the same registers, flags, floating point and memory as the old core; 800,000 instructions of Space Ranger
in step with Unicorn (QEMU) gave the same result as the old core; 100,000 random sequences run as the kit's own
machine code (Espressif's QEMU) gave the same registers, flags and memory as the PC. There a typical mix of moves,
additions, compares and pushes took 35 ESP32-S3 instructions for each x86 instruction, against 155 with the old core; all 40 tables, 3,800 frames with 4 MB in memory,
gave the same pictures and the same number of instructions. **Not measured on a kit yet**: the estimate is a load of
about a minute and play at about half speed, before the native game routines above.

## The picture on the kit

Image .15 spent over half of its work in play on pictures. A table copies the visible part of its page (640 x 408 dots)
to the screen for every picture, and the player then read the whole screen again to halve it. Now (`winpin_target`):

- the table's copy to the screen is not made. At that moment the player halves the rows straight from the table's page
  into the kit's picture. If something needs the screen itself, the copy is made then (no table did in these runs);
- only rows on 4 KB pages written since that buffer's last picture are drawn, unless the table scrolled. The pager
  already sees the first write to a page, so noting it costs next to nothing;
- the four colours are added in one 32-bit word (ten bits for each of red, green and blue), one look-up a dot;
- the driver's sound buffer held 720 samples and one is always playing, but at 30 pictures a second each brings 735.
  So every picture waited about 5 ms for sound to play, late or not. The app now tells the driver its largest piece
  (`rg_audio_set_largest_submit`) and gets six buffers instead of four, 1.4 KB more; other apps keep four.

Counted on the PC with the kit's cache sizes, Space Ranger in play at 30: 4.0 instead of 6.1 million instructions a
picture and 18,000 instead of 39,000 cache misses. By those counts and .15's figure of 40 ms, a
picture should take about 25 ms, inside the 33 ms there are. On the kit it took more, see the next section. The log now has a line every ten seconds with the work a
picture took and the wait for the sound.

Checked on the PC, 2,600 pictures each at 30, 4 MB in memory: on all 40 tables every picture is the same as one worked
out from the whole screen (`harness -d`), but for the very first, where the colours change after the copy; the sound
is the same. Eval and World War stop while loading, as before.

## Fewer trips to the card

First figures with that picture code, image .16, Space Ranger, 2026-12-29: loaded in 42.5 s, speed 100 at 30 pictures a
second, busy 93, "plays good". The log's ten-second stretches give 20 to 40 ms of work a picture on average, but single
pictures of 52 to 485 ms, and two stretches with only 24 and 26 pictures a second. The likely cause is the card: a page
costs about 4 ms to read and 8 ms to write, and the load alone moved 1,821 in and 1,924 out, about 23 s by those costs.

Only 4 MB of the table was kept in memory while the kit had about 8 MB free when the app started. Now all but 2 MB of
the free memory is used, which should come to about 5.7 MB. The 2 MB are for saving a screenshot from the menu: its PNG
encoder took up to 1.25 MB on the PC, on top of a 230 KB copy of the picture and the menu's own 150 KB. The PC, 3,000 pictures each at 30, all 40 tables, pages per
table on average:

| Kept | Loading: read / written | About 60 s of play: read / written |
|---|---|---|
| 4 MB | 2,853 / 2,665 | 718 / 176 |
| 5.7 MB | 2,243 / 2,326 | 133 / 39 |
| 6.7 MB, not used | 1,742 / 2,039 | 104 / 41 |

Space Ranger goes from 2,112 / 2,052 to 858 / 1,631 while loading and from 145 / 95 to 44 / 44 in play. Pictures and
sound are the same at all sizes on every table. By the card's bench speed Space Ranger should load about 8 s sooner.
**Not run on a kit yet.** Bat, Spaceship, Satelite and Moscow still have moments with 20 to 52 pages for one picture.

## All 40 tables

All 40 load and play on the PC since 2026-12-31 (3,000 pictures each at 30 a second, two scripts), with the same
pictures and sound as with everything in memory. **On a kit only Space Ranger has been timed.** What changed:

- **Eval and World War run in 800x600.** Exchanging their `_G640` and `_G800` files does not help, both hold pictures for
  800x600. Five dots become two, weighted 3-3-2 each way. The gaps between the dots of the wide score panel, which only made
  it dim at this size, are filled. World War uses 22.9 MB and gets 24 MB of address space.
- **1.3 MB more of a table stays in memory.** That is the room a screenshot needs; the table gives it back while one is
  saved.
- **A pool of packed pages.** 2 MB of the 7 MB hold pages that left the open ones, packed where they shrink by a quarter or
  more, before they go to the card.
- **Shorter trips to the card.** ESP-IDF 5.3.2 shows three brakes: `fread` fetches 128 bytes at a time, transfers to PSRAM are
  split into single 512-byte blocks (`sdmmc_cmd.c`), and a file open for writing has no map of its clusters, so each step back
  walks the allocation table (`vfs_fat.c`). The working file now goes through FATFS itself, a page at a time by way of
  internal memory, with such a map; the table's own files are read in whole 4 KB blocks.
- **Three more native routines**, the same in all 40 tables: `_tintsprite`, `lightbank::update`, `thread::updateall`. A
  picture takes 21,400 x86 instructions on average, 27,100 before.

- **Two slips of the game are caught.** Golf's first scoop asks for a ball shadow its file does not hold, and Projectz's match
  sound is deleted while the mixer still points at it (the match code is in every table). Both read stray memory and stopped
  the table after 3 and 6 minutes of a scripted game. A missing shadow now becomes the first one, and a voice without a sound
  buffer is not decoded. After that all 40 tables played ten minutes each, with two different scripts.

Pages moved for all 40 tables together, 7 MB in both, second script:

| | Loading: read / written | Play: read / written | Pictures with more than 4 reads |
|---|---|---|---|
| Without the pool | 65,068 / 76,422 | 9,343 / 2,738 | 567 |
| 2 MB of it a pool | 46,359 / 54,623 | 3,871 / 1,618 | 199 |

By how often they still wait for the card in play (pictures out of 3,000 with more than 4 reads): World War 83, Moscow 63,
Spaceship 45; the other 37 together 8. Those three are the ones to expect short stalls from.

## The score panel

The panel is 200 dots wide and the engine has six sizes of it, 300 to 1,000 wide. The tables start with 800, which is
right for their default 800x600 mode but ran over both ends of a 640-wide screen: the right end of the score came out at
the left. The engine's own key for the next panel skips sizes wider than the screen, but the size at the start is not
checked. The player now sets the table's option "Large dotpanel" to the 600-wide one, in the middle, on every table.
`_DrawPanel600` is native too, with the same pictures as the original on all 40.

## Screen

The table picture is 640 pixels wide in the smallest mode and the game shows a 640x480 window of it that follows the
ball, with the score panel at the bottom. Halved, that is exactly the kit's 320x240.

## Sources

Listed in [`tools/winpin/README.md`](../../tools/winpin/README.md).
