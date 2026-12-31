# Tyrian

The **Tyrian** tab plays Tyrian 2.1, the 1995 vertical shooter by Eclipse Software and Epic MegaGames, as a native
game: no emulator is involved. The engine is [OpenTyrian](https://github.com/opentyrian/opentyrian), the open-source
version written from the game's own source code. It shares the `prboom-go` app with Doom, so it needs no partition of
its own and can be installed with a normal update from the card.

> **Status: runs on the kit.** On the owner's kit (2026-12-29, image 1.46-lafvin.16) it "looks good" and plays at full
> speed, 35 pictures a second, with the processor 52% busy. Its music, shots and saving work there too. Bench row 116
> in [`bench-sheet.md`](bench-sheet.md).

![Tyrian's demo and the menu that the MENU button opens, from the PC and chip emulator tests](images/tyrian.png)

On the kit the menu also has Sleep and Shut down.

## What you need

The game's data files, version 2.1. They are freeware; OpenTyrian's own page points to
[tyrian21.zip](https://camanis.net/tyrian/tyrian21.zip) (about 11 MB unpacked). They are **not** in this repository.

1. Unpack the zip and copy all its files into the card's `roms/tyrian` folder. Subfolders and `.exe` files aren't needed.
2. In the Tyrian tab, pick `tyrian.hdt`.

If the files are missing, the game says so and goes back to the launcher.

## Buttons

| Button | In play | In Tyrian's menus |
|---|---|---|
| D-pad | Fly | Move, change a setting |
| A | Fire | Choose |
| B | Change the rear gun's mode | Back |
| SELECT | Left sidekick | |
| START | Right sidekick | |
| MENU | Our menu: Continue, Tyrian menu, Pause, Options, About, Shut down, Quit | The same |
| OPTION | Options: screen, volume, and Music and Effects under Emulator options | The same |

**Tyrian menu** opens the game's own menu during a level (ESC on a PC): detail, game speed, leave the level. On the title
screen, B leaves the game.

The game's own texts name keyboard keys. The firmware changes the ones you meet to the kit's buttons as it reads them:
"Press ESC to exit" is shown as "Press B to exit".

## Saves

Games are saved in the ship menu between levels (Options, then Save), and high scores are kept by the game. Both ask
for a name on the firmware's on-screen keyboard. The files are in `retro-go/saves/tyrian` on the card, in the same
format as on a PC. There is no save state at any moment as the emulators have.

## How it fits

- **Flash:** the shared app grows by about 195 KB, to 1.37 of its 2 MB.
- **Fast memory:** 1.6 KB more is always in use; the rest is taken only when Tyrian starts.
- **External memory:** Tyrian's own variables take 607 KB. When Doom is started instead, that memory is handed to
  Doom, so it loses nothing it can use.
- **Picture:** the engine draws 320x200 in 256 colours, 35 pictures a second; one core draws, the other sends the
  picture and makes the sound. The kit's 240 lines leave a bar of 20 lines above and below, or use Options > Scaling.
- **Music:** OpenTyrian computes the AdLib chip in double precision, which this chip has no hardware for. Doom's
  whole-number version of the same sound chip is already in the app, so Tyrian plays through that. Five tunes were
  compared with the original on a PC: same level, and the strongest note is the same in 97 to 100% of the slices.

## Not there

- Two players at one keyboard, network play, and joystick and keyboard set-up (the entries in the ship menu do nothing
  useful on the kit).
- Other versions' data files: OpenTyrian asks for those of Tyrian 2.0 or 2.1, not Tyrian 2000's.

## Checks

- PC: `tools/tests/tyrian/build_pc.sh` builds the same port in a window, with the compiler's memory checks on. Title,
  new game, first level, demo, menus, pause, saving with a typed name, loading after a restart, and leaving were tried by hand.
- Chip emulator: `tools/lafvin/tyrian_qemu.sh` starts Tyrian or Doom in Espressif's QEMU; Tyrian plays the first level
  by itself. The first run found a crash that a PC cannot show: loading a level needed 76 KB of stack.

Source, licence and the list of changes:
[`prboom-go/components/opentyrian/README.md`](../../prboom-go/components/opentyrian/README.md).
