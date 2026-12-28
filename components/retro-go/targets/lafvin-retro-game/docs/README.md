# LAFVIN Retro Game Kit

- Status: **builds; never flashed or run on the kit.** Everything below marked "not tested" needs the board.
- Board: LAFVIN Retro Game Hub with an ESP32-S3-WROOM-1 N16R8 dev board (16 MB flash, 8 MB octal PSRAM),
  2.4" ST7789 320x240 SPI screen, SPI TF card module, MAX98357 amplifier module, ten buttons.
- Refs: [LAFVIN's guide](https://lafvin-retro-game-kit.readthedocs.io/en/latest/) and
  [LAFVIN's firmware source](https://github.com/lafvintech/LAFVIN-Retro-Game-Kit/tree/dev) (commit `ca031cf`).

## What LAFVIN ships

LAFVIN's source is Retro-Go 1.46 (upstream commit `627ba845`) with one file changed: the pins in
`targets/esp32-s3-devkit/config.h`. A file-by-file diff, ignoring line endings, shows nothing else.
So the stock firmware is plain Retro-Go, and this target starts from the same pins.

## What this target changes

| Change | Why | Source | Tested |
|---|---|---|---|
| Own target, `lafvin-retro-game`, on upstream `4ced1206` (8 commits after 1.46) | The kit no longer borrows the generic dev-kit target; picks up upstream's early SPI chip-select fix | upstream log | builds |
| **USB drive mode** (MENU > USB drive mode) | The TF card shows up on a PC through the port marked USB, so games are copied without removing the card | ESP-IDF `examples/peripherals/usb/device/tusb_msc`, `espressif/esp_tinyusb` 1.7.6 | builds, not tested |
| **Sleep** (MENU > Sleep), MENU wakes | The kit has no power switch | ESP-IDF API guide, Sleep Modes, ext0 wake-up | builds, not tested |
| Battery gauge, off by default | For a LiPo pack; needs two resistors | Retro-Go's ADC battery driver; ESP32-S3 datasheet pin table | builds with it off |
| Instruction cache 32 KB, data cache 64 KB | Fewer cache misses on PSRAM and flash; costs 32 KB of internal RAM | ESP-IDF iperf example for the S3; ESP-IDF `Kconfig.cache` | builds, speed not measured |
| ESP-IDF's own code built for speed (`-O2`) instead of size | 16 MB of flash, image is 8 MB with room to spare. The emulators were already `-O2`/`-O3`, so expect a small gain at best | build flags in each `CMakeLists.txt` | builds, speed not measured |
| App partitions 1-2 MB each instead of 0.6-1 MB | Room for the launcher's USB code and later features | `tools/mkfw.py` | emulator: boot loader accepts the table |
| Upstream release check removed | It would report ducalex's releases, which are not builds for this kit | `launcher/main/updater.c` | builds |

Unchanged from stock on purpose: every pin, the screen start-up bytes, screen clock (40 MHz), TF card clock (20 MHz).
Raising either clock needs a bench test first.

## Pins

| Part | Signal | GPIO |
|---|---|---|
| Screen | BL / CS / DC / RES / SDA / SCL | 6 / 7 / 15 / 16 / 17 / 18 |
| TF card | CS / CLK / MOSI / MISO | 1 / 2 / 42 / 41 |
| Amplifier | BCLK / LRCLK / DIN | 9 / 10 / **3** |
| Buttons | Up / Down / Left / Right | 11 / 12 / 13 / 14 |
| Buttons | A / B / Start / Select / Menu / Option | 21 / 47 / 39 / 40 / 5 / 4 |
| Native USB | D- / D+ | 19 / 20 |

LAFVIN's guide and source agree on all of these except amplifier DIN: the guide's table says GPIO8, the source LAFVIN
builds its firmware from says GPIO3. This target follows the source. If there is no sound, check with a meter which
ESP32 pin the amplifier's DIN socket reaches, and change `RG_GPIO_SND_I2S_DATA`.

Not used by the kit: GPIO8 (if DIN is on 3), 38, 45, 46, 48, and 43/44 (serial console).

## USB drive mode

1. Plug a cable into the dev board's port marked **USB** (the other one, COM or UART, is for flashing and logs).
2. Press MENU in the launcher, choose **USB drive mode**, confirm.
3. The card appears on the PC. Copy files, then eject the drive on the PC. The console restarts by itself.
   B leaves without ejecting, after a warning.

How it stays safe: the firmware unmounts the card before the PC gets it, and always restarts afterwards, so the two
never use the card at once. esp_tinyusb 1.7 would otherwise re-mount the card after an eject and *format* it if it
found no FAT filesystem; `usbdrive.c` stops the USB task before that can run.

Expect roughly 0.5-1 MB/s: USB full speed and a 20 MHz SPI card link. Retro-Go's Wi-Fi file server is still there too.

## Sleep

MENU > Sleep puts the ESP32-S3 into deep sleep with the backlight held off. MENU wakes it, as a fresh start.
The screen controller, amplifier, USB serial chip and power LED stay powered, so this is a pause, not a power switch.
Current in sleep has not been measured.

## Battery gauge (optional)

Off by default. To use it: two 100 k resistors in series from the battery's + to GND, the midpoint to GPIO8,
100 nF from GPIO8 to GND; then uncomment `RG_LAFVIN_BATTERY` in `config.h` and rebuild. Only valid if GPIO8 is free
(see Pins). The percentage scale is 3.3 V empty to 4.2 V full and has not been calibrated.

## Build and flash

    python rg_tool.py --target lafvin-retro-game release

Built here with ESP-IDF v5.3.2. Back up the stock firmware first, then write the image at address 0, through the
port marked COM:

    esptool --chip esp32s3 --port COM5 read-flash 0 0x1000000 lafvin-stock-backup.bin
    esptool --chip esp32s3 --port COM5 write-flash 0x0 retro-go_1.46-lafvin.1_lafvin-retro-game.img

To go back: `write-flash 0x0 lafvin-stock-backup.bin`. Games and saves are on the TF card and are not touched.

## Checked without the board

- All five apps compile and the image packs (8.1 MB of 16 MB).
- In Espressif's QEMU (`esp32s3` machine) the boot loader starts, reads the partition table, verifies and loads the
  launcher. QEMU has no octal PSRAM, so it stops there; LAFVIN's stock build would stop at the same place.

## Possible features, ranked by value for effort

| # | Feature | Needs | Effort |
|---|---|---|---|
| 1 | Bench-test and tune: screen at 80 MHz, TF card as 1-bit SD instead of SPI (same four wires) for faster loading | the kit, an hour | small |
| 2 | Status light on the dev board's RGB LED (card activity, low battery) | which GPIO the LED is on (48 or 38, varies by board) | small |
| 3 | Sleep after idle, and sleep from inside a game with the game saved first | nothing | small |
| 4 | Bluetooth LE game controllers (Xbox, 8BitDo in BLE mode). The S3 has no classic Bluetooth, so PlayStation and Switch pads will not pair | a BLE stack in every app, about 100 KB of RAM | large |
| 5 | Second player, from a BLE pad or six more buttons on the free pins | #4 or wiring; per-emulator input work | medium |
| 6 | Headphone jack: an I2S DAC board (PCM5102 type) on the same three sound wires, with a jack switch | hardware | small code |
| 7 | Quieter speaker: the amplifier's GAIN pin is open (9 dB); tying it sets 3-15 dB. A cut trace on SD would allow a real mute | soldering on the hub | none |
| 8 | Play the console as a USB gamepad on a PC | nothing | medium |
| 9 | Over-the-air update of this build from its own releases | a public repo with releases | medium |
| 10 | Two consoles linked over Wi-Fi (Retro-Go has an unfinished netplay layer) | two kits | large |
