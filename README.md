# Retro-Go ReMaxxed

Better firmware for the [LAFVIN Retro Game Kit](https://lafvin-retro-game-kit.readthedocs.io/en/latest/): an ESP32-S3
N16R8 dev board on LAFVIN's game hub, with a 2.4" 320x240 screen, TF card, speaker and ten buttons.

![The Neon grid look: a game list over an 80s sunset, and the Options box in the same colours](docs/lafvin/images/neon-grid.png)

**[Download ReMaxxed v1.0.21 beta](https://github.com/wilcox101-maker/Lafvin-ESP32-S3-Retro-Game-Handheld-Maxxed/releases/tag/v1.0.21-beta)**
· [Install it](#install) · [Testers wanted](docs/lafvin/testing.md) · [What it plays](#what-it-plays) · [Extra apps](https://benchtested.dev/lafvin/)

- **It is a beta, tried on one kit.** Each table below says what ran there. "No result yet" means that it is built and nobody has
  reported it from hardware. **Do you own this kit? [Please test it](docs/lafvin/testing.md):** 30 minutes, and going back is covered.
- **No games and no BIOS files are included**, and none will be. You bring your own.
- **Free of charge only.** Do not sell this firmware, or a device with it installed ([why](#licence-and-credits)).
- It is a fork of [Retro-Go](https://github.com/ducalex/retro-go) by ducalex, which is also what the kit ships with. The launcher and
  most emulators are Retro-Go's work; this fork adds the build for this board and what is listed under [Compared with stock](#compared-with-stock).

Not affiliated with LAFVIN, with the Retro-Go project or with other products of a similar name, such as My Arcade's
Gamestation Retro Go. The names say what this fits and where it comes from.

## Contents

**Start here:** [Quick start](#quick-start) · [Install](#install) · [Update, or go back](#update-or-go-back) · [Buttons](#buttons)

**What is in it:** [What it plays](#what-it-plays) · [Media](#music-video-pictures-radio) · [Extra apps](#extra-apps) · [Menus and features](#menus-and-features)

**The card:** [Folders](#folders-on-the-card) · [BIOS and ROM files](#bios-and-rom-files) · [Saves](#saves) · [Copy files](#copy-files-to-the-card) · [Card modes and speed](#card-modes-and-speed)

**When something is wrong:** [Known limits](#known-limits) · [Recovery](#recovery)

**For makers:** [Compared with stock](#compared-with-stock) · [The board](#the-board) · [Build](#build) · [Licence and credits](#licence-and-credits)

## Quick start

1. Back up your card, and [the stock firmware](#from-the-stock-firmware-over-usb).
2. Install the firmware over USB once. Later updates come over Wi-Fi or from the card.
3. Put your games in the [folders](#folders-on-the-card) under `roms` on the card. The card must be FAT32.
4. Switch on. UP and DOWN choose a group, A opens it, A again starts a game. MENU has Sleep, Shut down and updates; OPTION has
   volume, brightness, looks and Wi-Fi.

## Install

| You have | Do this | On the kit |
|---|---|---|
| Stock firmware, or anything before 1.46-lafvin.17 | [Over USB](#from-the-stock-firmware-over-usb), once | Works |
| 1.46-lafvin.17 or newer | [From the card](#from-the-card) | Works |
| 1.0.20 beta or newer | [Over Wi-Fi](#over-wi-fi) | Works: 1.0.20 to 1.0.21 beta, and back |

Games, saves and settings stay in all three.

### From the stock firmware, over USB

You need a PC with Python and a cable in the dev board's socket marked **UART** (some boards say COM). Replace `COMx` with
the port your PC shows.

    python -m pip install esptool
    esptool --chip esp32s3 --port COMx read-flash 0 0x1000000 lafvin-stock-backup.bin
    esptool --chip esp32s3 --port COMx write-flash 0x0 remaxxed-1.0.21-beta.img

The second line saves the stock firmware. Keep that file: `write-flash 0x0 lafvin-stock-backup.bin` puts it back.

### From the card

1. Copy the `.img` file into `retro-go/firmware` on the card.
2. MENU > **Install update from card**, and pick the file.

### Over Wi-Fi

1. Options > Wi-Fi options: add your network under Manage networks, then switch Wi-Fi enable on. The kit needs a 2.4 GHz network.
2. MENU > **Check for updates**, pick a release, then its `.img` file. The kit downloads it to the card, checks it and installs it.

Before anything is written, the kit checks that the file is whole, is made for this kit and has the same flash layout. From
1.0.20 beta on it also checks the owner's signature: a wrong one is always refused, and an unsigned file, such as one you built
yourself, goes on from the card only, after a question ([how signing works](docs/lafvin/signing.md)).

Switch the card mode back to SPI (MENU > Bench > Card mode) before you install. Installing in the other modes has not been tried.

## Update, or go back

MENU > Check for updates lists all releases, older ones too. Going back from 1.0.21 to 1.0.20 beta over Wi-Fi worked on the kit, and
a SNES save made on the newer one still loaded. From the card, any `.img` from 1.46-lafvin.17 on can be put back; the kit says when
a file is older than what is installed. Older images need the USB cable, because the flash was laid out differently.

If the power goes in the middle of an install, switch on again: the installer carries on. This has run in the chip emulator only.

## Buttons

In the launcher:

| Button | Does |
|---|---|
| D-pad | Moves |
| A | Opens; on a game: Resume, New game, delete a save, Properties, Delete file |
| B | Back, to the systems page |
| START, SELECT | Next and previous system |
| MENU | Sleep, Shut down, USB drive mode, USB gamepad, System, updates, Bench, About, Reset settings |
| OPTION | Volume, brightness, looks, Wi-Fi, Bluetooth pad, auto sleep, light, clock, language |
| MENU held at power-on or RESET | [Recovery page](#recovery) |

In a game, MENU opens the game menu (save, load, reset, sleep, quit; its top line shows the speed) and OPTION the options
(scaling, speed, volume). Holding MENU ends a game that hangs.

Systems with more buttons than the kit:

| System | Buttons |
|---|---|
| SNES | A is B, B is Y, START is Start, SELECT is A. With MENU held: SELECT is X, B is L, A is R, START is Select. Three other layouts are under OPTION |
| Game Boy Advance | OPTION is L and MENU is R. Hold both for half a second to reach the menus |
| Arcade | SELECT puts in a coin, START starts. [Per game](docs/lafvin/arcade.md#controls) |
| Commodore 64 | SELECT opens a keyboard on the screen. [Joystick port and keys](docs/lafvin/c64.md#controls) |
| Pinball | D-pad left and A are the flippers, B is the plunger. [All](docs/lafvin/pinball.md#buttons) |
| Quake | A fires, B jumps, tap SELECT for the next weapon, hold SELECT to look, hold OPTION to step sideways. [All](docs/lafvin/quake.md#buttons) |
| Tyrian, PICO-8 | [Tyrian](docs/lafvin/tyrian.md#buttons), [PICO-8](docs/lafvin/pico8.md#buttons) |

## What it plays

"On the kit" is what the owner has seen on one kit, screen at 80 MHz, up to 2026-12-31.

| System | Folder in `roms` | Files | On the kit |
|---|---|---|---|
| NES, Famicom Disk System | `nes` | `.nes .fc .fds .nsf .zip` | Works. Super Mario Bros. 3 at full speed. Disk System: no result yet |
| Super Nintendo | `snes` | `.smc .sfc .zip` | Super Mario World, Zelda, Contra III and Gradius III at full speed with short dips; heavy scenes skip pictures. Zelda's sound is still a little scratchy |
| Game Boy, Game Boy Color | `gb`, `gbc` | `.gb .gbc .zip` | Game Boy works. Color: no result yet |
| Game Boy Advance | `gba` | `.gba .zip` | Works, speed depends on the game ([figures](#game-boy-advance)) |
| Game & Watch | `gw` | `.gw` | No result yet |
| Master System, SG-1000 | `sms` | `.sms .sg .zip` | Master System works |
| Game Gear | `gg` | `.gg .zip` | Works |
| Mega Drive | `md` | `.md .gen .bin .zip` | Works |
| ColecoVision | `col` | `.col .rom .zip` | No result yet |
| PC Engine | `pce` | `.pce .zip` | No result yet |
| Lynx | `lnx` | `.lnx .zip` | No result yet |
| Commodore 64 | `c64` | `.d64 .prg .t64 .tap .crt .g64 .x64` | A Frogger cartridge at full speed ([guide](docs/lafvin/c64.md)) |
| MSX, MSX2 | `msx` | `.rom .mx1 .mx2 .dsk` | Works |
| ZX Spectrum 48K, 128K (from 1.0.22) | `zx` | `.z80 .sna .tap .tzx` | Works at full speed, with saving ([guide](docs/lafvin/zx.md)) |
| VIC-20 (from 1.0.22) | `vic20` | `.prg .d64 .tap .t64 .a0 .b0 .20 .40 .60 .70` | Works at full speed, with saving ([guide](docs/lafvin/vic20.md)) |
| Arcade, 53 games | `arc` | `.zip` with the MAME name | Pac-Man, Ms. Pac-Man, Time Pilot, Xevious, Phoenix, Rescue, Agent Super Bond and Minefield work; most others have no result yet ([all games](docs/lafvin/arcade.md#games)) |
| PICO-8 | `pico8` | `.p8 .p8.png` | Celeste and X-Wing vs. Tie Fighter play with sound ([guide](docs/lafvin/pico8.md)) |

These are not emulated: the game's own engine runs on the chip, with your own data files.

| Game | Folder in `roms` | You bring | On the kit |
|---|---|---|---|
| Doom | `doom` | a `.wad` file | Works |
| Quake | `quake` | `pak0.pak`, [converted on a PC](docs/lafvin/quake.md#your-game-file) | Two levels at about 40 frames a second. Save, load, Save & Quit and Resume work. Quake's own save menu: no result yet |
| Tyrian | `tyrian` | the [freeware data files](docs/lafvin/tyrian.md#what-you-need) | Full speed, with sound, music and saving |
| Space Cadet pinball | `pin` | the files of the Windows game | Full speed, sound and music ([guide](docs/lafvin/pinball.md)) |
| Full Tilt! Dragon's Keep, Skulduggery | `pin/dragon`, `pin/pirates` | the files of the game | Full speed with sound. Dragon's Keep saves with the ball in play |
| Full Tilt! version of Space Cadet | `pin/fulltilt` | `CADET.DAT` and its `SOUND` folder | No result yet |
| Ultimate Pinball | `upb` | the files of the game | Experimental. Space Ranger loads in about 34 seconds and plays, but skips pictures ([notes](docs/lafvin/ultimate-pinball.md)) |

### Game Boy Advance

The emulator is gpSP, by Exophase and later contributors. What makes it quick enough for this chip is pjcau's
translator, which turns the game's ARM code into the ESP32-S3's own Xtensa code while it runs. Neither is this
project's work; the [GBA guide](docs/lafvin/gba.md#where-it-comes-from) gives every source and licence.

At 80 MHz, scaled to fit: Apotris "runs great"; Butano Fighter runs at 48 to 60 frames a second and draws 20 to 30; Varooom 3D
runs at about 72% speed. Games larger than 3 MB are read from the card in pieces as they play.

## Music, video, pictures, radio

| Tab | Put this on the card | On the kit |
|---|---|---|
| [Music](docs/lafvin/music.md) | MP3 files in `music` | Works, also with the volume above 100% |
| [Video](docs/lafvin/video.md) | Films in `video`, made by a [PC tool](docs/lafvin/video.md) | A test film with 20 pictures a second, none left out |
| [Pictures](docs/lafvin/pictures.md) | JPG and PNG files in `pictures` | Works, with zoom and slide show. Progressive JPEG can't be shown |
| [Radio](docs/lafvin/radio.md) | Nothing: **[Find stations]** fetches a list over Wi-Fi. Or your own `.m3u` in `radio` | Works. MP3 stations only |

Playing stops when you leave the tab.

## Extra apps

The [Apps page](docs/lafvin/apps.md) installs small programs over Wi-Fi that are not part of the firmware. The list is signed by the
owner, and the kit checks every download. All five have run on the kit.

| App | Version | What it does |
|---|---|---|
| [Desk clock](docs/lafvin/extra-apps.md#desk-clock) | 1.3 | Clock with three faces, alarm, timer, stopwatch. Rings only while it is open |
| [Book reader](docs/lafvin/extra-apps.md#book-reader) | 1.3 | EPUB and text files from `books`, and remembers the page |
| [Markdown notes](extras/markdown/README.md) | 1.3 | Reads and writes notes in `notes`, with boxes you can tick |
| [Save keeper](docs/lafvin/extra-apps.md#save-keeper) | 1.2 | Backs up saves on the card, and puts an old one back |
| Kit test | 1.2 | Checks buttons, screen, sound, card, memory, chip, Wi-Fi and light |

To add one: Apps > **[Refresh the list]**, choose it, Install. To offer your own: [Submit an app](docs/lafvin/submit-an-app.md).

## Menus and features

| Feature | Where | On the kit |
|---|---|---|
| Four looks: Side wheel, Terminal, Neon grid, Classic ([pictures](docs/lafvin/looks.md)) | Options > Theme | All four work |
| Systems in groups | B from a game list | Works |
| Screen saver that matches the look | Options > Launcher options | Works |
| Boot screen, off to 10 seconds | Options > Launcher options | Works |
| Cover pictures, with a [PC tool](docs/lafvin/covers.md) that finds them | Options > Launcher options > Preview | Works |
| [System page](docs/lafvin/system.md): memory, card, chip temperature, app sizes | MENU > System | Works |
| Sleep, Save & Sleep, auto sleep | MENU; Options > Auto sleep | Works. MENU wakes it |
| Shut down, which lets go of the card first | MENU > Shut down | Works |
| Status light on the dev board's RGB LED | Options > LED options | Works |
| Clock with time zones and summer time, set over Wi-Fi | Options > Show clock, Timezone | Works |
| Volume in 1% steps | Options > Volume | No result yet |
| Screen at 80 MHz | MENU > Bench > Screen speed | A clean picture on this kit |
| USB drive mode | MENU > USB drive mode | Works ([how](#copy-files-to-the-card)) |
| USB gamepad for a PC | MENU > USB gamepad | No result yet |
| Bluetooth LE game controllers | Options > Bluetooth pad, off at first | No result yet with a real controller. Classic Bluetooth pads can't work with this chip |
| Battery gauge | A [build option](components/retro-go/targets/lafvin-retro-game/docs/README.md#battery-gauge-optional) and two resistors | No result yet |

**Screen at 80 MHz.** A full picture takes 16.5 ms instead of about 31 (the first is measured, the second calculated), and Super Mario
World went from a little slow to full speed. Both 40 and 80 MHz are beyond the ST7789V datasheet's rating, so another kit may show
glitches. The first start at 80 MHz is a trial: if the picture is wrong, switch off and on to go back.

## Folders on the card

The card must be **FAT32**. The firmware can't read exFAT, which larger cards often come with. Formatting erases a card, so copy it first.

| Folder | What goes in it |
|---|---|
| `roms/<system>` | Games. Subfolders work |
| `romart/<system>` | Cover pictures: `<game>.png`, at most 160x168 |
| `music`, `video`, `pictures`, `radio` | [Media](#music-video-pictures-radio) |
| `books`, `notes` | For the Book reader and Markdown notes |
| `retro-go/bios` | [BIOS files](#bios-and-rom-files) |
| `retro-go/saves` | Saves, by system |
| `retro-go/firmware` | Firmware images. Keep one that worked |
| `retro-go/themes`, `retro-go/borders` | For the Classic look, and frames round the picture |
| `retro-go/apps`, `retro-go/app-data`, `retro-go/backups` | Installed apps, their settings, and Save keeper's copies |
| `retro-go/config` | Settings. `wifi.json` holds **your Wi-Fi password in readable form**, so never share this folder |

## BIOS and ROM files

They belong to their makers and are not included. Names are for the folder `retro-go/bios`.

| System | File | Needed? |
|---|---|---|
| ColecoVision | `coleco.rom` (8,192 bytes) | Yes |
| MSX | `msx/MSX2.ROM` and `msx/MSX2EXT.ROM`, or `msx/MSX.ROM` | Yes. The free C-BIOS works too, for cartridges only (`cbios_main_msx2.rom`, `cbios_sub.rom`, `cbios_logo_msx2.rom`) |
| MSX disks | `msx/DISK.ROM` | For `.dsk` files |
| ZX Spectrum | `zx/48.rom`, and `zx/128.rom` for 128K games | Yes |
| VIC-20 | `vic20/basic.rom`, `vic20/kernal.rom`, `vic20/chars.rom` | Yes |
| Commodore 64 | `c64/`: kernal, basic and char, found by a word in the name and the size ([list](docs/lafvin/c64.md#what-to-put-on-the-card)) | Yes. The free Open ROMs work for many games |
| Commodore 64 drive | `c64/`: 1541 (16,384 bytes) | Only for Exact drive and `.g64` disks |
| Famicom Disk System | `fds_bios.bin` | For `.fds` files |
| Game Boy Advance | `gba_bios.bin` | No, a free one is built in |
| Game Boy, Color | `gb_bios.bin`, `gbc_bios.bin` | No, only for the start logo (Emulator options > Enable BIOS) |

Arcade games need the MAME sets named in the [arcade guide](docs/lafvin/arcade.md#games). Game & Watch games must be packed with
[LCD-Game-Shrinker](https://github.com/bzhxx/LCD-Game-Shrinker).

## Saves

- The game menu has **Save & Continue**, **Save & Quit**, **Save & Sleep** and **Load game**, with several slots. A game's own battery saves are kept too.
- Quake, Dragon's Keep and Space Cadet save this way as well. Tyrian and PICO-8 carts only have their own saves.
- SNES saves made with 1.0.20 beta or newer survive updates. Save states from before the new SNES and MSX emulators can't be loaded; they stay
  on the card.
- A Quake save fits only the build that made it. After an update, loading it starts that level again with your weapons and health.
- Everything is in `retro-go/saves` on one card. Copy that folder to a PC now and then.

## Copy files to the card

| Way | How | On the kit |
|---|---|---|
| Card reader | MENU > Shut down, take the card out | Works |
| USB drive mode | Below | 201 files, 111 MB, came back without a difference. Writing ran at 484 KB/s |
| Wi-Fi | Options > Launcher options > File server, then open the kit's address (Options > Wi-Fi options) in a browser. It has no password: use it at home only | No result yet |

**USB drive mode:**

1. Put a cable in the socket marked **USB**, not UART.
2. MENU > USB drive mode. The card shows up as a drive on the PC.
3. When you are done, **eject** the drive on the PC.
4. If the kit doesn't restart by itself, press **B**. After Windows' "Safely remove" it always asks, because that looks to it like a
   pulled cable.

Builds up to 1.46-lafvin.19.1 could lose data in a large copy without an error. Update before you use it.

## Card modes and speed

MENU > Bench > Card mode. All figures are from one kit and one card, in KB/s. Since 1.0.21 the kit's speed test
also compares what it reads with what it wrote.

| Mode | Write | Read | State |
|---|---|---|---|
| SPI 20 MHz, the default | 407 to 497 | 876 to 1,023 | Works, no wrong data |
| SD 1-bit 20 MHz | 682 to 769 | 1,282 to 1,285 | A trial. Works, no wrong data |
| SD 1-bit 40 MHz | | | Not tried |

The lower SPI figures are from 1.0.21, the higher ones from builds two days older; why they differ is not known. SD mode only
starts after the card has lost its power once: unplug both USB cables when the kit asks. If the card doesn't answer, the kit goes back to SPI.

## Known limits

- One kit has run this. Another card, screen or board may behave differently.
- SNES: heavy scenes skip pictures, and Super FX games (Star Fox, Yoshi's Island) don't start.
- Game Boy Advance: large 3D games run below full speed.
- Arcade: only the sets listed in the guide, and most have not been tried on the kit.
- Bluetooth takes memory that games and Wi-Fi want too, and Quake has no room for it.
- The kit has no power switch and no clock that runs while it is off. Sleep and Shut down leave the screen's and amplifier's power on.
- A Wi-Fi message for a wrong password, a missing network or no internet has not been seen on the kit yet.
- Music and radio don't play in the background. No MP4: films need the PC tool.
- No headphone jack and no second player.

## Recovery

| What happened | What to do | Tried on the kit |
|---|---|---|
| A game hangs | Hold MENU until it goes back to the launcher, or press RESET | Yes |
| The launcher doesn't open, or a setting keeps you out | Hold MENU, press RESET, keep MENU held for a second. The **recovery page** can restore a firmware from the card, restore or reset the settings, or start the launcher | The page opens. Restoring from it: not yet |
| The launcher crashes at every start | After the third crash the recovery page opens by itself | Not yet |
| You want your settings back | MENU > System > A > **Back up settings** and **Restore settings**. The backup file holds your Wi-Fi password | Yes |
| Nothing starts at all | Flash the `.img` or your stock backup [over USB](#from-the-stock-firmware-over-usb) | Flashing: yes. Going back to stock: not yet |

More: [recovery guide](docs/lafvin/recovery.md).

## Compared with stock

"Stock" is LAFVIN's [published source](https://github.com/lafvintech/LAFVIN-Retro-Game-Kit/tree/dev) (commit `ca031cf`): Retro-Go 1.46 with one
pin file changed.

| | Stock | ReMaxxed |
|---|---|---|
| NES, SNES, Game Boy, Game & Watch, Sega 8 and 16 bit, ColecoVision, PC Engine, Lynx, Doom, MSX | Yes | Yes; SNES and MSX run on new emulators |
| Game Boy Advance, Commodore 64, Arcade, PICO-8 | No | Yes |
| Quake, Tyrian, pinball | No | Yes |
| Music, video, pictures, radio | No | Yes |
| Extra apps over Wi-Fi | No | Yes, signed |
| Menu looks | Classic, with themes from the card | Four, in every menu |
| Updates | Lists Retro-Go's releases | From the card, and signed over Wi-Fi |
| Recovery page | Resets the settings | Also firmware from the card and a settings backup |
| USB drive mode, USB gamepad, Bluetooth LE pads | No | Yes |
| Sleep, Shut down, screen saver | No | Yes |
| Screen link | 40 MHz | 40 MHz, or 80 from the menu |
| Volume steps | 5% | 1% |

## Screenshots

These are PC and emulator pictures made with this firmware's own code, not photos of the kit. The launcher and the apps are
shown as in 1.0.21 beta. The games in the lists are made up.

| Side wheel | Terminal |
|---|---|
| ![Side wheel: titles turn on the left, one large cover on the right](docs/lafvin/images/side-wheel.png) | ![Terminal: the game list as an eight-colour text screen](docs/lafvin/images/terminal.png) |

![The systems page in Side wheel, Terminal and Neon grid](docs/lafvin/images/systems-page.png)

![The Apps page in Classic, Side wheel, Terminal and Neon grid](docs/lafvin/images/apps-page.png)

| Space Cadet pinball | The Full Tilt! version |
|---|---|
| ![Space Cadet table at the kit's 320x240](docs/lafvin/images/pinball-space-cadet.png) | ![The Full Tilt! version of the table](docs/lafvin/images/pinball-full-tilt.png) |

![Game Boy Advance homebrew: Apotris, Butano Fighter and Varooom 3D](docs/lafvin/images/gba-homebrew.png)

![Arcade games on the Scramble board](docs/lafvin/images/arcade-scramble-board.png)

Games shown belong to their owners; none are included here.

## The board

ESP32-S3-WROOM-1 N16R8 (16 MB flash, 8 MB PSRAM), 2.4" ST7789 screen on SPI, TF card module, MAX98357 amplifier, ten buttons. Pins, sources
behind each change, and a note on a quieter speaker: [board page](components/retro-go/targets/lafvin-retro-game/docs/README.md).
Every check on the kit is a row in the [bench sheet](docs/lafvin/bench-sheet.md).

## Build

    python rg_tool.py --target lafvin-retro-game release

Needs ESP-IDF 5.3 (built with v5.3.2). The result is one `.img` file for all three ways to install. Images you build are
not signed, so install them over USB or from the card. More: [BUILDING.md](BUILDING.md), and Retro-Go's own README, kept at
[`docs/RETRO-GO-README.md`](docs/RETRO-GO-README.md).

## Licence and credits

**Free of charge only: do not sell this firmware, or a device with it installed.** This project's own code is GPL-2.0,
the same as Retro-Go ([`COPYING`](COPYING)), but some of the launcher's pictures do not allow commercial use. There is no
warranty. Every part, its licence and what is still open: [`docs/lafvin/licences.md`](docs/lafvin/licences.md). The licence texts come with each
release as `LICENCES.txt`.

| Part | By |
|---|---|
| Launcher and the original firmware | [Retro-Go](https://github.com/ducalex/retro-go), ducalex and contributors |
| NES, Game Boy, PC Engine | Nofrendo, gnuboy, PCE-GO |
| Master System, Game Gear, ColecoVision; Lynx; Game & Watch | SMS Plus; Handy; the Game & Watch emulator in Retro-Go |
| Mega Drive | Gwenesis, with the Musashi 68000 |
| SNES | angelo_wf's LakeSnes, with work by snesrev and the snes-retro-go-sd project |
| Game Boy Advance | gpSP by Exophase and later contributors, with pjcau's Xtensa translator |
| Commodore 64 | Frodo by Christian Bauer, ESP32-S3 port by TomaszOp |
| Doom, Quake, Tyrian | PrBoom; id Software's Quake as MG24Quake, with recrof's port; OpenTyrian |
| Pinball | Andrey Muzychenko's Space Cadet decompilation |
| PICO-8 | femto8 by benbaker76 |
| Arcade | written for this project, following [MAME](https://github.com/mamedev/mame)'s drivers |
| MSX, ZX Spectrum, VIC-20, Ultimate Pinball player, LAFVIN board build | written for this project |
| MP3 and JPEG decoding | lieff's minimp3, ChaN's TJpgDec |

The [guides](docs/lafvin) give each source and licence. Console and game names are their owners' trademarks and only say what the firmware works with.
