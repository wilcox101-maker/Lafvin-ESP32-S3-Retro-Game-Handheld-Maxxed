# Tyrian for the LAFVIN kit

The engine behind the launcher's **Tyrian** tab. Guide for players: [`docs/lafvin/tyrian.md`](../../../docs/lafvin/tyrian.md).

## Where it comes from

- `src/` is **OpenTyrian** (opentyrian/opentyrian on GitHub, commit 26e40a2012903812f16aae5dd6af2be50b96b5cb), by the
  OpenTyrian Development Team. Licence: GPL-2.0 or later, in [`COPYING`](COPYING).
- `port/` was written for this firmware (GPL-2.0 or later). It takes the place of SDL2 and of OpenTyrian's video,
  joystick, network and sound chip files. A port for the first ESP32 exists (jkirsons/OpenTyrian,
  GPL-2.0); it was read for what to expect in memory use, and none of its code is here.
- The sound chip is DOSBox's DBOPL as it already is in `prboom` (GPL-2.0 or later).
- The game's data files are freeware and are not here.

It is built into the app only for the LAFVIN targets (`prboom-go/CMakeLists.txt`): other devices' partitions have no room.

## What was changed in `src/`

| File | Change |
|---|---|
| `network.c`, `video.c`, `video_scale*.c`, `opl.*`, `joystick.c` | Left out; `port/` has what the rest of the engine calls |
| `tyrian2.c`, `mainint.c` | Three large buffers of `JE_loadMap` and `JE_playCredits` are `static`: 85 KB is too much for a task's stack |
| `game_menu.c` | `JE_drawMainMenuHelpText` read one byte past each help line |
| `file.c`, `file.h` | Saves go to a folder the port names; 4 KB read buffer for the card |
| `config.c` | Default key for the rear gun's mode is B |
| `helptext.c`, `jukebox.c` | Texts name the kit's buttons, not keyboard keys (`port/tyr_words.c`) |
| `keyboard.c` | In menus the buttons stand for Enter and Escape |
| `opentyr.c` | No Graphics menu (the kit's Options has it); volumes come from the kit's settings after the saves are read |
| `logging.c` | A fatal error is shown on the kit's screen |
| `mouse.c` | No mouse |

`port/tyr_prefix.h` is included ahead of every file: `exit()` leads back to the launcher, and names that Doom also uses
get a prefix.

## Memory

`linker.lf` puts the engine's variables in external memory. `tyr_release_memory()` hands that stretch to the heap when
the app was started for Doom, so nothing in this component may be used after it.
