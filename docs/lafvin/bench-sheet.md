# Bench sheet: LAFVIN Retro Game Kit

Nothing here has been run on the kit yet. Each row names what the check rests on. Fill in Result and Date.

Before row 1: back up the stock firmware (`esptool --chip esp32s3 --port COMx read-flash 0 0x1000000 lafvin-stock-backup.bin`).
Use a TF card whose contents are backed up for rows 6-9.

| # | Check | Expect | Source basis | Result | Date |
|---|---|---|---|---|---|
| 1 | Flash the image at 0x0, power up | Launcher appears, picture upright, colours right | Pins and screen start-up bytes are LAFVIN's own (`ca031cf`) | | |
| 2 | Start a NES game | Sound from the speaker | Amplifier DIN = GPIO3 in LAFVIN's source; its guide says GPIO8. No sound: meter the DIN socket | | |
| 3 | Press every button in the launcher and a game | All ten respond | LAFVIN source and guide agree on all ten | | |
| 4 | Save, quit, resume a game | State returns | Unchanged Retro-Go | | |
| 5 | Serial log at boot (port COM, 115200) | PSRAM 8 MB found, no crash | Octal PSRAM settings are the stock ones | | |
| 6 | MENU > USB drive mode, cable in port USB | Drive appears on the PC within about 10 s | ESP-IDF `tusb_msc` example, esp_tinyusb 1.7.6 | | |
| 7 | Copy a 10 MB file to the drive and back, compare | Files identical; note the speed | same | | |
| 8 | Eject on the PC | Console says "Drive ejected" and restarts; card still mounts; files intact | `usbdrive.c` parks the USB task before esp_tinyusb's re-mount | | |
| 9 | Row 6 again with an **exFAT** card of no value, then eject | Card is **not** formatted: still exFAT on the PC | same; this is the guard against esp_tinyusb's format-on-failed-mount | | |
| 10 | MENU > USB gamepad | Windows "Set up USB game controllers" shows a pad; D-pad moves X/Y; six buttons light | TinyUSB stock gamepad report | | |
| 11 | Hold MENU two seconds in gamepad mode | Console restarts to the launcher | | | |
| 12 | MENU > Sleep | Screen dark; MENU wakes to the launcher | ESP-IDF Sleep Modes, ext0 on GPIO5 | | |
| 13 | Sleep current, USB meter in line | Note the figure | Not predicted: screen controller, amplifier and USB chip stay powered | | |
| 14 | In a game: MENU > Save & Sleep, then MENU | Game resumes at the same spot | Retro-Go sets resume boot flags on save | | |
| 15 | Options > Auto sleep 5 min, leave a game idle | Warning at 5 min; any key cancels; otherwise saves and sleeps | | | |
| 16 | Options > LED options > Disk activity on; load a game | RGB LED blinks blue while loading | DevKitC-1 LED on GPIO48 or 38; some clones need the "RGB" solder jumper closed | | |
| 17 | Put a firmware `.img` in `retro-go/firmware` on the card; MENU > Install update from card | Version shown, then "Update complete", launcher starts on the new version | `rg_update.c` checks footer, target, CRC32 and partition table before any write; host test `tools/tests/test_update.c` | | |
| 18 | Row 17 with a file renamed from another device's image, and with a cut-off copy | Both refused with a reason; nothing written | same | | |
| 19 | Row 17, pull power during "Writing", power up, install again | Launcher still starts (it is written last but one); second run completes | Equal blocks are skipped; boot loader and partition table are never written | | |
| 20 | Wi-Fi on; MENU > Check for updates (needs a published release in the fork) | Release list appears; download, then row 17's flow | Upstream `updater.c`; downloads are not authenticated beyond HTTPS, which upstream does not verify | | |
| 21 | Options > Bluetooth pad > On, then Pair a pad, with a Bluetooth LE controller in pairing mode | Controller listed by name; pairing ends in the button set-up | Bluetooth SIG HID over GATT Profile 1.0; ESP-IDF 5.3.2 NimBLE `blecent` example | | |
| 22 | Button set-up, then play a game with the pad | D-pad or left stick steers; assigned buttons work; handheld buttons still work | `rg_hidpad.c`, host test `tools/tests/test_hidpad.c` (descriptors written for the test, not from a product) | | |
| 23 | Switch the pad off and on during a game | Reconnects without pairing again, within a few seconds | Bond kept in NVS (`CONFIG_BT_NIMBLE_NVS_PERSIST`) | | |
| 24 | Pad connected, Wi-Fi file server on, play a game | Note stutter in sound or input, if any | Radio is shared (ESP-IDF "RF Coexistence"); not predicted | | |
| 25 | Serial log with Bluetooth pad on: free internal memory at launcher start, and in a Genesis game | Note both figures; no "out of memory" | NimBLE host memory is taken from PSRAM; the controller's is internal; not predicted | | |
| 26 | MENU > Bench > Run speed test, at 40 MHz | Note ms per frame (30.7 ms is the wire time for 320x240x16 at 40 MHz) and card KB/s | Arithmetic; measured by `bench_run_cb` | | |
| 27 | MENU > Bench > Screen speed > 80 MHz | Picture clean, colours right, no sparkle after 10 minutes warm; then keep it and repeat row 26 | **Outside the datasheet**: ST7789V v1.3 gives a 66 ns write cycle (15 MHz) and 15 ns pulse widths; stock already runs 40 MHz. ESP-IDF SPI Master: these pins go through the GPIO matrix. Other projects (TFT_eSPI, Retro-Go targets) run this panel family at 80 MHz. | | |
| 28 | Row 27 with a wrong picture | Switch off and on: back at 40 MHz without doing anything | A trial speed is used for one start only (`lcd_bus_speed_hz`) | | |
| 29 | MENU > Bench > Card mode > SD 1-bit 20 MHz | Either the card mounts and row 26 shows new figures, or "did not answer in SD mode, back on SPI" | SD Simplified Spec 7.1 (CS = DAT3, DI = CMD, DO = DAT0); ESP-IDF SDMMC host (any GPIO on ESP32-S3, pull-ups needed on CMD and DAT0). Unknown: whether LAFVIN's card module has series parts or a buffer that block the two-way CMD line. | | |
| 30 | If row 29 mounted: Card mode > SD 1-bit 40 MHz, row 26 again, then rows 6-8 | Mounts; USB drive mode still works; figures noted | same; high speed needs a card that supports it | | |
| 31 | After a failed row 29, without touching power | Card mounts on SPI. If it does not, switch off and on and note that here | A card that has entered SD mode may need a power cycle to return to SPI | | |
| 32 | Row 26 on the firmware before the card pull-up, then on this one, same card | Card read and write KB/s noted for both. Equal figures mean the card module already pulls the wire up and the change did nothing here | ESP-IDF 5.3.2 `sdspi_host.c`: `poll_busy(slot, 40, true)` runs before `cs_low`, and `spi_common.c` sets no pull on MISO. ESP-IDF issue 16909 and upstream Retro-Go issue 190 report the slow reads; 16909's reporter cured it with a pull-up on MISO | | |
| 33 | Only if row 32 is still slow (well under 300 KB/s read): build with `#define RG_STORAGE_SDSPI_HOLD_CS` in the target's `config.h`, row 26 again, then rows 6-8 and 29-31 | Faster, card still mounts, USB drive and card mode trials still work | Upstream's own cure for its issue 190 (card kept selected; the card is alone on its SPI bus here). Not on by default: untried with the USB drive and SD-mode trials | | |
| 34 | Play a game, switch off, delete that game's file on a PC, card back in, switch on. Also: pick it under Recently played | "File not found" with the file's name, OK returns to the launcher; no blue crash screen | `rg_system_init` checks the boot file before the emulator starts | | |
| 35 | Donkey Kong (Game Boy, 1994), own cartridge dump: pause in a level; finish a level | Pause screen and the score tally are drawn right | Window line counter per Pan Docs "Window"; host test `tools/tests/test_gb_window.c`. That this is what the game needs is inferred, not shown | | |
| 36 | A few other Game Boy games with a status bar or text box (window) | No picture differences from before | same | | |
| 37 | Own `pacman.zip` in `roms/arc`; open the Arcade tab and start it | Self-test, then the title screen, upright, colours right | `docs/lafvin/arcade.md`; picture checked against MAME 0.264 with made-up sets only (`tools/tests/arcade/compare.py`) | | |
| 38 | Row 37: SELECT, START, play a level; MENU > Save, switch off and on, resume | Coin and start work, stick steers, sounds play, game resumes | same; controls as in MAME `pacman.cpp` | | |
| 39 | Own `galaga.zip`: coin, start, play to the first challenge stage | Starts and plays; stars drift; **no explosion noise is expected** | Coin and control chip (51xx) written from MAME's notes, not checked against MAME | | |
| 40 | Own `digdug.zip` and `mspacman.zip` (with `pacman.zip`): coin, start, play | Both start and play | same | | |
| 41 | Rows 37, 39, 40 with the speed read-out on (Options > Debug or the serial log) | Note frames per second and skipped frames for each; 60 with none skipped is full speed | Not predicted: three Z80s for Galaga and Dig Dug | | |
| 42 | OPTION > Screen > Sideways, kit turned a quarter turn clockwise | Picture fills the height one pixel for one; pressing toward the top of the turned kit moves up | `arc_upright` checked against MAME's turned picture; the D-pad turn is by reasoning only | | |
| 43 | Flash the image with the `gbsp` partition over USB (the updater refuses a changed table), power up | Launcher appears; a Game Boy Advance tab shows once `roms/gba` holds a game | `docs/lafvin/gba.md`, Flash layout; `rg_update.c` compares the whole table | | |
| 44 | Start a GBA game of 3 MB or less; play two minutes; note how it plays and any speed figure the serial log prints | Picture right, unscaled in the middle of the screen; sound; speed noted (others measured 56 to 60 on the same chip with a faster screen link) | gpSP with the Xtensa translator, `docs/lafvin/gba.md`; QEMU runs there show it starts, not how fast | | |
| 45 | Same game: OPTION, MENU, then both held half a second | OPTION acts as L, MENU as R; holding both offers Game menu and Options | `gbsp/main/gbsp_shoulders.h`, host test `tools/tests/test_gba_shoulders.c` | | |
| 46 | Same game: Options > Scaling > Fit, then back to Off | Fit is larger and visibly slower (estimate: at most about 37 pictures a second at 40 MHz); Off is smoother | 320x213 x 2 bytes at 5 MB/s = 27 ms; 240x160 = 15.4 ms | | |
| 47 | A GBA game of 8 MB or more: play ten minutes, note pauses | Plays; short pauses when new areas load; count them | 3 MB ROM cache in 32 KB pages (`gbsp` log line "does not fit in the cache") | | |
| 48 | Save in a game, switch off and on; save state and load it | Both come back | gpSP save code, Retro-Go save states | | |
| 49 | Options > Emulator options > Fast CPU: Off, restart the game | Runs, far slower (others measured about 13) | interpreter fallback | | |
| 50 | Row 44 with MENU > Bench > screen at 80 MHz | GBA now starts scaled to fit (unless a scaling was picked by hand); speed noted; picture still clean | ST7789V write cycle, row 27 | | |
| 51 | Own `frogger.zip`: coin, start, cross the road and the river | Plays; tunes and jump sound; the river half has a blue background | `m_frogger.c` from MAME `galaxian.cpp`; picture and sound command checked against MAME 0.264 with made-up sets; the note timer of the sound board is not checked | | |
| 52 | Own `1942.zip`: coin, start, play the first stage; A fires, B loops | Plays; background scrolls smoothly; music and shots | `m_1942.c` from MAME `1942.cpp`; picture, interrupt lines and sound command checked against MAME 0.264 with made-up sets. Three layers and two CPUs: note the speed | | |
| 53 | Own `pbaction.zip` (set 1): coin, start; try D-pad left, A, B, D-pad up | Left and A work the flippers; note which of B and D-pad up serves the ball and which shakes | `m_pbaction.c` from MAME `pbaction.cpp`; picture, buttons and the sound timer chip checked against MAME 0.264 with made-up sets. Button names: the connector list at arcade-museum.com (not verified there) | | |
| 54 | Own `dkong.zip`: coin, start, climb the first screen; A jumps | Plays; tunes play; Mario's walk, jump and the barrel stomp make a sound each (say how close to the real thing) | `m_dkong.c` from MAME `dkong.cpp`; picture, sprite copy and the sound processor checked against MAME 0.264 with made-up sets. The three effect sounds are a simple model from the part values in MAME `dkong_a.cpp`, compared with nothing | | |
