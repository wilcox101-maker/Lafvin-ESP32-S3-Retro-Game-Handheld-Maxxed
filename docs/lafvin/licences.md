# Licences

What the kit's image is made of, under which licence, and what has to come with a download. Read from the source
files on 2026-12-29 (main `21dd438`) and from the image 1.46-lafvin.15. This is a maintainer's reading, not legal
advice.

**In short: free of charge only.** Some parts may not be used commercially, so nobody may sell this firmware or a
device with it installed. The first published release is 1.0.20-beta. The points below are what is known about it.

## What is in each app

Every app also holds Retro-Go's own library (GPL-2.0), LodePNG (zlib), cJSON (MIT), DejaVu Sans and Bitstream Vera
letters (Bitstream's font licence, `tools/fonts/COPYRIGHT.TXT`) and ESP-IDF 5.3.2 (Apache-2.0, with BSD and MIT
parts). Every app but the updater and Quake holds the Bluetooth pad support: Apache NimBLE (Apache-2.0) and Espressif's
Bluetooth controller, which comes as a compiled library without source.

| App | Part | Licence | Read in |
|---|---|---|---|
| launcher | Retro-Go launcher | GPL-2.0 | `launcher/main/COPYING` |
| | TinyUSB and Espressif's wrapper | MIT, Apache-2.0 | downloaded by the build; read there |
| | Music tab: minimp3 | CC0 | `launcher/main/minimp3.h` |
| | Icons and backgrounds from Retro-Go | mixed, see "Pictures" | `docs/RETRO-GO-README.md` |
| retro-core | NES: Nofrendo | GNU Library GPL, version 2 | file headers, `nofrendo/nes/nes.c` |
| | Game Boy: gnuboy. PC Engine: PCE-GO | GPL-2.0 | their `COPYING`; the files carry no notice |
| | SNES: LakeSnes, with work by snesrev and snes-retro-go-sd | MIT | `free-snes/README.md` and its `LICENSE` files |
| | Master System, Game Gear, Coleco: SMS Plus | GPL-2.0-or-later | file headers |
| | its Z80 processor | GPL-2.0-or-later, this project's own, shared with Arcade | `smsplus/cpu/z80_gpl.c`, `arcade/z80.c` |
| | Lynx: Handy | zlib | `handy/license.txt` |
| | Game & Watch | GPL-3.0-or-later; processors BSD-3-Clause | `gw_sys/gw_system.c`, `cpus/sm510base.c` |
| | Arcade boards, Ultimate Pinball player | GPL-2.0, this project's own | `arcade/README.md`; `winpin` has no notice yet |
| | Space Cadet and Full Tilt! pinball | MIT | `pinball/LICENSE` |
| prboom-go | Doom: PrBoom, with DOSBox's sound chip | GPL-2.0-or-later | file headers |
| | C64: Frodo 4.5 Lite | GPL-2.0-or-later | file headers, `frodo-lite/C64.cpp` |
| | Tyrian: OpenTyrian | GPL-2.0-or-later; one file BSD-3-Clause | file headers, `mtrand.c` |
| gwenesis | Mega Drive: Gwenesis | GPL-3.0-or-later in the files, AGPL-3.0 in its `LICENSE` | `bus/gwenesis_bus.c` |
| | its 68000: Musashi 4.60 | MIT | `cpus/m68000/m68kcpu.h` |
| | its Z80 | GPL-2.0-or-later, this project's own, shared with Arcade | `arcade/z80.c` |
| | PICO-8: femto8, with Lua 5.2 and Lexaloffle's cart unpacking | MIT, one file zlib-style | `femto8/LICENSE`, `lua/lua.h`, `lexaloffle/*.c` |
| | its palette and font | CC0 | PICO-8's FAQ, lexaloffle.com |
| fmsx | MSX and MSX2: this project's own | GPL-2.0 | `fmsx/components/msx/README.md` |
| | ZX Spectrum: this project's own. Its ROMs are not included | GPL-2.0 | `fmsx/components/zx/README.md` |
| | VIC-20: this project's own; its colours and seven points of a sound curve are VICE's (GPL-2.0-or-later). Its ROMs are not included | GPL-2.0 | `fmsx/components/vic20/README.md` |
| gbsp | GBA: gpSP, with its open BIOS | GPL-2.0-or-later | file headers, `bios/README.md` |
| | ARM to Xtensa translator | GPL-2.0 | `xjit/COPYING`, [GBA guide](gba.md#where-it-comes-from) |
| updater | this project's own | GPL-2.0 | |
| quake | Quake: WinQuake, reworked as MG24Quake, with recrof's ESP32-S3 port | GPL-2.0-or-later | `engine/host.c`, [Quake guide](quake.md#where-it-comes-from) |
| | its printf, by Marco Paland | MIT | `port/printf.c` |
| not in the image | `extras/`: start code for extra apps, Kit test | MIT, this project's own | `extras/LICENCE.txt`, [Apps page](apps.md) |

The quake app holds some of the game's own message texts, which came with the port; whether the source release covers
them is unclear.

## Points to know about a release

1. **ColecoVision BIOS: solved, except for old builds.** Retro-Go compiles a modified copy of Coleco's 1982 BIOS into
   the program. Here it is no longer included: the file is read from the card (`retro-go/bios/coleco.rom`). Images
   built before this change still hold it, and must not be published.
2. **Mixed licences inside one app.** The GPL allows no further restrictions (version 2, section 6), so its code and
   non-commercial code do not go together in one program. No app here mixes the two any more: SNES and MSX run on
   other cores now, and the non-commercial processors of Master System and Mega Drive are [replaced](processors.md).
   The old ones are still in the repository, for comparing (`SNES_OLD_CORE=1`, `MSX_OLD_CORE=1` and the switches in
   [processors.md](processors.md)). An image built with them must not be published; `RG_PUBLIC_BUILD=1` makes
   `rg_tool.py` refuse to build one. GPL-3.0
   code also does not go with code that is GPL-2.0 only: Game & Watch in retro-core, and Gwenesis with Retro-Go's own
   code. Those mixes are Retro-Go's.
3. **Bluetooth.** Pad support, added here, puts a library without source next to GPL code in six apps.
4. **Pictures.** The console logos and photographs are the console makers' or taken from other themes; the
   backgrounds from es-theme-gbz35 are CC BY-NC-SA 3.0 (attribution, non-commercial). The icons for Advance, Arcade,
   Pinball, Tyrian and PICO-8 are drawn by `tools/lafvin/make_icons.py` and use no maker's artwork.

## What a download has to come with

- `LICENCES.txt`, made by `tools/lafvin/make_notices.py`: every notice the parts ask for, copied from their files.
  The CI job "lafvin" puts it beside the image.
- The source, from the same page: tag the exact commit the image was built from, and name ESP-IDF v5.3.2.
- In the release text: free of charge, not for sale, no warranty; no games included; not connected with LAFVIN,
  Retro-Go or any console or game maker.
