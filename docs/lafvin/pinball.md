# Space Cadet pinball

The **Pinball** tab plays 3D Pinball: Space Cadet, the table that came with Windows. It is part of the `retro-core`
app, so it needs no partition of its own. It is built for the ESP32-S3 only (it needs the 8 MB of PSRAM).

> **Status: runs on the kit.** First run on the owner's kit (2026-12-29, screen at 80 MHz): the table shows, the
> controls and sound effects work, speed 100% at 60 frames a second with the processor 62% busy. That was before
> music was added; music has only run on a PC so far. Bench rows 55 to 59 in [`bench-sheet.md`](bench-sheet.md).

![The Space Cadet table at the kit's 320x240, from the PC test](images/pinball-space-cadet.png)

The Full Tilt! version of the table, also from the PC test:

![The Full Tilt! version of the Space Cadet table](images/pinball-full-tilt.png)

## What you need

The game's own data files. They are Microsoft's and are **not** in this repository; copy them from a Windows
install you own (Windows XP and others keep them in `Program Files\Windows NT\Pinball`, or
`Program Files (x86)\Microsoft Games\Pinball`).

Copy the whole folder's files into the card's `roms/pin` folder:

| File | Used for |
|---|---|
| `PINBALL.DAT` | The table: pictures, shapes, rules. Pick this one in the Pinball tab. |
| `pinball.exe` | The font of the message boxes is read out of it. Nothing in it is run. Without it the game uses the font in `PINBALL2.MID` (yes, that file is a font) |
| `SOUND*.WAV` | Sound effects. The game plays silently without them |
| `PINBALL.MID` | Music, played by a small synthesizer in the firmware (see below) |

## Buttons

| Button | Does |
|---|---|
| D-pad left | Left flipper |
| A | Right flipper |
| B or D-pad down | Plunger: hold to pull, let go to launch |
| D-pad up | Bump the table from below |
| SELECT | Bump the table from the left |
| D-pad right | Bump the table from the right |
| START | Pause and carry on; after the last ball, a new game |
| MENU | The firmware's menu (Reset starts a new game); its top line shows the speed |
| OPTION | Options: Music on or off, High scores |

Too many bumps tilt the table, as on the real thing.

## How it fits

- The engine is the open-source decompilation of the game by Andrey Muzychenko (MIT licence), taken by way of its
  Nintendo DS port, which had already removed the PC-only parts. Credits and the list of changes:
  [`retro-core/components/pinball/README.md`](../../retro-core/components/pinball/README.md).
- The game draws a 600x416 picture. The kit's screen is 320x240, so each frame is made smaller to 320x221 by blending
  neighbouring pixels. The DS port's other way, halving every picture when it loads, was tried on the PC and read
  worse (and the DS port's notes say some table lights draw wrong that way).
- Pictures stay as 8-bit palette indexes instead of the engine's 32-bit colour. On the PC the game then holds about
  4 MB, which fits the kit's 8 MB. The pictures were compared with the 32-bit build on 25 frames of a test run: the
  same, pixel for pixel.
- The game leaves the screen round the table black, which made the table look as if it floated. When a table loads, the
  firmware draws a cabinet there (side rails, a front edge, a shadow, a dim floor) in brown wood. It is
  worked out from the table's outline, so it fits every table, and it uses none of the game's art. It is drawn once
  and costs 250 KB of the 8 MB, and no time during play.
- Sound effects are mixed in the firmware at 22050 Hz, up to 8 at once.
- Music: the game's tune is a MIDI file, which is a list of notes and needs instruments to play it. The firmware has a
  small synthesizer of its own for the file's four parts (synth bass, muted guitar, vibraphone, drums), so no sound
  bank has to be found or copied. It is the same tune played by simpler instruments than a PC's. The instruments were
  softened after the first hearing on a kit ("a little plinky"): fade times and brightness now follow single notes
  played by a General MIDI sound bank on a PC. OPTION > Music
  turns it off.

## High scores

The five best scores are kept on the card with the kit's other settings, one list for each table file, and survive
power-off. A score that earns a place goes in when its game ends; the kit has no keyboard, so no name is asked for.
OPTION > High scores shows the list.

## Save and load

MENU > Save keeps the game exactly as it stands: balls in flight, lights, timers, quests, score and the message on
show. Load, or Save & Sleep, brings it back to the same frame. Only the tune starts from its beginning. A save takes
40 to 55 KB on the card. Dragon's Keep, Skulduggery and both editions of Space Cadet use the same code
(`saved_state.cpp`). Tried on a PC with all of them, and with Dragon's Keep on the kit (2026-12-30).

A save belongs to its table, and to firmware whose table parts hold the same fields. A save that does not fit, or a
damaged one, is refused with a message and the running game goes on.

## Not there yet

- Full Tilt! Pinball's other two tables, Dragon's Keep and Skulduggery, run on the kit; what was and wasn't tested is under
  "Full Tilt!'s other two tables" below.
- One player only (the game's two to four player mode has no menu here).

## The Full Tilt! Pinball version of the table

Full Tilt! Pinball (1995) holds the first version of Space Cadet. If you own it, copy `CADET.DAT` and the `SOUND`
folder from its `CADET` folder into a folder of their own on the card, for example `roms/pin/fulltilt`, and pick
`CADET.DAT` in the Pinball tab. The table file holds its pictures in three sizes; the kit loads only the smallest,
which is what lets it fit (about 4.3 MB on a PC against 9.4 MB for all three). The music is that game's own
(`SOUND/TABA1.MID`), and its second tune (`TABA2.MID`) takes over while a mission is on, as on a PC.

This version also plays by its own rules, taken from current SpaceCadetPinball (its `FullTiltMode` branches in
`control.cpp`, `TPinballTable.cpp`, `TPlunger.cpp`, `TDrain.cpp` and `TSink.cpp`), on top of the several-ball
engine written for Dragon's Keep:

- **Multiball.** Locking three balls in the wormholes, or the hyperspace chute's last award, puts three more
  balls on the table and starts the third tune (`TABA3.MID`). Balls that drain are not replaced; play goes on
  until one is left, and the first tune comes back.
- **Jackpot.** It starts at 500,000, grows as on the Windows version up to 10 million (5 million there), is
  paid on top of every finished mission and then starts again at 500,000.
- The plunger pulls back half as far, and choosing a mission scores a flat 100,000.

Not taken over: the "credits" cheat and the credits that scroll by after a minute of waiting, and the centred
message text. Checked on a PC only: a long unattended game with the compiler's memory checker, a forced
multiball (three more balls served, three drains counted, the game carried on with the last ball), the Windows
table and Dragon's Keep unchanged against the build before. Multiball has not been reached by real play, and
none of this has run on a kit.

## Testing on a PC

[`tools/tests/pinball`](../../tools/tests/pinball/README.md) runs the same engine with no screen, presses the
buttons by script and writes pictures and the sound to files.

## Full Tilt!'s other two tables

Full Tilt! Pinball also has Dragon's Keep and Skulduggery. All three tables run on one engine, but these two use
kinds of parts that Space Cadet does not have, and each has its own rules. Their files are not in this repository
either: the engine reads your own `DRAGON.DAT` or `PIRATES.DAT`, and nothing from them was copied here.

### Dragon's Keep on the card

From the game's `DRAGON` folder copy these into a folder of their own on the card, for example `roms/pin/dragon`,
and pick `DRAGON.DAT` in the Pinball tab:

| From the game | Onto the card | What for |
|---|---|---|
| `DRAGON.DAT` | `roms/pin/dragon/DRAGON.DAT` | The table: pictures, parts, sound list |
| `DRAGON.EXE` | `roms/pin/dragon/DRAGON.EXE` | Only read for the words in the message box; nothing in it is run. Without it the box stays empty |
| `SOUND` folder | `roms/pin/dragon/SOUND/` | Sound effects. Silent without it |

Keep it apart from `CADET.DAT`'s folder: both tables have a `SOUND` folder of their own. Memory, measured on a
64-bit PC over a 10,000-frame game: 4.7 MB at the peak, against 4.3 MB for `CADET.DAT`; the kit has 8 MB. High
scores are kept per table. Buttons are the same; the third flipper moves with the right one.

On the kit it runs at full speed with sound, and its flippers work (2026-12-30). What the PC test showed
(`tools/tests/pinball`, 2026-12-29):

- Dragon's Keep plays with its own rules (`ft_dragon.cpp`): the skill shot, the sword and ball saver, the quests
  (gems, wizard, prison, gargoyle, well, dragon), the locks and the two-, three- and four-ball play, bonus count and
  jackpots. The rules were written afresh from a reading of the game program; they are not a copy of it. In a
  16-minute unattended run the skill shot, the gems quest, two-ball play, the bonus count and game over were all
  seen; the other quests have not come up in a test yet, and none of it has been compared side by side with the
  original running.
- The words in the message box are read from your own `DRAGON.EXE`, which must sit next to `DRAGON.DAT`
  (`ft_text.cpp`); without it the table plays and the box stays empty. No text of the game is in this repository.
- New part kinds (`TFullTilt.cpp`): the line that moves a ball between the table's levels, the accelerator, the
  diverter, the blocker with several shapes, and the light sweep. Also: three or more flippers, throw directions
  given as two points, ramps without an entrance line, lights that look lit or dark for a show without losing their
  state, holes that wait for the rules, and several balls at once (`TPinballTable::AddBall`, after k4zmu2a's).
- Not there yet for Dragon's Keep: a measurement of memory on the kit.

### Skulduggery on the card

From the game's `PIRATES` folder copy these into a folder of their own, for example `roms/pin/pirates`, and pick
`PIRATES.DAT` in the Pinball tab:

| From the game | Onto the card | What for |
|---|---|---|
| `PIRATES.DAT` | `roms/pin/pirates/PIRATES.DAT` | The table: pictures, parts, sound list |
| `PIRATES.EXE` | `roms/pin/pirates/PIRATES.EXE` | Only read for the words in the message box; nothing in it is run. Without it the box stays empty |
| `SOUND` folder | `roms/pin/pirates/SOUND/` | Sound effects. Silent without it |

The cannon that launches the ball fires on one press of the plunger button; there is nothing to hold. The two upper
flippers move with the lower ones on their side. Memory, measured on a 64-bit PC over a 10,000-frame game with
sounds: 5.0 MB at the peak (`CADET.DAT`: 4.3 MB); the kit has 8 MB.

On the kit it runs at full speed with sound, and its flippers work (2026-12-30). What the PC test showed (2026-12-29):

- Skulduggery plays with its own rules (`ft_pirates.cpp`), written afresh from a static reading of the game
  program, as for Dragon's Keep: the skill shot, the ball saver, the letters that start a quest, the eight quests
  and the three special modes, coins and treasures, the map, the chest, the locks and several balls at once, the
  magnets, the multiplier, the bonus count and tilt. Seen in unattended runs: skill shot, quests starting and
  timing out, ramps, drops, bumpers, kickback, ball saves, bonus count, game over and high scores. A scripted run
  started every mode but one and hit every part in each, with several balls on the table, under the address
  checker without a fault. Nothing has been compared side by side with the original running, and most of the
  quests have not been played through to their awards.
- New for this table: the launcher (`TPlunger`, a plunger with no picture), the magnet (`TMagnet` in
  `TFullTilt.cpp`), kickouts and the kickback that the rules switch on and off, and ramps that tell the rules when
  a ball gets on and which end it leaves by. That last one also mends Dragon's Keep, whose drawbridge and tower
  ramp rules waited for a report that never came.
- The flippers of Full Tilt!'s tables move at the speed the table file gives (13 ms up, 26 ms down on Dragon's Keep and
  Skulduggery). Until 2026-12-30 both had Space Cadet's 40 and 80 ms, so a short tap let go before the flipper was up
  and hit weakly.
- A ball that stops moving away from the flippers is nudged, and taken off and served again if that does not help:
  the original does the same (its engine counts a slow ball and asks the rules; k4zmu2a's current
  `pb::timed_frame` and `control::UnstuckBall` do it for Space Cadet). On top of that, and not from the original, a
  ball that has left the table altogether is served again; one run lost a ball through a thin wall on the upper
  level before this was there, and the cause in the collision code has not been found.
- The ball saver on both tables now gives exactly one ball back.
- Not there yet: memory measured on the kit.

### Pictures in the message box

Both tables show small pictures in the message box: a sword, coins, the row of awards that runs past before the
skill shot. They are the characters of a second font in the table file (`font2`), so a picture is a short text
drawn with that font, and nothing new is loaded for them. The message box on all three Full Tilt! tables now
centres its text, as the original does (after k4zmu2a's current `TTextBox::Draw`). PC test only: the award row on
Skulduggery and the sword on Dragon's Keep were seen in the harness's pictures; the other pictures were not looked
at one by one.

### Music on the two tables

Both tables play the tunes in their `SOUND` folder through the same small synthesiser as Space Cadet: `TABC1.MID`
to `TABC7.MID` for Dragon's Keep, `TABB1.MID` to `TABB6.MID` for Skulduggery. The rules pick a tune for the mode
(the table's own, one a quest, one for game over), and each change starts the tune from its beginning, as the
original does; a tune the folder lacks is replaced by the first. The tunes use a bass, guitars or a marimba, and
drums, which the synthesiser has. On the kit (build 1.46-lafvin.13, 2026-12-29) the owner found the music
and sound good on both tables.

### Speed of the two tables on the kit

Build 1.46-lafvin.13, one ball in play, from the MENU line: Dragon's Keep speed 101%, 60 frames a second, 71% busy;
Skulduggery 100%, 60 frames, 86% busy. A profile on a PC put about 75% to 80% of the engine's work in the
synthesiser, which worked out every note's loudness, tone and pitch afresh for every sample; Skulduggery's marimba
notes ring long, so more of them sound at once. It now does that once every 16 samples (0.7 ms) and draws straight
lines between. On a PC a 12,000-frame game takes 0.17 s instead of 0.58 s (Skulduggery) and 0.15 s instead of 0.36 s
(Dragon's Keep), with the same loudness in every octave to within 0.1 dB. On the kit
Skulduggery went from 86% to 72% busy (build 1.46-lafvin.15).
