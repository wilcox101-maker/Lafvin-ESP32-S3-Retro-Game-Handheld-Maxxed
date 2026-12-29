# Arcade boards

Plain C, no ESP-IDF calls, so `tools/tests/arcade` can run it on a PC. User guide: `docs/lafvin/arcade.md`.

| File | What |
|---|---|
| `z80.c`, `z80.h` | Z80 CPU. Written for this project; undocumented flags per Sean Young, "The Undocumented Z80 Documented" 0.91. Also used by SMS Plus (`smsplus/cpu/z80_gpl.c`) |
| `arcade.c`, `arcade.h` | Game list, loading, graphics decoding and drawing, save states, turning the picture upright |
| `zip.c` | Finds a set's files in its zip by checksum or name (PKWARE APPNOTE 4.3; inflate from miniz) |
| `sound.c` | Namco 3-voice wavetable sound; AY-3-8910; SN76496 |
| `m_pacman.c` | Namco Pac-Man board, with the games other makers ran on it (Crush Roller, Eyes, Ponpoko and others); Sega's Pengo board; Bally Midway's Jr. Pac-Man board |
| `m_galaga.c` | Namco Galaga board, also Dig Dug and Xevious (with the 50xx score chip) |
| `m_frogger.c` | Konami Frogger board |
| `m_scramble.c` | Konami Scramble board in its three layouts (Scramble, Super Cobra, Turtles) and the games on them; Namco Galaxian, Moon Cresta and Jump Bug, with the Galaxian sound circuit |
| `m_1942.c` | Capcom 1942 board |
| `m_pbaction.c` | Tehkan Pinball Action board, with a Z80 CTC |
| `m_bombjack.c` | Tehkan Bomb Jack board |
| `m_timeplt.c` | Konami Time Pilot board, also Pooyan |
| `m_mrdo.c` | Universal Mr. Do! board |
| `m_ladybug.c` | Universal Lady Bug board |
| `m_dkong.c` | Nintendo Donkey Kong board, with an 8257 and the three sound circuits; Donkey Kong Junior with its four |
| `m_rallyx.c` | Namco Rally-X board (Rally-X, New Rally-X); Konami's games on the same video board with Time Pilot's sound board (Jungler, Loco-Motion, Tactician, Commando by Sega) |
| `m_higemaru.c` | Capcom Pirate Ship Higemaru board |
| `m_vulgus.c` | Capcom Vulgus board |
| `m_cclimber.c` | Nichibutsu Crazy Climber board as used for Crazy Kong, with its voice ROM player |
| `m_exedexes.c` | Capcom Exed Exes board (Exed Exes, Savage Bees) |
| `m_phoenix.c` | Amstar's Phoenix board, with its sound board (555s, counters, noise) and tune chip |
| `m_invaders.c` | Midway's 8080 board as built for Space Invaders, with its sound board (op-amps, 555s, SN76477) |
| `mcs48.c`, `mcs48.h` | Intel 8035/8048 microcontroller (Donkey Kong's sound CPU); each instruction checked against MAME's |
| `games.c` | The list of sets |

Adding a board: one `m_*.c` with an `arc_board_t` and its `arc_game_t` sets, a line in `games.c`, a made-up test
program in `tools/tests/arcade/boards.py`. The board draws the monitor's own raster as palette indexes;
`arc_upright` turns it. Everything a save state needs sits in one struct without pointers.

## Credit

The code here is licensed GPL-2.0, `z80.c` and `z80.h` GPL-2.0-or-later (see `COPYING` in the
repository root). No MAME code is included, but the facts
about each board were read from MAME 0.283's sources, which are BSD-3-Clause, and the tests use MAME as the reference:

- `src/mame/pacman/pacman.cpp`, `pacman_v.cpp`, `pacplus.cpp`, `pengo.cpp`, `jrpacman.cpp` (its un-garbling table by David Caldwell): Nicola Salmoria and others;
  `src/devices/sound/sn76496.cpp`: Nicola Salmoria (Van-Van Car's sound chips)
- `src/mame/namco/galaga.cpp`, `galaga_v.cpp`, `digdug.cpp`: Nicola Salmoria
- `src/mame/namco/namco06.cpp`, `namco51.cpp`, `namco53.cpp`, `namco54.cpp`: Mike Harris, Aaron Giles
- `src/mame/namco/starfield_05xx.cpp`: Robert Hildinger (with the chip notes of Wolfgang Scherr)
- `src/devices/sound/namco.cpp`: Nicola Salmoria, Aaron Giles
- `src/mame/galaxian/galaxian.cpp`, `galaxian_v.cpp`: Aaron Giles, Couriersud and others (Frogger, Scramble and relatives, Galaxian, Moon Cresta, Jump Bug)
- `src/mame/galaxian/galaxian_a.cpp`: Couriersud; `src/devices/sound/disc_dev.hxx`, `disc_flt.hxx`, `disc_mth.hxx`,
  `disc_wav.hxx`: K. Wilkins, Derrick Renaud, Couriersud (the Galaxian sound circuit: part values and how each
  stage is worked out)
- `src/mame/capcom/1942.cpp`, `1942_v.cpp`: Paul Leaman, Couriersud
- `src/mame/tehkan/pbaction.cpp`: Nicola Salmoria; `src/devices/machine/z80ctc.cpp`: Wilbert Pol
- `src/mame/nintendo/dkong.cpp`, `dkong_v.cpp`, `dkong_a.cpp`: Couriersud; `src/devices/machine/i8257.cpp`: Curt
  Coder, Carl; `src/devices/machine/latch8.cpp`: Couriersud; `src/devices/cpu/mcs48/mcs48.cpp`: Dan Boris, Mirko
  Buffoni, Aaron Giles, Couriersud; `src/lib/util/palette.cpp`: Aaron Giles; `src/devices/sound/disc_flt.hxx`,
  `disc_mth.hxx`: K.Wilkins, Derrick Renaud (what the parts of Donkey Kong's sound circuits do)
- `src/devices/machine/i8255.cpp`: Curt Coder; `src/emu/tilemap.cpp`: Aaron Giles; `src/emu/video/resnet.cpp`:
  Couriersud (how MAME flips a tile layer and turns resistor values into colours)
- `src/devices/machine/er2055.cpp`: Aaron Giles
- `src/mame/tecmo/bombjack.cpp`: Mirko Buffoni, with Z80 code research by Stepph
- `src/mame/konami/timeplt.cpp`, `src/mame/shared/timeplt_a.cpp`: Nicola Salmoria; `src/mame/konami/pooyan.cpp`:
  Allard van der Bas
- `src/mame/universal/ladybug.cpp`, `ladybug_video.cpp`: Nicola Salmoria
- `src/mame/universal/mrdo.cpp`, `mrdo_v.cpp`: Nicola Salmoria (with the protection chip's equations and the
  stand-in for Universal's own chip)
- `src/mame/namco/xevious.cpp`: Nicola Salmoria; the 50xx's table of points: the notes in MAME 0.106's
  `src/machine/namcoio.c`
- `src/mame/namco/rallyx.cpp`, `rallyx_v.cpp`: Nicola Salmoria; `src/devices/sound/disc_dev.hxx`: Derrick
  Renaud, Couriersud (the 74LS624 formula in Donkey Kong Junior's sounds)
- `src/mame/midw8080/mw8080bw.cpp`, `mw8080bw_v.cpp`, `mw8080bw_a.cpp`: Nicola Salmoria, Tormod Tjaberg, Mirko
  Buffoni, Michael Strutts, Zsolt Vasvari, Derrick Renaud; `src/devices/machine/mb14241.cpp`;
  `src/devices/sound/sn76477.cpp`: Zsolt Vasvari, Derrick Renaud; the `disc_*.hxx` files above (Space Invaders: the
  sound board's part values and how each stage is worked out); `src/mame/layout/invaders.lay` (where the coloured
  film sits)
- `src/mame/phoenix/phoenix.cpp`, `phoenix_v.cpp`, `phoenix_a.cpp`: Richard Davies, Juergen Buchmueller, Derrick Renaud;
  `src/devices/sound/tms36xx.cpp`: Juergen Buchmueller (the tune chip and its notes); the `disc_*.hxx` files above;
  `src/emu/video/resnet.cpp` and `src/lib/util/palette.cpp`: Couriersud and the MAME team (the colour sums)
- `src/mame/capcom/higemaru.cpp`: Mirko Buffoni
- `src/mame/capcom/vulgus.cpp`: Mirko Buffoni
- `src/mame/nichibutsu/cclimber.cpp`, `src/mame/shared/cclimber_a.cpp`: Nicola Salmoria
- `src/mame/capcom/exedexes.cpp`: Richard Davies, Paul Swan
- What the 51xx and 53xx answer: the description in MAME 0.126's `src/mame/machine/namcoio.c`

MAME: https://www.mamedev.org, https://github.com/mamedev/mame

Other projects looked at for how they did it, with no code taken: harbaum/galagino (GPL-3.0), FinalBurn Neo (its
Space Invaders driver can run the 8080 program on a Z80 core too, and plays the sounds from recordings) and
superzazu/z80 (MIT, used as the second opinion in `test_z80.c`, fetched by hand and not part of this repository).

Cross-check: FinalBurn Neo's `src/burn/drv/pre90s/d_pacman.cpp` was read to see that it treats the Pac-Man board's
relatives the same way (protection answers, sound chip ports, NMI). None of its code is used.
