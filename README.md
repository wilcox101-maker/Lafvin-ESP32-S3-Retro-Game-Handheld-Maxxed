# Retro-Go ReMaxxed

Better firmware for the [LAFVIN Retro Game Kit](https://lafvin-retro-game-kit.readthedocs.io/en/latest/): an ESP32-S3
N16R8 dev board on LAFVIN's game hub, with a 2.4" 320x240 screen, TF card, speaker and ten buttons.

It is a fork of [Retro-Go](https://github.com/ducalex/retro-go) by ducalex, which is also what the kit ships with:
LAFVIN's [own source](https://github.com/lafvintech/LAFVIN-Retro-Game-Kit/tree/dev) is Retro-Go 1.46 with one pin file
changed. All emulators and the launcher are Retro-Go's work. This fork adds a build made for this board.

![The Neon grid look: a game list over an 80s sunset, and the Options box in the same colours](docs/lafvin/images/neon-grid.png)

> **Status: it runs on the kit.** One LAFVIN kit has run it since 2026-12-29. The table below says what worked there
> and what has no result yet; each check is a row in [`docs/lafvin/bench-sheet.md`](docs/lafvin/bench-sheet.md).
> There is no ready-made download yet: you build the image yourself. Back up the stock firmware before flashing; the
> commands are in the [board page](components/retro-go/targets/lafvin-retro-game/docs/README.md#build-and-flash).

Not affiliated with LAFVIN, with the Retro-Go project or with other products of a similar name, such as My Arcade's
Gamestation Retro Go. The names say what this fits and where it comes from.

## Stock firmware and this one

"Stock" is LAFVIN's published source (commit `ca031cf`, plain Retro-Go 1.46). "On the kit" is what the owner has seen
work on one kit, screen at 80 MHz, up to 2026-12-29. "No result yet" means built, not reported on hardware.

| | Stock | This firmware | On the kit |
|---|---|---|---|
| NES, SNES, Game Boy and Color, Game & Watch, Master System, Game Gear, Mega Drive, ColecoVision, PC Engine, Lynx, Doom, MSX | Yes | Yes; SNES and MSX run on new emulators | NES, SNES, Game Boy, Master System, Mega Drive and Doom tried, SNES only with the old emulator. Super Mario Bros. 3 runs at full speed; Doom looks and sounds right |
| Game Boy Advance | No | Yes, with OPTION and MENU as L and R ([guide](docs/lafvin/gba.md)) | Works. Speed depends on the game |
| Arcade tab, 53 games from your own sets | No | Yes ([games and guide](docs/lafvin/arcade.md)) | Pac-Man, Ms. Pac-Man, Time Pilot, Xevious, Phoenix, Rescue, Agent Super Bond and Minefield work. Most others have no result yet |
| Commodore 64, with your own ROM files | No | Yes, C64 tab with an on-screen keyboard ([guide](docs/lafvin/c64.md)) | A Frogger cartridge plays at full speed with every picture drawn |
| ZX Spectrum 48K and 128K: snapshots and tapes, with your own ROM files | No | Yes, Spectrum tab with an on-screen keyboard ([guide](docs/lafvin/zx.md)) | Not tried on the kit yet; runs on a PC and in the chip emulator |
| Commodore VIC-20: programs, cartridges, disks and tapes, with your own ROM files | No | Yes, VIC-20 tab with an on-screen keyboard ([guide](docs/lafvin/vic20.md)) | Not tried on the kit yet; runs on a PC and in the chip emulator |
| Pinball: Space Cadet from your own Windows files, with its music | No | Yes, Pinball tab ([guide](docs/lafvin/pinball.md)) | Works: full speed, sound and music |
| Pinball: the Full Tilt! version of Space Cadet, from your own `CADET.DAT` | No | Yes, Pinball tab | Not tried; a ball plays and scores on a PC |
| Pinball: Full Tilt! Dragon's Keep and Skulduggery, from your own files | No | Yes, Pinball tab ([guide](docs/lafvin/pinball.md)) | Both run at full speed with sound. Flippers and full games not reported yet |
| Pinball: Ultimate Pinball's Space Ranger, from your own files | No | Experimental ([notes](docs/lafvin/ultimate-pinball.md)) | Loads in about 42 seconds and plays at full speed |
| Pinball: Pinball Action (arcade), your own set | No | Yes, Arcade tab ([guide](docs/lafvin/arcade.md)) | No result yet; checked on a PC with test files |
| Tyrian, from the freeware data files | No | Yes, a native port in its own tab ([guide](docs/lafvin/tyrian.md)) | Works: full speed, sound, music and saving |
| Quake, run natively, from your own `pak0.pak` | No | Yes, Quake tab; an older install needs one USB flash first ([guide](docs/lafvin/quake.md)) | Two levels played at about 40 frames a second. Save, load, Save & Quit and Resume work. Quake's own save menu is not tried yet |
| PICO-8 carts, from your own files | No | Yes, PICO-8 tab ([guide](docs/lafvin/pico8.md)) | Not tried on the kit yet; three carts play in the chip emulator |
| Music tab: MP3 files from the card | No | Yes ([guide](docs/lafvin/music.md)) | Works |
| Video tab: films made for it by a PC tool | No | Yes ([guide](docs/lafvin/video.md)) | Not tried; plays on a PC |
| Pictures tab: JPG and PNG files, slide show | No | Yes ([guide](docs/lafvin/pictures.md)) | Not tried; works on a PC |
| Radio tab: MP3 internet radio over Wi-Fi | No | Yes ([guide](docs/lafvin/radio.md)) | Not tried; plays a test station on a PC |
| Menu looks | Classic, with themes from the card | Classic, Side wheel, Terminal and Neon grid, in every menu ([looks](docs/lafvin/looks.md)) | All four work |
| Screen saver | No | Yes, matches the look ([looks](docs/lafvin/looks.md#screen-saver)) | Works in all four looks |
| System page: memory, card space, chip temperature, app sizes | No | Yes, MENU > System ([guide](docs/lafvin/system.md)) | Not tried; works on a PC |
| Apps page: extra apps from outside the firmware | No | Yes ([guide](docs/lafvin/apps.md)) | Not tried; works in the chip emulator |
| Recovery page: firmware from the card, settings backup | Reset of the settings only | Yes, hold a button at RESET ([guide](docs/lafvin/recovery.md)) | Not tried; works in the chip emulator |
| Shut down that releases the card first | No | Yes ([looks](docs/lafvin/looks.md#shut-down)) | Works |
| Install an update from the card | No | Yes, MENU in the launcher | Works |
| Check for updates over Wi-Fi | Lists Retro-Go's releases | Lists this repository's releases (none published yet) | No result yet |
| Status light on the dev board's RGB LED | No: it only switches a plain LED pin | Yes, Options > LED options | Works |
| Cover pictures | Shown if on the card | The same, plus a PC tool that finds them ([guide](docs/lafvin/covers.md)) | Works |
| Screen link | 40 MHz | 40 MHz, or 80 MHz from MENU > Bench | 80 MHz gives a clean picture on this kit |
| TF card in SD 1-bit mode | No | Trial in MENU > Bench | The card did not answer; it went back to SPI as designed |
| Volume steps | 5% | 1% | No result yet |
| USB drive mode: the card shows up on a PC | No | Yes, MENU in the launcher | Up to 1.46-lafvin.19.1 a large copy can lose data without an error: compare it, or use a card reader. Repaired in 1.0.20-beta, not yet proven on the kit. After ejecting, press B to restart |
| USB gamepad for a PC | No | Yes, MENU in the launcher | No result yet |
| Sleep, Save & Sleep, sleep when idle | No | Yes, MENU wakes it | Works, in the game list and in a game |
| Bluetooth LE game controllers | No | Yes, off until switched on | Switched on, games still run. Untested with a real controller |
| Battery gauge (two resistors) | No | Build option | No result yet |

### Game Boy Advance

The emulator is gpSP, by Exophase and later contributors. What makes it quick enough for this chip is pjcau's
translator, which turns the game's ARM code into the ESP32-S3's own Xtensa code while it runs. Neither is this
project's work; the [GBA guide](docs/lafvin/gba.md#where-it-comes-from) gives every source and licence.

This build fits them to the kit:

- OPTION is L and MENU is R. Hold both for half a second to reach the menus.
- The picture starts scaled to fit when the screen runs at 80 MHz, and unscaled at 40 MHz.
- Games too big for the 3 MB memory cache are read from the card in pieces as they play.

Seen on the kit at 80 MHz, scaled to fit: Apotris "runs great"; Butano Fighter emulates 48 to 60 frames a second and
draws 20 to 30; Varooom 3D runs at about 72% speed.

### Screen at 80 MHz

MENU > Bench > Screen speed doubles the speed of the screen link. It is optional and off by default.

| | Full 320x240 picture |
|---|---|
| 40 MHz (stock, and the default here) | about 31 ms, calculated |
| 80 MHz | 16.5 ms, measured on the kit |

On the owner's kit the picture is clean, and Super Mario World went from a little slow to full speed. Both speeds are
beyond the ST7789V datasheet's rating, so another kit may show glitches. The first start at 80 MHz is a trial: if the
picture is wrong, switching off and on goes back to 40 MHz.

### Being built: 1.46-lafvin.19

The kit runs 1.46-lafvin.18. This is the plan for the next build. **Nothing in this list has run on the kit yet.**

| Change | State |
|---|---|
| Doom: a fix for a crash when the music changes | In the code |
| Doom: more stack memory left on large levels. On 1.46-lafvin.18 the margin was thin in a short play, without a crash | In the code |
| Quake: SELECT held with UP or DOWN looks up and down, a tap stays next weapon; time spent in the menu no longer counts in the Busy figure | In the code |
| Waking into a long loading game such as Quake: pressing MENU while it loads no longer shows "App unresponsive" in red, and holding it no longer stops the game | In the code |
| Game list: systems in groups, such as Nintendo, Sega and Pinball | In the code |
| Pictures tab for JPG and PNG files on the card | Draft |
| PICO-8 games | Just started; may come later |

## Screenshots

These are PC and emulator pictures made with this firmware's own code, not photos of the kit.

| Side wheel | Terminal |
|---|---|
| ![Side wheel: titles turn on the left, one large cover on the right](docs/lafvin/images/side-wheel.png) | ![Terminal: the game list as an eight-colour text screen](docs/lafvin/images/terminal.png) |

![Icons drawn for the added systems: Advance, Arcade and Pinball](docs/lafvin/images/console-icons-large.png)

| Space Cadet pinball | The Full Tilt! version |
|---|---|
| ![Space Cadet table at the kit's 320x240](docs/lafvin/images/pinball-space-cadet.png) | ![The Full Tilt! version of the table](docs/lafvin/images/pinball-full-tilt.png) |

![Game Boy Advance homebrew: Apotris, Butano Fighter and Varooom 3D](docs/lafvin/images/gba-homebrew.png)

![Arcade games on the Scramble board](docs/lafvin/images/arcade-scramble-board.png)

More: [looks and screen saver](docs/lafvin/looks.md), [System page](docs/lafvin/system.md), [arcade](docs/lafvin/arcade.md), [pinball](docs/lafvin/pinball.md),
[Game Boy Advance](docs/lafvin/gba.md), [Tyrian](docs/lafvin/tyrian.md), [Commodore 64](docs/lafvin/c64.md), [ZX Spectrum](docs/lafvin/zx.md), [VIC-20](docs/lafvin/vic20.md). Games shown belong to their owners; none are included here.

Everything about the board, the pins, the sources behind each change, and how to build and flash is in
[`components/retro-go/targets/lafvin-retro-game/docs/README.md`](components/retro-go/targets/lafvin-retro-game/docs/README.md).
Retro-Go's own README is kept at [`docs/RETRO-GO-README.md`](docs/RETRO-GO-README.md).

## Build

    python rg_tool.py --target lafvin-retro-game release

Needs ESP-IDF 5.3 (built with v5.3.2).

## Licence and credit

**Free of charge only: do not sell this firmware, or a device with it installed.** This project's own code is GPL-2.0,
the same as Retro-Go ([`COPYING`](COPYING)), but some of the launcher's pictures do not allow
commercial use. Every part, its licence and what is
still open: [`docs/lafvin/licences.md`](docs/lafvin/licences.md).

Retro-Go is by ducalex and its contributors; each emulator keeps its own authors and licence. The LAFVIN board build is by
`wilcox101-maker`. The arcade boards follow [MAME](https://github.com/mamedev/mame)'s drivers, Game Boy Advance is
gpSP with pjcau's Xtensa translator, pinball is Andrey Muzychenko's Space Cadet decompilation, Tyrian is OpenTyrian,
MP3 decoding is lieff's minimp3, SNES is angelo_wf's LakeSnes with work by snesrev and
the snes-retro-go-sd project, and MSX is written for this project; the guides give each source and licence.

No games are included and none will be. ColecoVision games need your own copy of the console's BIOS on the card, as
`retro-go/bios/coleco.rom`. Console and game names are their owners' trademarks and only say what the
firmware works with.
