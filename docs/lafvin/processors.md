# Processor cores: replacing the non-commercial ones

Retro-Go's Master System and Mega Drive emulators came with processor code that may not be used commercially, which the
GPL around it does not allow. This page says what replaces it. State on 2026-12-29: the Z80 of Master System, Game Gear,
SG-1000 and ColecoVision is replaced (not yet run on a kit); Mega Drive's Z80 and 68000 are not.

## What there is to choose from

Licences read in the source files. Speeds are what the projects publish for an ESP32-S3; "none found" means just that.

| Core | Licence, read in | Speed on an ESP32-S3 | Fits? |
|---|---|---|---|
| Z80: this project's own, `retro-core/components/arcade/z80.c` | GPL-2.0, file header | below | **Used.** Already in the same program, 1 KB pages like SMS Plus |
| Z80: superzazu/z80 d64fe10 | MIT, `LICENSE` | none found | Every memory access is a call through a pointer; used as a second opinion in the tests |
| Z80: floooh/chips 7ef8776 | zlib, `LICENSE` | none found | Works clock by clock through a pin mask; made for exactness, not speed |
| Z80: redcode/Z80 807a0a8 | LGPL-3.0-or-later, `Z80.c` | none found | Not beside GPL-2.0-only code |
| 68000: Musashi 4.60, 313ebf1 | MIT, `m68kcpu.c` | 6.1 to 7.0 ms a frame in three arcade games, for version 3.1 with idle loops skipped | **First choice for Mega Drive**: the same family as Gwenesis's 3.32, so its changes can be carried over |
| 68000: Moira a029fe0 | MIT, `Moira/LICENSE` | none found | C++, cycle-exact; more than Mega Drive needs |
| 68000: `m68kjit` in xtensa-68000-dynarec 7c38b85 | GPL-2.0, `COPYING` | 13.1 ms a frame against 7.7 for the interpreter (Metal Slug) | No: a translator that runs on top of Musashi, and its author switched it off because it is slower |
| 68000: Cyclone fe89d4e | GPL-2.0 or MAME's, `License.txt` | cannot run | Writes ARM code |

The 68000 figures are from [that project's own page](https://github.com/ashkan89/xtensa-68000-dynarec/blob/7c38b859/docs/mame.md).
Genesis Plus GX 5d0164b is no way out: its Z80 is the same non-commercial core SMS Plus had.

## The Z80 of SMS Plus

`smsplus/cpu/z80_gpl.c` puts the arcade core behind the old interface. The arcade boards' own build of the core is
unchanged, byte for byte.

**To get the old core back**, build with `SMS_OLD_Z80=1` in the environment, after a `clean`:

    SMS_OLD_Z80=1 python rg_tool.py --target lafvin-retro-game release

Saves made with one core load with the other.

### What it does differently

The timing is the old core's, including two counts that are higher than the real chip's (INI and its relatives 20
cycles instead of 16, instructions on half of IX or IY 9 instead of 8), because the emulator was tuned with it.
The new core does not repeat these mistakes (`tools/tests/smsplus/corrected.py` lists them as code):

1. RLC read its flags from past the end of a table when bit 7 was set.
2. INC from 7F to 80 did not set the half-carry flag, which DAA uses.
3. An instruction behind a DD or FD prefix that means nothing for it was skipped instead of run.
4. IN r,(C) and OUT (C),r did not set the hidden WZ register, except with A.
5. BIT n,(HL), SCF and CCF set the two unused flag bits wrongly.

ZEXALL, the usual test program for a Z80, finds no error in the new core; the old one fails 13 of its tests.

### How it was checked

On a PC, `tools/tests/smsplus` (needs gcc and Python 3; test programs and games are not part of this repository):

- `run.sh`: every opcode 1,000 times with random registers, then 400,000 screen lines of random code with interrupts.
  Registers, flags, cycles, memory and port accesses are the same as the old core's with the five mistakes corrected.
- `games.sh`: 169 homebrew games (68 Master System, 1 Game Gear, 100 ColecoVision), mostly from the retrobrews
  collections on GitHub, 30 seconds each with buttons pressed. In 168,
  picture, sound, memory and save files are the same in every frame, and saves load both ways. Against the old core
  as it was, picture and sound are the same too. One, Bock's Birthday 2004, crashes the emulator with either core. Three
  files whose size is not a multiple of 16 KB were filled up with zeros first: SMS Plus reads past the end of such a
  file, whatever the core.
- In Espressif's QEMU, processor instructions for one frame without drawing, over 500 frames:

| Game | Old core | New core | |
|---|---|---|---|
| Scorched (Master System) | 603,000 | 561,000 | -7% |
| Astro Force (Master System) | 611,000 | 577,000 | -6% |
| Silver Valley (Master System) | 653,000 | 637,000 | -2% |
| Knuckle Meridian (Game Gear) | 658,000 | 651,000 | -1% |

QEMU counts instructions, not the time spent waiting for memory. The old core also needed two tables of 128 KB each in
the slow PSRAM for every addition, subtraction and comparison, which the new one does not have. It takes about half a KB
more of the fast internal RAM. **Speed on a kit is not measured**: bench row 133.
