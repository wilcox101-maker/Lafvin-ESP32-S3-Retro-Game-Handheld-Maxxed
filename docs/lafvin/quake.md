# Quake on the LAFVIN kit

A new app, `quake`, runs id Software's Quake natively on the kit: it is the game's own engine rebuilt for this
chip, not an emulator. You bring the game data.

**State:** plays on the kit with 1.46-lafvin.18 (two levels, 21 to 49 frames a second, about 40 on average, no crash;
bench row 119). 1.46-lafvin.17 stopped at the start for lack of internal RAM (see [Measured](#measured)). Save and
load from the kit's menu, Save & Quit with Resume, and Quit work there too. Quake's own save menu has only run in
Espressif's QEMU emulator (rows 120 to 122).

The app has its own slot, `quake`, 1.5 MB at 0xC90000, straight after `gbsp`; every other app keeps its place. A kit
whose flash was laid out before this slot existed needs **one flash over USB**: the updater refuses an image with a
different partition table (`rg_update.c`). The same flash adds `extra`, an empty 1,920 KB slot at 0xE10000 kept for
later apps, so that those need no second one. After that, updates from the card work as before, but images from before
the slot can then only go back on over USB.

## Your game file

Quake's `pak0.pak` (shareware or registered, with `pak1.pak` if you have it) has to be converted on a PC first.
The converter reworks maps, models, skies and sounds so that the chip can use them straight from the card. The
2021 re-release's files are not supported.

    cd tools/lafvin/quake-pack
    gcc -O1 -w -fpermissive -o quake-pack *.c -lm
    ./quake-pack pak0.pak quake.pak                 # shareware
    ./quake-pack pak0.pak pak1.pak quake.pak        # registered

Put the result in `roms/quake` on the card. The shareware file grows from 18 to 24 MB. An unconverted file is
refused with a message. Built and used on Linux here; not tried on Windows. The "pause: not found" lines it prints
there are harmless.

## Buttons

| Button | In the game | In Quake's menus |
|---|---|---|
| D-pad | Walk and turn | Move |
| A | Fire | Choose; "yes" to a question |
| B | Jump, swim up | Back; "no" to a question |
| SELECT, tapped | Next weapon | |
| SELECT, held | Up and down look instead of walk | |
| START | Quake's menu | Back |
| OPTION, held | Left and right step sideways | |
| OPTION, tapped | The kit's options | The kit's options |
| MENU | The kit's game menu | The kit's game menu |

Shots go up or down to an enemy by themselves when it is within about 20 degrees of where you face, so looking is
mostly for switches, for a view of what is above or below, and for steering under water. Walking on levels the view.
Looking has only run in the emulator so far.

Running is on from the first start; Quake's Options > Always run changes that. Bluetooth pads do not work in Quake:
there is no room for the radio beside the game.

The picture fills the screen (320x200 stretched to 240 lines, the 4:3 shape it was drawn for). Scaling Off in the
kit's options shows it line for line with black bars, which sends fewer pixels.

## Saves

- The kit's Save & Continue, Save & Quit and Resume work as in the other apps. Quake refuses to save while you are
  dead, between levels, or with no game running.
- Quake's own Load and Save menus have their own slots. Files are in `retro-go/saves/quake`.
- A save is a copy of the game's memory, so it fits only the firmware build that wrote it. After a firmware
  update, loading an older save **starts that level again** with the weapons and health you entered it with.

## Measured

| | |
|---|---|
| App size, kit release build | 1,023,440 bytes |
| Fixed internal RAM, code included | 315 of 342 KB |
| Internal RAM free in play | about 30 KB, largest piece 19 KB (QEMU, with the memory the kit's drivers take added) |
| Game stack left at the deepest point seen | 7.9 of 44 KB (QEMU) |

Quake keeps its picture, depth buffer and object memory in internal RAM. To make room, this app alone uses a 32 KB
data cache, runs FreeRTOS from flash, as the port it comes from does, and leaves Bluetooth out
(`quake/sdkconfig.quake`). The game runs in the main task, whose stack is taken before ESP-IDF sets 32 KB of internal
RAM aside; asked for later, a 44 KB piece is no longer there.

What to expect of the speed: the port's author reports 37 to 38 frames a second on a LilyGO T-Deck, with the same chip
and screen size but external memory at 120 MHz; the kit's runs at 80 MHz. At the default 40 MHz screen clock one
full picture takes about 31 ms to send, so 80 MHz (MENU > Bench) should matter here.

## Test in the emulator

    tools/lafvin/quake_qemu.sh <converted.pak>

Quake plays itself (`port/qk_selftest.c`): title demo, new game, walking, firing, side-stepping, state save and load,
restart, Quake's own save and load, a save from "another build", settings, the quit question, the kit's game menu, and
a restart that resumes the saved state. Pictures land in `/tmp/quake-qemu`. The test card holds 14 MB, so the
shareware file has to be cut to fewer maps first. QEMU lacks the chip's `recip0.s` instruction; test builds use a
plain division there, so that one path is **not** covered. QEMU itself also crashes now and then, before the game
starts (in its own translated code, seen with a host debugger): run the test again.

## Where it comes from

- [recrof/Quake-ESP32S3](https://github.com/recrof/Quake-ESP32S3), commit `b4c8c22`: the ESP32-S3 port, with the
  second-core renderer and the card cache. Its engine files are in `quake/components/mg24quake/engine`, and the
  converter in `tools/lafvin/quake-pack`.
- MG24Quake by Nicola Wrachien (next-hack), which got Quake into 276 KB of RAM and wrote the converter.
- WinQuake, Copyright (C) 1996-1997 id Software, Inc.
- `printf.c` by Marco Paland, MIT licence.

Licence: the source files say GPL version 2 or later, and the engine's own `COPYING` is version 2. The port's top
`LICENSE` file is the version 3 text although its readme says version 2; this project goes by the file headers.
What was changed is listed in [`quake/components/mg24quake/README.md`](../../quake/components/mg24quake/README.md).
Quake is a trademark of id Software; this project is not connected with them. No game data is included.
