# VIC-20 on the LAFVIN kit

A VIC-20 tab: programs, cartridges, disks and tapes. On the owner's kit (2026-12-31, first test image of 1.0.22) FREAX, Omega
Fury and Bomb Jack Revisited ran at full speed, 50 of 50 pictures with the processor 30 to 44% busy, and saving worked
(bench row 192). The setting "Arrows and A" and the taller picture came after that and have run on a PC only.

## What to put on the card

- Games in `roms/vic20`: `.prg`, `.d64`, `.tap`, `.t64`, and cartridges as `.prg`, `.a0`, `.b0`, `.20`, `.40`, `.60`,
  `.70`. Not zipped: `tools/lafvin/build_romset.py` unpacks a collection (folder `vic20`).
- Commodore's ROM files in `retro-go/bios/vic20`. They are not part of this firmware, and unlike the Spectrum's they may
  not be passed on. VICE, for one, comes with them; its own file names work as well:

| File | Size | VICE's name |
|---|---|---|
| `basic.rom` | 8192 | `basic` or `basic-901486-01.bin` |
| `kernal.rom` | 8192 | `kernal` or `kernal.901486-07.bin` |
| `chars.rom` | 4096 | `chargen` or `chargen-901460-03.bin` |

The KERNAL decides between the European machine (PAL, 50 Hz, `901486-07`) and the American one (NTSC, 60 Hz,
`901486-06`). Most games run on both. If one sits too far to the side or plays at the wrong speed, put the other
KERNAL in as `kernal.rom`.

A cartridge in two files, such as `game.20` and `game.a0` or `game-6000.prg` and `game-a000.prg`, needs both in the same
folder. Start either.

## Controls

The game starts by itself: no typing of LOAD and RUN.

| Button | In a game | With the keyboard open |
|---|---|---|
| D-pad | joystick, can be changed | moves over the keys |
| A | fire, can be changed | presses the key |
| B | SPACE, can be changed | closes the keyboard |
| START | F1, can be changed | nothing |
| SELECT | opens the keyboard | closes it |
| MENU, OPTION | Retro-Go's menus | the same |

On the keyboard SH (SHIFT), CT (CTRL) and C= stay down for the next key. ST is RUN/STOP, RS is RESTORE, HM is HOME, DL is
DEL, CR is RETURN; UP, DN, LF and RT are the cursor keys. SHIFT and a digit gives `! " # $ % & ' ( )`.

In OPTION, kept for each game:

- **Arrows and A**: the joystick, or keys for games that only know the keyboard: I, P and Shift (FREAX), W A S D and
  Space, or the cursor keys and Space.
- **START presses**, **B presses**: a function key, Space, Return, some digits and letters, Shift, Run/Stop, or up (to
  jump).
- **Fast tape** (on): while the tape turns, the VIC-20 runs as fast as the chip can, without sound and with one picture
  in ten. **Rewind tape**, **Change tape**: for games in several parts. **Change disk** likewise.
- **Memory**: the expansion. Auto goes by where a program loads: 1001h none, 0401h 3 KB, 1201h 24 KB (or one
  place earlier). Tapes and
  programs in machine code do not tell, so if a game stops or shows rubbish, try 3 KB, 8 KB or All. Counts from the next
  reset.

The picture fills the screen from the start, since a point of the VIC-20 is about one and a half times as wide as
it is high. Scaling in OPTION changes that. A game with more rows than usual,
such as Bomb Jack Revisited, is shown whole and slightly squeezed. Save states, screenshots and reset work as in the other tabs.

## Limits

Disks are read only, and a game with its own fast loader for the disk drive cannot load. Paddles, `.crt` files and
Mega-Cart are not supported. More in [the component's README](../../fmsx/components/vic20/README.md).

## Free games it was tried with

On a PC, with the European KERNAL: each starts by itself, answers to its controls and plays. They are not part of
this firmware; get them from their authors.

| Game | Memory | Controls | Licence |
|---|---|---|---|
| [Cavern Explorer](https://github.com/DarwinNE/vic20-cavern-exp) (disk, two parts) | none | joystick | GPL-3.0 |
| [FREAX](https://github.com/orac81/FREAX) | none | SPACE (B) starts; keys only: set Arrows and A to I P Shift | GPL-3.0 |
| [Quikman 2008](https://github.com/theflyingape/quikman2k8) | none | F7 starts (set START to F7); joystick | Artistic 2.0 |
| [Bomb Jack Revisited](https://ops.github.io/BJR/) (disk, many parts) | 8 KB | joystick, fire starts | GPL-3.0 |
| [Dino Eggs, Snakes, 10 Miles Runner](https://github.com/tomzox/vic20_games) | 8 KB | joystick; START brings you back in Snakes; Y or N after a game in Dino Eggs | BSD-2-Clause |
| [Enchanted Forest](https://github.com/AndyHOvine/EnchantedForest) | 8 KB | joystick | GPL-3.0 |
| [Omega Fury](https://github.com/theflyingape/omega-fury) | 16 KB | joystick | Artistic 2.0 |

## Speed

In QEMU, which counts instructions and not the waiting for memory, a frame of the test cartridge takes 3.4 ms, or about
5 ms with its picture, of the 20 ms there are. On the kit it was 6 to 9 ms in three games.

![The test cartridge in QEMU](images/vic20-qemu.png)
