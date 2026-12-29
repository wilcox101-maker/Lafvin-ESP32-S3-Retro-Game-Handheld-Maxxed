# LAFVIN ESP32-S3 Retro Game Handheld, Maxxed

Better firmware for the [LAFVIN Retro Game Kit](https://lafvin-retro-game-kit.readthedocs.io/en/latest/): an ESP32-S3
N16R8 dev board on LAFVIN's game hub, with a 2.4" 320x240 screen, TF card, speaker and ten buttons.

It is a fork of [Retro-Go](https://github.com/ducalex/retro-go) by ducalex, which is also what the kit ships with:
LAFVIN's [own source](https://github.com/lafvintech/LAFVIN-Retro-Game-Kit/tree/dev) is Retro-Go 1.46 with one pin file
changed. All emulators and the launcher are Retro-Go's work. This fork adds a build made for this board.

> **Status: it builds. It has not been run on the kit yet.** Every feature below is untested on hardware until the
> bench sheet in [`docs/lafvin/bench-sheet.md`](docs/lafvin/bench-sheet.md) says otherwise. Back up the stock firmware
> before flashing; the commands are in the board page.

Not affiliated with LAFVIN or with the Retro-Go project. Their names say what this fits and where it comes from.

## What it adds to the stock firmware

| Feature | Where |
|---|---|
| USB drive mode: the TF card appears on a PC through the port marked USB | MENU in the launcher |
| USB gamepad mode: the console is a gamepad for a PC | MENU in the launcher |
| Sleep, with MENU to wake; Save & Sleep inside a game; optional sleep after idle | MENU, game menu, Options |
| Status light on the dev board's RGB LED | Options > LED options |
| Updates from a `.img` on the card, or from this repository's releases over Wi-Fi | MENU in the launcher |
| Bluetooth LE game controllers (off until switched on) | Options > Bluetooth pad |
| Arcade tab: Pac-Man, Ms. Pac-Man, Pac-Man Plus, Crush Roller, Eyes, Mr. TNT, Lizard Wizard, Ponpoko, Dream Shopper, Van-Van Car, Galaga, Dig Dug, Frogger, Scramble, The End, Super Cobra, Tazz-Mania, Lost Tomb, Anteater, Turtles, Amidar, Galaxian, Moon Cresta, Jump Bug, 1942, Pinball Action, Donkey Kong from your own sets ([`docs/lafvin/arcade.md`](docs/lafvin/arcade.md)) | Launcher |
| Pinball tab: 3D Pinball Space Cadet from your own Windows data files ([`docs/lafvin/pinball.md`](docs/lafvin/pinball.md)) | Launcher |
| Bench trials: screen at 80 MHz, card in SD 1-bit mode, with a speed test | MENU > Bench |
| Optional battery gauge (two resistors) | build option |
| Game Boy Advance games (gpSP with an ARM to Xtensa translator), with OPTION and MENU as L and R: [`docs/lafvin/gba.md`](docs/lafvin/gba.md) | `roms/gba` on the card |
| Cover pictures for your games, found by a PC tool (`tools/lafvin/get_covers.py`): [`docs/lafvin/covers.md`](docs/lafvin/covers.md) | `romart/` on the card |
| Larger memory cache, larger app partitions for the 16 MB flash | built in |

Everything about the board, the pins, the sources behind each change, and how to build and flash is in
[`components/retro-go/targets/lafvin-retro-game/docs/README.md`](components/retro-go/targets/lafvin-retro-game/docs/README.md).
Retro-Go's own README is kept at [`docs/RETRO-GO-README.md`](docs/RETRO-GO-README.md).

## Build

    python rg_tool.py --target lafvin-retro-game release

Needs ESP-IDF 5.3 (built with v5.3.2).

## Licence and credit

GPL-2.0, the same as Retro-Go: see [`COPYING`](COPYING). Retro-Go is by ducalex and its contributors; each emulator
keeps its own authors and licence, listed in Retro-Go's README. The LAFVIN board build is by `wilcox101-maker`.
ROMs and BIOS files are not included and never will be.
