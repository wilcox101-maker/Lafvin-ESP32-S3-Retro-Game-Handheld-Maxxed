# VIC-20 for this firmware

Our own emulator of the Commodore VIC-20 (VC-20), GPL-2.0 like the rest of the program. It is a component of its own
inside the MSX's app (`fmsx`), which hands over to `fmsx/main/main_vic20.c` when a VIC-20 game is started. Nothing in
here knows of the MSX, the Spectrum or ESP-IDF. Taking it out of the app means moving this folder and `main_vic20.c`.

| File | What |
|---|---|
| `machine.c` | memory, ports, keyboard, cartridges, starting programs, save states |
| `cpu.c` | the 6502, with the instructions its manual leaves out |
| `via.c` | the two 6522s: ports, timers, interrupts |
| `video.c` | the 6560 (NTSC) and 6561 (PAL): picture and sound |
| `disk.c` | a disk drive as the KERNAL sees it |
| `tape.c` | the cassette recorder |

## Sources
- MOS data sheets of the 6502, 6522 and 6560/6561
- VICE (GPL-2.0-or-later), read for how the chips behave where the sheets are silent, and for these figures: the order of
  things in a picture line (`vic-cycle.c`), the ring that makes a voice, the noise and the filters (`vic20sound.c`),
  seven points of its measured volume curve, the first bytes of the KERNAL's serial routines (`vic20.c`), the
  colours of `mike-pal.vpl`
- floooh's *chips* (zlib licence), `m6561.h`, `m6522.h`, `vic20.h`, read as a second description of the same chips

## What is exact and what is not
Every access of the processor takes its cycle at the right moment, so a port or timer is read and written when the real
one would be; timers and interrupts are right to the cycle. The picture follows the registers of the video chip to the
cycle (four points). Letters and colours are fetched when the picture catches up, at the latest at the end of the line:
a program that changes the screen's memory behind the beam within one line shows it wrongly. There is no light pen.

A shift register of a 6522 only keeps its value. The paddles always read as not connected.

## Disks
There is no 1541 in here. The KERNAL's routines for the serial bus are answered by `disk.c`, as VICE does it with its
virtual drives. LOAD, OPEN and the directory work, for reading. A program with a fast loader of its own for the
drive's processor cannot load.

## ROMs
None is included. The app reads three files from `retro-go/bios/vic20`. Five bytes of the KERNAL's copy in memory
are changed for the disk.

## What is not there
Writing to disks and tapes, `.crt` and Mega-Cart files, large banked cartridges, paddles, the user port, printers.

## Tests
`tools/tests/vic20/build.sh` builds two PC programs. `check` needs no ROM files: it makes its own programs, disk, tape,
cartridge, save states and damaged files, and compares each instruction's cycles with the data sheet's. With a folder
that has the three ROM files it starts BASIC too. `run` runs a file without a window and writes pictures and sound.
`tools/tests/vic20/demo.py` writes a small cartridge and stand-ins for the ROM files, and `tools/lafvin/vic20_qemu.py`
runs the kit's app in Espressif's QEMU.
