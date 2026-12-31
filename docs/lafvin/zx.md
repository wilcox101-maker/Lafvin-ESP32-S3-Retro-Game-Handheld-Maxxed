# ZX Spectrum on the LAFVIN kit

A Spectrum tab for the 48K and the 128K: snapshots and tapes. On the owner's kit (2026-12-31, first test image
of 1.0.22) Log Chopper and others ran at full speed, 50 of 50 pictures with the processor 35% busy, and saving worked (bench
row 191).

## What to put on the card

- Games in `roms/zx`: `.z80`, `.sna`, `.tap`, `.tzx`. Not zipped: `tools/lafvin/build_romset.py` unpacks a collection
  (folder `zxspectrum` or `zx`). If you have the choice, take the `.z80`: it starts at once.
- The Spectrum's ROM files in `retro-go/bios/zx`. They are not part of this firmware:

| File | Size | For |
|---|---|---|
| `48.rom` | 16384 | 48K games |
| `128.rom` | 32768 | 128K games. Or its halves, `128-0.rom` and `128-1.rom`, 16384 each |

Amstrad, which owns them, allows the Spectrum's ROMs to be passed on free of charge as long as they are not changed
and its copyright is named. That is why they are easy to find: Debian and Ubuntu have them as the package
`spectrum-roms`, with the permission in it.

## Controls

The game starts by itself: no typing of LOAD "".

| Button | In a game | With the keyboard open |
|---|---|---|
| D-pad | joystick | moves over the keys |
| A | fire | presses the key |
| B | SPACE, can be changed | closes the keyboard |
| START | ENTER, can be changed | nothing |
| SELECT | opens the keyboard | closes it |
| MENU, OPTION | Retro-Go's menus | the same |

Many games ask at the start what to play with: choose **Kempston**, usually with a number key. CAP (Caps Shift) and SYM
(Symbol Shift) stay down for the next key; SYM and a key gives the blue sign beside it. DEL, BRK (Break), EDT (Edit),
LCK (Caps Lock), EXT (extended mode), GRA (graphics) and the arrows press both keys the 48K needs for them.

In OPTION, kept for each game:

- **Joystick**: Kempston, Sinclair 1 (keys 6 to 0), Sinclair 2 (1 to 5), Cursor (5 to 8 and 0), or keys: QAOP with Space
  or M, QZ IP with Space.
- **START presses**, **B presses**: Enter, Space, digits, some letters, a shift key, or up (to jump).
- **Fast tape** (on): ordinary tape blocks load at once. For the others, the Spectrum runs as fast as the chip can while
  a program listens to the tape, without sound and with one picture in ten. Off plays the tape's sound at normal speed;
  ordinary blocks still load at once.
- **Rewind tape**, **Change tape**: for games in several parts.
- **Machine**: for tapes. Auto takes the 128K when "128" is in the file's name, otherwise the 48K. Counts from the next
  reset. A snapshot says itself what it needs.

Save states, screenshots and reset work as in the other tabs.

## Limits

Games for the +3's disks and for the Russian Pentagon are not supported, though many Pentagon snapshots will run. A few
demos and newer games draw more than two colours in a character square by racing the beam; these may show wrong
colours. When a tape holds a block of a kind this firmware does not know, a message says so.

## Free games it was tried with

On a PC only: each starts by itself, answers to its controls and plays. They are not part of this firmware; get them from
their authors.

| Game | Machine and file | Controls | Licence |
|---|---|---|---|
| [Tetris](https://github.com/vadrov/tetris-zx-spectrum-z80-asm) | 48K, snapshot | asks for the keys at the start | MIT |
| [Log Chopper](https://github.com/derekfountain/zxlogchopper) | 48K, `.tap` | SPACE | GPL-3.0 |
| [No Future](https://github.com/EchoBeachUK/NoFuture) | 48K, `.tzx` with its own loader | J for Kempston, then S | GPL-3.0 |
| [No Future XL](https://github.com/EchoBeachUK/NoFutureXL) | 128K, `.tap` with its own loader | the same | GPL-3.0 |
| [Captain Drexx](https://github.com/HackerVBI/Captain-Drexx) | 128K with music, snapshot or `.tap` | set Joystick to QAOP with M; 1 to 4 pick a tower | GPL-3.0 |

## Speed

In QEMU, which counts instructions and not the waiting for memory, a frame takes 2.3 ms, or 3.4 ms with its picture, of
the 20 ms there are. On a kit it will be more; how much is what row 191 is for.

![The test program in QEMU](images/zx-qemu.png)

What it is made from, and how exact it is: [the component's README](../../fmsx/components/zx/README.md).
