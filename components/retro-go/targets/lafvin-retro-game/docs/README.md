# LAFVIN Retro Game Kit

- Status: **runs on the kit** (one kit, since 2026-12-29). What worked there and what has no result yet:
  [the table in the main README](../../../../../README.md#stock-firmware-and-this-one).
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
| **USB drive mode** (MENU > USB drive mode) | The TF card shows up on a PC through the port marked USB, so games are copied without removing the card | ESP-IDF `examples/peripherals/usb/device/tusb_msc`, `espressif/esp_tinyusb` 1.7.6 | works on the kit |
| **Sleep** (MENU > Sleep), MENU wakes | The kit has no power switch | ESP-IDF API guide, Sleep Modes, ext0 wake-up | works on the kit |
| Battery gauge, off by default | For a LiPo pack; needs two resistors | Retro-Go's ADC battery driver; ESP32-S3 datasheet pin table | builds with it off |
| Instruction cache 32 KB, data cache 64 KB | Fewer cache misses on PSRAM and flash; costs 32 KB of internal RAM | ESP-IDF iperf example for the S3; ESP-IDF `Kconfig.cache` | builds, speed not measured |
| ESP-IDF's own code built for speed (`-O2`) instead of size | 16 MB of flash, image is 8 MB with room to spare. The emulators were already `-O2`/`-O3`, so expect a small gain at best | build flags in each `CMakeLists.txt` | builds, speed not measured |
| App partitions 2 MB each (updater 1 MB) instead of 0.6-1 MB | Room for USB, Bluetooth and later features; the layout should not change again, because card updates refuse a different layout | `tools/mkfw.py` | emulator: boot loader accepts the table |
| Update check points at this repository, and updates install through a checked two-step write | Upstream's would list ducalex's releases, which are not builds for this kit | `launcher/main/updater.c`, `rg_update.c` | host test passes; both work on the kit |

Unchanged from stock unless a bench option is switched on: every pin, the screen start-up bytes, screen clock
(40 MHz), TF card on SPI at 20 MHz.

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

1. Plug a cable into the dev board's port marked **USB** (the other one, UART or COM, is for flashing and logs).
2. Press MENU in the launcher, choose **USB drive mode**, confirm.
3. The card appears on the PC. Copy files, then eject the drive on the PC. The console restarts by itself,
   or asks for B: Windows' "Safely remove" looks to it like a pulled cable. B also leaves without ejecting, after a warning.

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

## Updates

MENU > Install update from card lists the `.img` files in `retro-go/firmware`. MENU > Check for updates
fetches the release list of this repository over Wi-Fi and downloads into the same folder.

Before anything is written the image must pass four checks: Retro-Go footer, target name
`lafvin-retro-game`, CRC32 of the whole image, and a partition table identical to the one in the
console. Then the launcher refreshes the small `updater` app from the image and starts it; the updater
writes the other apps and reads each block back. The boot loader, the partition table, `nvs` and
`otadata` are never written, so a bad update cannot change how the kit starts. A layout change (new
partition sizes) therefore needs a cable and `esptool`, and the updater says so.

Over Wi-Fi the kit checks the server's certificate against ESP-IDF's list of root certificates, so only
the real GitHub can hand it a file (certificate dates are not checked, because the kit's clock may be wrong).
Pre-releases are in the list too, marked as such; drafts are not (GitHub shows them only to the owner).
The project name and the file name are never checked, only the target name.

Images from 1.0.20 beta on carry the owner's signature, and the kit checks it: a wrong one is refused, and one without a
signature is installed from the card only, after a question ([how](../../../../../docs/lafvin/signing.md)). Installing from the card
and over Wi-Fi both work on the kit.

## Bluetooth LE game controllers

Options > Bluetooth pad. The ESP32-S3 has Bluetooth LE only, so controllers that speak only Bluetooth
Classic cannot work; many current pads have an LE mode. One controller at a time. Pairing uses
"just works" bonding (the console cannot show or take a passkey) and the bond is kept in flash.

Directions come from the controller's hat switch, direction bits or left stick, read from its own
HID report descriptor. Buttons differ from maker to maker, so after pairing the console asks you to
press the pad button for A, B, SELECT, START, MENU and OPTION in turn. No table of products is built in.

Off by default: with it on, the Bluetooth controller takes internal memory that the emulators and Wi-Fi
also want, and the radio is shared with Wi-Fi. How much that costs is a bench question (rows 24, 25).
Never run against a real controller.

## A quieter speaker (hardware)

The amplifier is a MAX98357A. Its gain is set by the GAIN pin, read once at power-up (Analog Devices
MAX98357A datasheet, "Gain Selection"; the same table is on Adafruit's pinout page for its breakout):

| GAIN pin | Gain |
|---|---|
| 100 k to GND | 15 dB |
| GND | 12 dB |
| open (how LAFVIN ships it) | 9 dB |
| VDD | 6 dB |
| 100 k to VDD | 3 dB |

Bridging GAIN to the module's VCC pad takes 3 dB off; a 100 k resistor from GAIN to VCC takes 6 dB off.
Software volume (Options > Volume) works on top of that and costs resolution at low settings, which
is why the hardware change sounds cleaner for quiet play. The amplifier's shutdown pin (SD) is tied
high on LAFVIN's board, so it cannot be muted from a GPIO without cutting that trace; sleep here
does not power the amplifier down. Not measured on the kit: check with a meter that GAIN is really
open on your module before soldering.

## Bench options

MENU > Bench holds two trials and a speed test; `docs/lafvin/bench-sheet.md` rows 26 to 31 say what to
expect and what each rests on.

- **Screen speed 80 MHz.** Halves the time a full frame spends on the wire (30.7 ms to 15.4 ms). It is
  beyond the ST7789V datasheet (as is the stock 40 MHz). A trial lasts one start; you are asked whether
  to keep it, and switching off and on undoes it.
- **Card mode SD 1-bit.** Uses the same four wires with the SD protocol instead of SPI. If the card
  does not answer, the console goes back to SPI by itself and remembers that. It needs one power cut to start, because a
  card in SPI mode keeps to it until then. At 20 MHz it works on the kit; 40 MHz has not been tried.

## Build and flash

    python rg_tool.py --target lafvin-retro-game release

Built here with ESP-IDF v5.3.2. Back up the stock firmware first, then write the image at address 0, through the
port marked UART (some boards say COM):

    esptool --chip esp32s3 --port COM5 read-flash 0 0x1000000 lafvin-stock-backup.bin
    esptool --chip esp32s3 --port COM5 write-flash 0x0 remaxxed-1.0.21-beta.img

To go back: `write-flash 0x0 lafvin-stock-backup.bin`. Games and saves are on the TF card and are not touched.

## Checked without the board

- All six apps compile and the image packs (11 MB of 16 MB).
- Host tests pass: `tools/tests/test_update.c` (update checks and writes against a fake flash chip) and
  `tools/tests/test_hidpad.c` (controller report reading).
- In Espressif's QEMU (`esp32s3` machine) the boot loader starts, reads the partition table, verifies and loads the
  launcher. QEMU has no octal PSRAM, so it stops there; LAFVIN's stock build would stop at the same place.
- `docs/lafvin/bench-sheet.md` is the list of what to check on the kit, in order.

## Feature list

| # | Feature | State |
|---|---|---|
| 1 | Bench trials: screen at 80 MHz, TF card as 1-bit SD | in, MENU > Bench |
| 2 | Status light on the dev board's RGB LED | in, Options > LED options |
| 3 | Sleep after idle, Save & Sleep inside a game | in |
| 4 | Bluetooth LE game controllers | in, Options > Bluetooth pad |
| 5 | Second player | not started (needs per-emulator input work) |
| 6 | Headphone jack through an I2S DAC board | not started (hardware) |
| 7 | Quieter speaker | wiring note above |
| 8 | USB gamepad for a PC | in, MENU > USB gamepad |
| 9 | Updates from the card or from releases | in |
| 10 | Two consoles linked over Wi-Fi | not started |
