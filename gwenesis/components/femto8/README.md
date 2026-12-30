# PICO-8 for the LAFVIN kit

The player behind the launcher's **PICO-8** tab. Guide for players: [`docs/lafvin/pico8.md`](../../../docs/lafvin/pico8.md).

## Where it comes from

- `src/` is **femto8** (benbaker76/femto8 on GitHub, commit f5d23393a8d1416db0d86b4133e86891da3808a6), by Ben Baker,
  Chris January and contributors. Licence: MIT, in [`LICENSE`](LICENSE). In it:
  - `src/lua/`: Lua 5.2 by Lua.org, PUC-Rio (MIT), with 16.16 fixed-point numbers as PICO-8 has them.
  - `src/lexaloffle/`: Lexaloffle's own unpacking code for carts (`p8_compress.c` zlib-style, `pxa_compress_snippets.c` MIT).
  - `src/strtcpy.c`: public domain.
  - PICO-8's palette and font, which Lexaloffle gives away under CC0 (lexaloffle.com/pico-8.php?page=faq).
- `port/` was written for this firmware (MIT, like femto8): screen, timing, buttons, menus, memory and sound.
- Layer812/R8CP (MIT), femto8 on another ESP32-S3 device, was read for what to expect. PicoPico and pico-e32 have no
  licence: their measurements were read, and none of their code is here.
- The sound follows the PICO-8 manual and community notes on the memory layout, wave shapes and tick length. Reverb,
  dampening and noise are approximations.
- No carts are here. femto8's test carts stay in its own repository.

It is built into the app only for the LAFVIN targets (`gwenesis/CMakeLists.txt`): other devices' partitions have no room.

## What was changed in `src/`

| File | Change |
|---|---|
| all | The branches for SDL, FreeRTOS boards and Windows are taken out; the browser and the options, controls and version dialogs are left out |
| `p8_emu.c` | Pace kept in microseconds, with up to 3 drawings left out in a row; the picture goes to `port/`; saved data is written at most every 2 s, only when changed, and the file is closed each time; a restart forgets open dialogs |
| `p8_audio.c` | Left out: `port/p8_synth.c` takes its place |
| `p8_lua.c` | Memory comes from `port/`; `cstore()` without a file name changes the cart in memory only and `save()` without one does nothing, so the played file is never written; no serial input and output |
| `p8_pause_menu.c` | Continue, the cart's entries, Restart, Quit; START closes it again |
| `p8_dialog.c` | `p8_dialog_reset()` |
| `lua/ldo.c`, `lua/lparser.c` | Calls and brackets nested too deep end in Lua's own error before the task's stack does |
| `lua/fix32.h` | A multiplication that overflowed `int` (undefined in C) is done unsigned |

`port/p8_prefix.h` is included ahead of every file: folders for saves, and names that would clash.

## Memory

`linker.lf` puts the player's variables in external memory. Lua takes internal memory first, as long as 44 KB stay free.

The game runs in its own task with a 24 KB stack (`P8_STACK`), which has to be one piece of internal memory. With 32 KB
it could not start on the kit: 96 KB are free there, but in pieces of about 34 KB and less, and the two picture buffers
took part of the largest. Those buffers are now in external memory, and `pico8_hold_memory()` keeps a piece for the
stack before `rg_system_init` starts the Bluetooth pad's radio, which needs about 37 KB. That only happens
for a PICO-8 cart, so the Mega Drive keeps its memory. Celeste uses about 5 KB of the stack; code nested
about 70 calls deep through `foreach` or metatables ends in Lua's "C stack overflow".
