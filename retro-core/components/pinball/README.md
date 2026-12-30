# Space Cadet pinball engine

The game engine behind the **Pinball** tab. Guide for players: [`docs/lafvin/pinball.md`](../../../docs/lafvin/pinball.md).

## Where it comes from

- **SpaceCadetPinball** by Andrey Muzychenko (k4zmu2a on GitHub): a decompilation of 3D Pinball for Windows: Space
  Cadet, MIT licence. Almost every file here is his.
- **3dpinball-nds** by headshot2017: the Nintendo DS port of the above (MIT, commit 2ec56be). This copy starts from
  its `arm9/src`, because it had already taken out SDL, the settings windows and the other PC-only parts.

The licence text is in [`LICENSE`](LICENSE) and covers this whole folder, the files written for the kit included.
The game's data files are Microsoft's and are not here.

## What was changed for the kit

| File | Change |
|---|---|
| `gdrv.cpp`, `gdrv.h`, `zdrv.cpp` | Pictures stay 8-bit palette indexes (`BmpBufPtr1` was 32-bit colour). A table (`gdrv::opaque`) says which indexes are see-through, where the 32-bit code tested for colour 0 |
| `platform.h` (new) | Stands in for the DS headers: type names, fixed point, buttons |
| `music.cpp` (new) | Plays the game's `PINBALL.MID`: a MIDI file reader and a 14-voice two-oscillator FM synthesizer with drum sounds, all written here (the DS port played an MP3 instead) |
| `gdrv.h` | One colour order everywhere: the DS port's `#ifdef BIG_ENDIAN` is true on a PC with glibc and false on the kit |
| `kit.cpp` (new) | Takes the place of the DS port's `winmain.cpp`, `nds_input.cpp`, `ndsfb_graphics.cpp`: start, one step, the picture, the 600x416 to 320x240 blend. On the kit it also sends blocks of 256 bytes and more to the PSRAM |
| `surround.cpp`, `surround.h` (new) | The cabinet round the table, drawn once when the table loads into the parts the game leaves black. `TTableLayer.cpp` calls it; `render.cpp` puts it back behind moving parts |
| `saved_state.cpp`, `saved_state.h` (new) | Save and load of a game in progress. Each part has a `Fields()` that names its changing fields; add new ones there. `RandFloat()` in `pch.h` now has its own generator, so that a save can hold its state |
| `Sound.cpp` | Rewritten: own WAV reader and an 8-voice mixer (the DS port used dr_wav and the DS sound hardware) |
| `spacecadet.h` (new) | The C interface the firmware and the PC test call |
| `pch.h`, `winmain.h` | Lost the thread, clock and stream headers |
| Left out | `midi.cpp`, the DS port's MP3 player, its `dsi` half-size switch (always full size here) |

The component is built with `-frtti`, unlike the rest of the firmware, because the engine uses `dynamic_cast` to
tell its table parts apart.

## Checked, and not

- PC, real data files: plays (see [`tools/tests/pinball`](../../../tools/tests/pinball/README.md)); 8-bit pictures
  equal the 32-bit build on 25 frames; deepest stack use 3.5 KB on a 64-bit PC (the kit's main task has 8 KB).
- Kit (2026-12-29, before music): table, controls and sound effects work; 100% speed, 60 frames a second, 62% busy.
- Music: PC only. A made-up MIDI file gives the right pitches (440.0, 220.0 Hz, 466.1 Hz bent); the real tune was
  rendered to a file, not listened to. Not run on the kit.
