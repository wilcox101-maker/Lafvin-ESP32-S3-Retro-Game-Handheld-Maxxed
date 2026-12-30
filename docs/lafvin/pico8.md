# PICO-8

The **PICO-8** tab (in the group Others) plays carts made for [PICO-8](https://www.lexaloffle.com/pico-8.php),
Lexaloffle's fantasy console: small games of 128x128 pixels and 16 colours. The player is
[femto8](https://github.com/benbaker76/femto8), an open-source one, with a sound part written for this firmware. It
is not PICO-8 itself, has no editor, and is not connected with Lexaloffle.

> **Status: no cart has played on the kit yet.** In 1.46-lafvin.19 every cart stops at the hourglass: the kit had no
> free piece of fast memory large enough for the game's stack. The build after it has the fix, tested only in the chip
> emulator with the kit's amount of free memory. It passes femto8's 34 test carts on a PC. How fast heavy carts run,
> and how close the sound comes, is open.

![The PICO-8 tab in the launcher, and femto8's own "bricks" cart with PICO-8's pause menu, from the PC and chip emulator tests](images/pico8.png)

## What you need

Your own carts, in the card's `roms/pico8` folder (subfolders work). None are included, and the kit doesn't download
any: a cart belongs to its author.

| File | What it is |
|---|---|
| `game.p8.png` | A cart saved as a picture. The launcher shows it as the cover |
| `game.p8` | A cart as text. Has no cover of its own; one can go in `romart/pico8` as `game.png` |

If you have both of a game, copy only the `.p8.png`; otherwise it is listed twice. Which kind a file is, is read from
its contents, so a picture cart with a `.p8` name plays too.

## Buttons

| Button | In play |
|---|---|
| D-pad | Move |
| A | O (the Z key on a PC) |
| B | X |
| START | PICO-8's pause menu: Continue, the cart's own entries, Restart, Quit |
| MENU | Our menu: Continue, Restart the cart, Options, About, Quit |
| OPTION | Options: screen, volume, and Buttons, which swaps O and X |

## Saves

A cart that keeps its progress or high scores does so in `retro-go/saves/pico8/cdata`, as on a PC. There is no save
state at any moment as the emulators have, and the cart files are never changed.

## Not there

- A second player, mouse and keyboard, and carts that need them.
- Loading carts from the internet, Splore, and the editor. A game in several carts can open the next one if all of
  them are in the same folder.
- Exact sound: instruments, effects, loops, the slides and the filters are there, but noise, reverb and dampening are
  approximations made from the manual and from published notes. They were not compared with a real PICO-8.

## How it fits

- **Flash:** it shares the `gwenesis` app with the Mega Drive, so it needs no partition of its own and can be installed
  with a normal update from the card. The app grows by about 200 KB, to 1.46 of its 2 MB.
- **Fast memory:** about 0.1 KB more is always in use. A cart's data goes into fast memory first, as far as 44 KB stay free.
  The game's stack is 24 KB in one piece. If that isn't there, a message says so and the launcher comes back.
- **External memory:** 25 KB is always taken; the rest, with up to 2 MB for the cart's own data, only when PICO-8 starts.
- **Picture:** a cart is drawn at its own 30 or 60 pictures a second. If the processor can't keep up, up to three
  drawings in a row are left out so that the game keeps its speed.
- **What to expect:** [pico-e32](https://github.com/teapotlaboratories/pico-e32), another player on the same chip,
  measured about 6 ms a picture for Celeste, of the 33 ms there are.

## Checks

- PC: `tools/tests/pico8/build_pc.sh` builds the same player in a window, with the compiler's memory checks on;
  `run_regression.sh` runs femto8's test carts through it, and `test_synth.sh` checks the sound's pitch, length and loops.
- Chip emulator: `tools/lafvin/pico8_qemu.sh` starts a cart or a Mega Drive game in Espressif's QEMU and presses
  buttons. It found a crash that a PC cannot show: very deeply nested calls ran past the end of the stack. Such
  a cart now stops with a message. The emulator starts with more free memory than the kit, so the script takes some
  away first: 96 KB stay, as on the kit. `FREE=44` tries it with less, and
  `PIECE=16 FREE=59` with the small pieces that a Bluetooth pad's radio can leave.

Source, licence and the list of changes: [`gwenesis/components/femto8/README.md`](../../gwenesis/components/femto8/README.md).
