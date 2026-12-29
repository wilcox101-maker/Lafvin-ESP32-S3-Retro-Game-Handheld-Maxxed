# Arcade games

The **Arcade** tab plays a few classic arcade boards. It is part of the `retro-core` app, so it needs no partition of
its own.

> **Status: built and checked on a PC against MAME with made-up test files. On the kit, Pac-Man plays (the owner,
> 2026-12-29).** The eight other games on the Pac-Man board (Pac-Man Plus to Van-Van Car below) and the eight on
> the Scramble board have started and taken a coin on a PC from the owner's own sets, and have not run on the kit.
> The same goes for Galaxian, Moon Cresta and Jump Bug.
> Bench rows 37 to 42, 51 to 54 and 60
> on in [`bench-sheet.md`](bench-sheet.md) list what is still to try.

## Games

Put each set in the card's `roms/arc` folder as a zip with its MAME name. Files inside are found by checksum first and
by name second, so sets with renamed files work, and so do the old "merged" zips with a folder per clone. A clone
looks in its parent's zip for files it lacks.

| Zip | Game | Needs | Board code |
|---|---|---|---|
| `pacman.zip` | Pac-Man (Midway) | | `m_pacman.c` |
| `puckman.zip` | Puck Man (Namco) | | |
| `mspacman.zip` | Ms. Pac-Man (a black screen in builds up to .15) | `pacman.zip` unless its files are in the same zip | |
| `mspacmab.zip` | Ms. Pac-Man (bootleg) | | |
| `pacplus.zip` | Pac-Man Plus | | |
| `crush.zip` | Crush Roller (set 1) | | |
| `eyes.zip` | Eyes (US, set 1) | | |
| `mrtnt.zip` | Mr. TNT | | |
| `lizwiz.zip` | Lizard Wizard | | |
| `ponpoko.zip` | Ponpoko (wide picture: its monitor was not turned) | | |
| `dremshpr.zip` | Dream Shopper | | |
| `vanvan.zip` | Van-Van Car | | |
| `pengo.zip` | Pengo (Sega, the set MAME calls not encrypted, rev A) | | |
| `pengoj.zip` | Pengo (Japan, not encrypted) | `pengo.zip` for the files they share | |
| `jrpacman.zip` | Jr. Pac-Man (Bally Midway) | | |
| `jrpacmanf.zip` | Jr. Pac-Man (speed-up) | `jrpacman.zip` for the files they share | |
| `galaga.zip` | Galaga (Namco rev. B) | | `m_galaga.c` |
| `galagao.zip`, `galagamw.zip` | Galaga (Namco older, Midway) | | |
| `digdug.zip` | Dig Dug (rev 2) | | |
| `digdug1.zip`, `digdugat.zip` | Dig Dug (rev 1, Atari) | | |
| `xevious.zip` | Xevious (Namco) | | |
| `frogger.zip` | Frogger (Konami) | | `m_frogger.c` |
| `froggers1.zip`, `froggers2.zip` | Frogger (Sega, sets 1 and 2) | | |
| `scramble.zip` | Scramble (Konami) | | `m_scramble.c` |
| `theend.zip` | The End (Konami) | | |
| `scobra.zip` | Super Cobra (Konami) | | |
| `armorcar.zip` | Armored Car (set 1) | | |
| `moonwar.zip` | Moon War | | |
| `rescue.zip` | Rescue (Stern) | | |
| `minefld.zip` | Minefield (Stern) | | |
| `superbon.zip` | Agent Super Bond (encrypted set) | colours are a stand-in, see below | |
| `tazmania.zip` | Tazz-Mania (set 1) | | |
| `losttomb.zip` | Lost Tomb (easy) | | |
| `anteater.zip` | Anteater | | |
| `turtles.zip` | Turtles | | |
| `amidar.zip` | Amidar (Konami) | | |
| `galaxian.zip` | Galaxian (Namco set 1) | | |
| `mooncrst.zip` | Moon Cresta (Nichibutsu) | | |
| `jumpbug.zip` | Jump Bug | | |
| `1942.zip` | 1942 (Capcom, revision B) | | `m_1942.c` |
| `1942a.zip`, `1942b.zip` | 1942 (revision A, first version) | `1942.zip` for the files they share | |
| `pbaction.zip` | Pinball Action (Tehkan, set 1) | | `m_pbaction.c` |
| `bombjack.zip` | Bomb Jack | | `m_bombjack.c` |
| `bombjack2.zip` | Bomb Jack (earlier) | `bombjack.zip` for the files they share | |
| `timeplt.zip` | Time Pilot (Konami) | | `m_timeplt.c` |
| `timepltc.zip`, `timeplta.zip` | Time Pilot (Centuri, Atari) | `timeplt.zip` for the files they share | |
| `pooyan.zip` | Pooyan (Konami) | | |
| `pooyans.zip`, `pootan.zip` | Pooyan (Stern), Pootan | `pooyan.zip` for the files they share | |
| `mrdo.zip` | Mr. Do! (Universal) | | `m_mrdo.c` |
| `mrdot.zip` | Mr. Do! (Taito) | `mrdo.zip` for the files they share | |
| `ladybug.zip` | Lady Bug (Universal) | | `m_ladybug.c` |
| `dkong.zip` | Donkey Kong (US set 1) | | `m_dkong.c` |
| `dkongo.zip`, `dkongj.zip` | Donkey Kong (US set 2, Japan set 1) | `dkong.zip` for the files they share | |
| `dkongjr.zip` | Donkey Kong Junior (US set F-2) | | |
| `rallyx.zip` | Rally-X | | `m_rallyx.c` |
| `nrallyx.zip` | New Rally-X | | |
| `jungler.zip` | Jungler (Konami) | | |
| `locomotn.zip` | Loco-Motion (Konami, Centuri licence) | | |
| `tactcian.zip` | Tactician (Konami, Sega licence, set 1) | | |
| `commsega.zip` | Commando (Sega; not Capcom's game of that name) | | |
| `invaders.zip` | Space Invaders (Midway) | | `m_invaders.c` |
| `phoenix.zip` | Phoenix (Amstar) | | `m_phoenix.c` |
| `higemaru.zip` | Pirate Ship Higemaru (Capcom) | | `m_higemaru.c` |
| `vulgus.zip` | Vulgus (Capcom) | | `m_vulgus.c` |
| `ckong.zip` | Crazy Kong (Kyoei / Falcon) | | `m_cclimber.c` |
| `exedexes.zip` | Exed Exes (Capcom) | | `m_exedexes.c` |
| `savgbees.zip` | Savage Bees (Capcom, Memetron licence) | `exedexes.zip` for the files they share | |

Game files are not included and never will be. Use dumps of boards you own.

Test screens from a PC, running this firmware's arcade code with the owner's own sets.

Pac-Man board: Crush Roller, Eyes, Mr. TNT, Lizard Wizard; Pac-Man Plus, Ponpoko, Dream Shopper, Van-Van Car.

![Eight games on the Pac-Man board](images/arcade-pacman-board.png)

Scramble board: Scramble, The End, Super Cobra, Armored Car, Moon War, Rescue, Minefield, Agent Super Bond, Tazz-Mania; Lost Tomb, Anteater, Turtles, Amidar.

![Eight games on the Scramble board](images/arcade-scramble-board.png)

Galaxian, Moon Cresta, Jump Bug.

![Galaxian, Moon Cresta and Jump Bug](images/arcade-galaxian-boards.png)

## Controls

| Kit | Game |
|---|---|
| D-pad | Stick |
| A | Fire (pump in Dig Dug, jump in Donkey Kong, Ponpoko and Bomb Jack, smoke screen in Rally-X, shoot in Eyes, Mr. TNT, Lizard Wizard and Van-Van Car) |
| B | Second button (the loop in 1942, the bomb in Xevious) |
| SELECT | Insert a coin |
| START | One-player start |
| MENU | Save, load, reset, quit |
| OPTION | Screen, and the board's switches (lives, difficulty) |

**Scramble** and **Super Cobra**: A fires, B drops bombs. **Armored Car**: the D-pad drives, A fires. **Moon War**
had a knob and four buttons: left and right turn the ship, A fires, B is thrust, up is the shield, down is hyperflip.
**Rescue** and **Minefield** had two sticks, like Lost Tomb: the D-pad flies or drives, and while B is held the D-pad
fires in that direction instead; A drops the bomb. **Agent Super Bond**: A fires, B is "hold".
**Lost Tomb** had two sticks: the D-pad walks, and while
B is held the D-pad shoots in that direction instead; A is the whip. On these Konami boards, do not hold START while
the game starts up: the board's self-test takes that as a fault and stops at the grid picture.
**Galaxian** and **Moon Cresta**: left, right and A to fire. **Jump Bug**: left and right set the speed, A jumps,
up and down move the car while it is in the air.

**Pinball Action** has four buttons and no stick: D-pad left and A are the two flippers (MAME's buttons 1 and 2),
B and D-pad up are its buttons 3 and 4. One of those two serves the ball and the other shakes the table; the board's
connector list names both but not which is which, so bench row 53 finds out. Only set 1 runs: the other Pinball
Action sets have an encrypted program.

**Jr. Pac-Man**: the stick only; the maze is two screens wide and moves along with him.

**Pengo**: the stick walks, A pushes or breaks the ice block in front. Only `pengo` and `pengoj` run: the other Pengo
sets (`pengoa`, `pengob`, `pengoc`, `pengoja`, `pengojb` and the copies of them) need Sega's encrypted CPU module.

**Jungler**: the stick steers, A shoots. **Loco-Motion**: the stick slides the track piece next to the gap, A is
its one button. **Tactician**: left and right, A fires, B is the second button. **Commando (Sega)**: the stick
walks, A and B are its two buttons.

**Pirate Ship Higemaru**: the stick walks, A picks up a barrel and throws it.

**Vulgus**: the stick flies, A fires, B fires one of the big missiles picked up on the way.

**Crazy Kong**: the stick walks and climbs, A jumps.

**Exed Exes** and **Savage Bees**: the stick flies, A fires, B is the crusher that clears the enemy's shots.

**Phoenix**: left, right, A fires, B is the shield. Only the Amstar set `phoenix` is listed; the copies and later
versions are not checked.

**Space Invaders**: left, right and A to fire. Its black and white picture is shown through the coloured film the
cabinet had on the glass (green for the bases and the bottom line, red for the saucer's row); the *Colour film*
switch takes it off. The game's seven sounds come from circuits, not a sound chip, and are worked out part by
part: no sample files are needed.

A game reads its switches when it starts: after changing one, use MENU > Reset.

**Screen.** These monitors stood on their side: 224 x 288 (Frogger, 1942, Vulgus, Exed Exes, Crazy Kong, Pinball Action, Bomb Jack, Time Pilot, Pooyan and Donkey Kong: 224 x 256; Space Invaders: 224 x 260; Mr. Do! and Lady Bug: 192 x 240). *Upright* (the default) fits that into the kit's 320 x 240
screen, which shrinks it to about 187 x 240 and drops one line in six. *Sideways* shows all 288 x 224 pixels one for
one; turn the kit a quarter turn clockwise (counter-clockwise for 1942, Vulgus, Exed Exes, Crazy Kong and Donkey Kong, whose monitors lay the other way) and the D-pad
turns with the picture. Menus stay the normal way up. Ponpoko, Rally-X and New Rally-X had their monitors the
normal way round: their 288 x 224 picture is shown as it is (Pirate Ship Higemaru: 256 x 224, the same way). Jungler and Tactician are 224 x 288 upright, Loco-Motion
and Commando (Sega) 224 x 256.

## Known gaps

- **Internal RAM for fast code is used up.** retro-core keeps its busiest routines in the ESP32-S3's internal RAM,
  and with Vulgus the linker ran out of it ("DRAM segment data does not fit", 2,848 bytes over). The CPU cores,
  sound chips and drawing routines stay there, and so do the first seven boards as they were measured on a kit.
  The boards added later (Scramble and Galaxian families, Rally-X and Jungler families, Bomb Jack, Time Pilot,
  Pooyan, Mr. Do!, Lady Bug, Space Invaders, Higemaru, Vulgus) now run their own frame and picture loops from
  flash, which frees 11.4 KB and leaves 10.4 KB spare. Two later boards were measured on a kit, both with the build
  just before this change: Time Pilot at full speed but 99% busy, Xevious at full speed and 72% busy. With
  the faster sound chip and character drawing Time Pilot is down to 73% busy. In build .16 Rescue
  (65% busy), Minefield (70%), Agent Super Bond (61%) and Phoenix (74%) run at full speed.
- **Xevious ran out of time in busy places**: in build .16 it went from 83 to 99% busy and then drew every second
  picture. The drawing code now remembers which characters and sprites are empty and passes over them. On a PC that is
  28% less work in Xevious, 47% in Moon Cresta, 39% in Minefield, 38% in Phoenix and 7 to 34% in nine others; every
  picture stays the same. Not measured on a kit yet.
- **Space Invaders runs its Intel 8080 program on the Z80 core.** The two processors differ in the parity flag after
  arithmetic, in decimal adjust after a subtraction, and in the opcodes the Z80 gave new meanings. A walk through
  every instruction the program can reach (1,627 of them) found none of those, and after a played game the
  machine's memory is the same as in MAME, which has a real 8080. Other games for this board are not covered by
  that check, which is why only `invaders` is listed. Its fleet's four notes are much louder than its other
  sounds, as in MAME.
- **Phoenix runs its Intel 8085A program on the Z80 core**, on the same grounds as Space Invaders. The owner's set was
  played for 147 seconds by a list of button presses, here and in MAME (which has a real 8085): the board's memory,
  stack included, and the sound commands were the same after each of 8,958 pictures. Stages that run did not reach are
  not covered. Its first tune, an alarm the game may never play, is MAME's stand-in, as nobody has noted down the
  real chip's; the noise's filter is MAME's guess too. The picture for a cocktail table (turned for player two) is
  left out.
- **Mr. Do! (Universal's own version) has a protection chip that nobody has worked out.** As in MAME, the
  program is handed the answers it checks for; MAME's notes say the game goes wrong after the EXTRA reward without
  that. The Taito version's chip is known and is followed exactly. Not played that far here.
- **Galaga and Xevious have no explosion noise.** It comes from a Namco 54xx chip whose program is not described
  anywhere public beyond its command list. Tunes and the shot sounds are there.
- **Bomb Jack checks its memory at power-on**, as the machine does: a test page, then a grid, for some 20 seconds
  before the title. Its sound has no output filters (MAME leaves them out too).
- **Jungler, Loco-Motion, Tactician and Commando (Sega) use Time Pilot's sound board**, so the next line holds for
  them too. MAME marks Commando (Sega)'s sound as imperfect: its music stops the first time a soldier is hit.
- **Time Pilot's and Pooyan's sound has no output filters** (the capacitors its sound program switches in and out), so some
  notes are brighter than on the machine. Tunes and their speed match MAME's.
- **Xevious's score chip** (Namco 50xx, which also answers the game's check at start) is written from the table of
  points in MAME 0.106's notes. The owner's set starts and scores with it on a PC; point values those notes mark as
  guesses count as nothing, so a score could come out low if the game uses one of them.
- **Dig Dug high scores** are kept in a save state only, not across power-off.
- The coin and control chips of the Galaga board (Namco 51xx and 53xx) are written from what MAME's notes say they
  answer, not from the chips' own programs. MAME could not be used to check them with test files.
- **Rally-X and New Rally-X have no crash sound.** The board makes it with a circuit of its own that MAME does not
  describe (it plays a recording there). Music and the other sounds are there. The radar blips are brighter than
  in MAME, which dims them as a side effect of how it draws a blip that lies on a car; here a blip has the colour
  the palette PROM gives it, as MAME's notes on the board say it should.
- **Donkey Kong Junior's sounds follow MAME's circuit part by part** (walk, jump, climb and fall each come from
  74LS624 oscillators): on a PC each one has MAME's pitch and level over its whole length. Not heard on a kit yet.
- **Donkey Kong's walk, jump and stomp sounds are approximate.** The board makes them with transistor circuits, not
  a sound chip. Here each is a small model built from the board's part values (the same oscillators, pitch sweep and
  fade), not a full circuit simulation, and nothing has compared them with a real board or with MAME. The tunes come
  from the board's own sound processor and are exact.
- **Scramble's protection chip** (also in The End) is MAME's working model of it, not the chip's known logic.
- **The Scramble board's sound has no tone filters** either, and its level is set to match MAME's.
- **Agent Super Bond's colours are not the cabinet's**: its colour PROM was never read out, and MAME borrows Super
  Cobra's and marks the game's colours wrong. The same stand-in is used here.
- **AY-3-8910 volume steps** follow MAME's tables (measured pin voltages, not the data sheet's even 3 dB steps),
  with one curve for a plain load, one for 1942's 10k load and one for the Scramble and Frogger sound board. On a
  PC the test tone at volumes 4, 8, 12 and 15 keeps the same ratio to MAME's on every board with this chip
  (`ARC_AY_VOLUME=8 compare.py`). The boards of 1942 and Bomb Jack come out 1.7 times as loud as MAME's, Frogger's 0.7
  and Pinball Action's 0.9; the levels in the next line even that out. Quiet notes are louder than before this change; not heard on a kit yet.
- **Every game comes out about equally loud**, which the real machines and MAME do not: at MAME's levels the games here
  lie 17 dB apart (Minefield the quietest, Xevious the loudest). As ReplayGain does for music, each game has one fixed
  gain (`level.c`) towards -19 LUFS, measured as EBU R 128 lays down over 2.5 minutes of random play. On a PC, 52 of 53
  real sets then come within 2.5 dB of that. Time Pilot stays 4 dB quieter: its explosions already reach full scale.
  Clones take their parent's gain; games without a real set to measure stay at MAME's level. Not heard on a kit yet.
  To measure your own sets: `tools/tests/arcade/loudness.py [--check] ZIPDIR` (needs ffmpeg).
- **Galaxian's and Moon Cresta's sound is a model of a circuit**, not of a chip: timers, a counter chain, noise and
  a filter. Each stage is worked out the way MAME does it from the board's part values. Held on, the note, the
  hum, the shot and the hit each come out as they do in MAME (pitch and level; the noise itself is this code's own
  sequence). How they fade and how a real game strings them together has been compared with nothing. MAME's own
  notes say its hit sound is quieter than recordings of the board; that holds here too.
- **Jump Bug's sky stays black.** MAME marks this game's sound as imperfect and gives it no blue background
  switch; this code follows it.
- **Frogger's sound has no tone filter.** The board switches capacitors across the sound chip's outputs to soften
  some notes; here every note has the chip's plain square edge. 1942's fixed output filter is left out as well.
- **Ponpoko** is the one game here whose monitor lay flat, so its picture is wide and OPTION has no Screen entry.
- **Old save states of the Pac-Man games no longer load** after this change (the state grew with the new boards'
  memory and sound chips); the game starts from power-on instead.
- Speed on the kit is not measured. Galaga and Dig Dug run three Z80s; on a PC the three take about three times
  Pac-Man's time per frame.

## Fast memory

All of retro-core's emulators are linked into one app, so each one's static data takes internal RAM although only one
runs at a time. When an arcade game starts, it lends the other emulators' data (78 KB when this was written, in one piece) to the heap
(`retro-core/main/borrow.c`). The drawing buffer goes there first; on a flat monitor (Rally-X, Higemaru, Ponpoko),
which needs no turning, one of the two screen buffers does. What does not fit goes to the PSRAM, as before. The log
says where each buffer, program and board state landed. Leaving a game restarts the kit, and start-up code clears
that data for the next emulator. The link stops with a message if the data is ever split or gets too small.

Checked in Espressif's QEMU with made-up sets (Time Pilot, Xevious, Rally-X). On a kit Time Pilot went from 73% to 58%
busy (bench row 111).

## Pictures left out

The arcade leaves out a picture only when the game is so far behind that the sound could run dry
(`retro-core/main/arcade_pace.h`, test in `tools/tests/test_arcade_pace.c`), and draws all of them again as soon as
there is time. The second number in the menu's top line, as in "(61 0)", is pictures left out for each one drawn in the last
second, rounded: at 0 a few may still be missing. The debug log has the exact count after "S:".

## How it was checked

`tools/tests/arcade` (needs gcc, Python 3 and MAME; tried with MAME 0.264):

- `test_z80.c`: the Z80 passes ZEXALL (every documented and undocumented flag), and agrees with another Z80 core,
  superzazu/z80, on registers, flags, memory and cycle counts over 2.7 million random instructions.
- `test_ay.c`: the AY-3-8910 mixer skips from one change of the output to the next; it gives the same samples and
  leaves the same counters as a plain one that steps the chip tick by tick, over 1.2 million blocks with random
  registers. On the PC the skipping takes Time Pilot from 5.4 to 3.4 billion processor instructions for 2,400 frames,
  and drawing whole characters eight pixels at a time takes it to 2.4 billion.
- `compare.py`: for every set, writes a made-up set (random graphics and colours, plus a small test program written
  for the purpose), runs it in this code and in MAME, and compares the picture pixel for pixel, normal and flipped,
  on its side and upright, along with the tone the sound chip plays and the effect of a save state. All sets give the
  same picture. That covers memory maps, interrupts and their timing, the three-CPU hand-over, tiles, sprites,
  colours, the Galaga star field, Ms. Pac-Man's unscrambling, Frogger's and 1942's sound CPU taking a command from the
  main CPU, 1942's interrupt lines, ROM banks and line-by-line sprite rules, and Pinball Action's timer chip (a
  command pulse and a running timer both interrupt its sound CPU), and Donkey Kong's sprite copy chip, 16-sprites-
  a-line rule, colour circuit and sound processor (an 8035: its timer, interrupt, test pins and the tune ROM pages
  all set the pitch of the test tone, which matches), and for the Pac-Man board's relatives: Crush Roller's
  protection chip, the crossed data lines of Eyes and Mr. TNT, Pac-Man Plus's scrambled program, Ponpoko's graphics
  order and unturned monitor, and the Sanritsu boards' extra memory, NMI and sound chips (AY-3-8910, two SN76496).
  For the Scramble board: its three memory layouts, both 8255s, the protection chip's answers, the blinking and the
  drifting stars, the blue and coloured backgrounds, shots, Anteater's and Lost Tomb's graphics order, and the sound
  board with two AY-3-8910. For Galaxian, Moon Cresta and Jump Bug: their memory layouts and switches, the
  drifting stars, Moon Cresta's scrambled program and both games' banked graphics, Jump Bug's protection answers
  and sound chip, and the note voice of the sound circuit. The hum, shot and hit were each compared with MAME's
  sound by hand (held on: same pitch and level), and are not part of the automatic run.
  For Space Invaders: the picture memory, both interrupts a picture, the shift register chip, the inputs, and
  the extra-base tone. Each of the seven sounds (saucer, saucer hit, shot, invader hit, explosion, extra base, the
  fleet's four notes) was also set off alone by a small test program and compared with MAME's recording in steps
  of a twentieth of a second: same level and pitch throughout, by hand and not part of the automatic run.
  For Phoenix: both players' pages of picture memory, the scrolled background, both halves of the palette and its
  stretched brightness, the inputs, the blank bit the program waits for, and the first effect's tone and level.
  Every sound command was also set off by a small test program and compared with MAME's recording by hand: levels
  within 3% once steady for the two effects, pitch about 1% high at the top (MAME's timer model rounds there), noise
  and tunes alike. The owner's set shows MAME's own title picture, pixel for pixel.
  For Konami's four games on the Rally-X video board: the memory map with the picture interrupt on NMI, the
  switches and sticks spread over four ports, both character and sprite numbering schemes, the blips, the stars,
  the narrower picture of two of them, flipped and not, and the sound board's tone and level.
  For Pirate Ship Higemaru: the memory map, the interrupts its PROM times, characters, sprites that come back
  in at the left edge, colours, and the sound chips' tone and level.
  For Vulgus: the memory map, the background scrolled both ways with its four colour banks, tall sprites, the
  see-through character colour, flipped and not, and the sound CPU taking a command and playing it at MAME's level.
  For Jr. Pac-Man: the program un-garbled as MAME does it, the long maze at any scroll position with its column
  colours, both sets of characters and sprites, the maze over and under the sprites, flipped and not; and the
  owner's set shows MAME's title picture, colours included.
  For Rescue and Minefield: MAME's older Scramble driver is the reference (its colour weights, stars on the upper
  half only, square shots, shaded background that does not turn with the picture, plain sound chips); Rescue is the
  same pixel for pixel, Minefield within 2 of 255 a colour because two columns share a shade here. The blue gun's
  weights follow MAME 0.283, which differs from the 0.264 used for the run, so the made-up colours keep blue off.
  For Agent Super Bond: the program un-garbled as MAME does it. The owner's three sets show MAME's own title pictures.
  For Armored Car and Moon War: the same checks as Super Cobra with their own switches and buttons. Moon War's knob
  is left alone in that run (MAME cannot be made to turn it the same way); it was tried by hand with the owner's set.
  For Crazy Kong: characters with their flips, banks and scrolled columns, the eight sprites, the big sprite at
  any place, flipped either way, over and under the sprites, the picture turned over on each axis, the sound chip's
  tone and the voice ROM played at MAME's pitch and level; and the owner's set shows MAME's own picture at 12 s.
  For Exed Exes: both backgrounds read from their map ROM and scrolled, 128 sprites over one another and behind
  the front background, the characters on and off, and each of the three sound chips at MAME's pitch and level.
  It does not cover what only a real game does.
- A real set can be run on the PC with `run_board SET ZIPFOLDER OUT FRAMES` and `ARC_PRESS` for a coin and a start;
  the sixteen games on the Pac-Man and Scramble boards, and Galaxian, Moon Cresta and Jump Bug, were started that
  way from the owner's sets and looked at,
  not compared with MAME.

## Licence and sources

The code is this project's own, GPL-2.0 like the rest. What each board does (memory maps, graphics layouts, timing,
file lists) was read from MAME's drivers, which are BSD-3-Clause: see
[`retro-core/components/arcade/README.md`](../../retro-core/components/arcade/README.md) for the list. Galagino, the
ESP32 arcade project, was looked at for how it solved the same problem but none of its code is here: it is GPL-3.0,
which does not mix with GPL-2.0-only code.
