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
| `platform.h` (new) | Stands in for the DS headers: type names, fixed point, buttons, and a `midi` that plays nothing |
| `kit.cpp` (new) | Takes the place of the DS port's `winmain.cpp`, `nds_input.cpp`, `ndsfb_graphics.cpp`: start, one step, the picture, the 600x416 to 320x240 blend. On the kit it also sends blocks of 256 bytes and more to the PSRAM |
| `Sound.cpp` | Rewritten: own WAV reader and an 8-voice mixer (the DS port used dr_wav and the DS sound hardware) |
| `spacecadet.h` (new) | The C interface the firmware and the PC test call |
| `pch.h`, `winmain.h` | Lost the thread, clock and stream headers |
| Left out | `midi.cpp` (music), the DS port's MP3 player, its `dsi` half-size switch (always full size here) |

The component is built with `-frtti`, unlike the rest of the firmware, because the engine uses `dynamic_cast` to
tell its table parts apart.

## Checked, and not

- PC, real data files: plays (see [`tools/tests/pinball`](../../../tools/tests/pinball/README.md)); 8-bit pictures
  equal the 32-bit build on 25 frames; deepest stack use 3.5 KB on a 64-bit PC (the kit's main task has 8 KB).
- Kit: builds for `lafvin-retro-game` with ESP-IDF 5.3.2. Not run. Speed unknown.
