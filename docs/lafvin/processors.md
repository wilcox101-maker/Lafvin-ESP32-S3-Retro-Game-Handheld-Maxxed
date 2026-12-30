# Processor cores: replacing the non-commercial ones

Retro-Go's Master System and Mega Drive emulators came with processor code that may not be used commercially, which the
GPL around it does not allow. This page says what replaces it. State on 2026-12-29: the Z80 of Master System, Game Gear,
SG-1000 and ColecoVision and both processors of Mega Drive are replaced. **None of it has run on a kit yet.** Each
old core comes back with its own switch.

## What there is to choose from

Licences read in the source files. Speeds are what the projects publish for an ESP32-S3; "none found" means just that.

| Core | Licence, read in | Speed on an ESP32-S3 | Fits? |
|---|---|---|---|
| Z80: this project's own, `retro-core/components/arcade/z80.c` | GPL-2.0-or-later, file header | below | **Used**, in all of them. 1 KB pages like SMS Plus |
| Z80: superzazu/z80 d64fe10 | MIT, `LICENSE` | none found | Every memory access is a call through a pointer; used as a second opinion in the tests |
| Z80: floooh/chips 7ef8776 | zlib, `LICENSE` | none found | Works clock by clock through a pin mask; made for exactness, not speed |
| Z80: redcode/Z80 807a0a8 | LGPL-3.0-or-later, `Z80.c` | none found | Not beside GPL-2.0-only code |
| 68000: Musashi 4.60, 313ebf1 | MIT, `m68kcpu.c` | 6.1 to 7.0 ms a frame in three arcade games, for version 3.1 with idle loops skipped | **Used for Mega Drive**: the same family as Gwenesis's 3.32, so its timing could be kept |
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
  as it was, picture and sound are the same too. One, Bock's Birthday 2004, crashed the emulator with either core, and three
  files whose size is not a multiple of 16 KB stayed blank unless they were filled up first. Both were faults of SMS
  Plus and are repaired since (`loading.sh` checks that).
- In Espressif's QEMU, processor instructions for one frame without drawing, over 500 frames:

| Game | Old core | New core | |
|---|---|---|---|
| Scorched (Master System) | 603,000 | 561,000 | -7% |
| Astro Force (Master System) | 611,000 | 577,000 | -6% |
| Silver Valley (Master System) | 653,000 | 637,000 | -2% |
| Knuckle Meridian (Game Gear) | 658,000 | 651,000 | -1% |

QEMU counts instructions, not the time spent waiting for memory. The old core also needed two tables of 128 KB each in
the slow PSRAM for every addition, subtraction and comparison, which the new one does not have. With the kit's
settings the app has 480 bytes more fast internal RAM free than with the old core: the flag tables are the arcade's, and
the CB instructions and the start of an interrupt stay in flash. **Speed on a kit is not measured**: bench row 133.

## Mega Drive's Z80

The arcade core again, called directly from `gwenesis/components/gwenesis/src/bus`. `MD_OLD_Z80=1` in the environment,
after a `clean`, builds the old one. Saves load both ways.

`tools/tests/gwenesis/corrected_z80.py` lists as code what the new core does differently on purpose: an interrupt takes
time (13 cycles, 19 in mode 2) and comes before the next instruction; HALT ends only when interrupts are on, and goes
on where a slice of time ended; an instruction behind a meaningless DD or FD prefix takes time; the instruction after
EI may fall in the next slice; LDIR and LDDR set the right flag and write at the right moment; and instructions on
half of IX or IY take 8 cycles, not 9.

## Mega Drive's 68000

Musashi 4.60 in `gwenesis/components/gwenesis/src/cpus/m68000`, cut down to the 68000. `MD_OLD_68K=1` in the
environment, after a `clean`, builds the old one. Saves load both ways.

- `m68kops.h` is generated: `python tools/lafvin/musashi/make_ops.py` writes it from Musashi's own `m68k_in.c`, which is
  kept unchanged beside it, and from this project's changes in `m68k_md.c`. `--check` says whether it is up to date.
- Every handler returns its own time, so the table of times is gone. The table of handlers stays in flash.
- As in the old core, an access to an odd address does not raise an address error.

`tools/tests/gwenesis/corrected_68k.py` lists what is different on purpose:

1. BCHG, BCLR and BSET on bits 0 to 15 of a register were 2 cycles too slow.
2. CHK took 50 cycles when it finds a value out of bounds, not 38 or 40, and left N as it was otherwise.
3. Z after a division that overflows, and N, Z and V after one by zero.
4. TRAP and TRAPV took 38 cycles, not 34.
5. Instructions that start with A took 4 cycles to refuse, not 34; those that start with F crashed the emulator.
6. Data next to code that runs in the work RAM was read from beyond the cartridge.
7. The program counter was not cut to 24 bits.

## How Mega Drive was checked

On a PC, `tools/tests/gwenesis` (needs gcc and Python 3):

- `m68000.sh`: the 68000 against [SingleStepTests/m68000](https://github.com/SingleStepTests/m68000) (MIT), whose results
  come from MAME's 68000. In 124 of the 127 files registers, flags, memory and time are all the same, leaving out the
  address errors. The other three differ only where expected: TAS does not write to memory on a Mega Drive, the
  data counts the address of a waiting STOP differently, and LINK A7, which none of the games used, follows Musashi.
- `games.sh`: 61 free games from the retrobrews collection, 30 seconds each. Picture, sound and memory are the same in
  every frame as with the old cores with the differences above corrected, and saves load both ways. Against the old
  68000 as it was, over 15 seconds, 42 are the same, 10 differ in memory or sound only, and 9 in the picture, through the timing.
- `run.sh`: starting the Z80, and saving and loading.
- In QEMU, for one frame without drawing, in thousands on QEMU's clock, which counts instructions:

| Game | Old 68000 | New 68000 | | Old Z80 | New Z80 |
|---|---|---|---|---|---|
| Mini Planets | 98.8 | 83.5 | -15% | 232.8 | 232.0 |
| Bare Knuckle Princesses | 194.7 | 168.9 | -13% | 221.7 | 223.8 |
| Break an Egg | 165.6 | 145.0 | -12% | 219.3 | 221.5 |
| Leomur Conspiracy | 115.2 | 96.6 | -16% | 0.9 | 0.9 |

The app is 81 KB smaller with both new cores, and the new 68000 needs 5 KB less of the fast internal RAM. **Speed on a
kit is not measured**: bench row 138.
