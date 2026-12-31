# Test ReMaxxed on your kit

Retro-Go ReMaxxed is a beta that has run on **one** LAFVIN Retro Game Kit. A second kit that works, or fails, tells us more than
another week on the first one. The quick test takes about 30 minutes with the backup. Do as much of the rest as you like.

It is free of charge only, has no warranty, and comes without games or BIOS files. It is not connected with LAFVIN or the Retro-Go project.

## Is it for your kit?

Only the **LAFVIN Retro Game Kit**: an ESP32-S3 N16R8 board (16 MB flash, 8 MB PSRAM) on LAFVIN's game hub, with a 2.4" 320x240
SPI screen, a TF card module and ten buttons. Other ESP32 handhelds use other pins, so please don't flash it there.

## 1. Back up first

You need a PC with Python and a data cable in the socket marked **UART** (some boards say COM). LAFVIN's guide has you
install the CP210X driver first ([their page](https://lafvin-retro-game-kit.readthedocs.io/en/latest/firmware.html)).

1. Copy everything on the TF card to a folder on your PC.
2. Save the stock firmware. Replace `COMx` with your port:

       python -m pip install esptool
       esptool --chip esp32s3 --port COMx read-flash 0 0x1000000 lafvin-stock-backup.bin

3. Check that the file is exactly 16,777,216 bytes. If it isn't, run the command again before you go on.
4. Also keep the firmware file from LAFVIN's own download, as a second way back.

Keep the backup to yourself. It holds LAFVIN's firmware, and may hold your settings.

## 2. Install

Download the newest `remaxxed-...-beta.img` from the
[releases page](https://github.com/wilcox101-maker/Lafvin-ESP32-S3-Retro-Game-Handheld-Maxxed/releases), then:

    esptool --chip esp32s3 --port COMx write-flash 0x0 remaxxed-1.0.21-beta.img

Use the name of the file you downloaded. Games stay on the card. The card must be FAT32.

## 3. Go back to stock

    esptool --chip esp32s3 --port COMx write-flash 0x0 lafvin-stock-backup.bin

This writes your own copy back over the whole flash. **It has not been tried on the first kit yet**, so a report about it is
welcome. If your copy doesn't start, flash LAFVIN's own file the way their guide shows.

## 4. Quick test

- [ ] The kit starts and shows the list of systems
- [ ] The picture is clean: no stripes, wrong colours or missing edge
- [ ] All ten buttons work
- [ ] There is sound, without crackling
- [ ] One game starts, saves, and loads again
- [ ] MENU > Sleep, then MENU wakes it
- [ ] MENU > Shut down, then RESET starts it again

Use your own games or free homebrew. Leave the screen speed and card mode as they are for this part.

## 5. Not tried on any kit yet

Pick what you have the parts or files for.

| Test | What should happen |
|---|---|
| Wi-Fi with a wrong password, then with a network that is switched off | The message says what is wrong and what to do |
| A Bluetooth **LE** game controller (Options > Bluetooth pad) | It pairs, asks for each button in turn, and works in a game. Classic Bluetooth pads can't work with this chip |
| Game Boy Color, PC Engine, Lynx, Game & Watch or ColecoVision | A game starts and plays at full speed with sound. ColecoVision needs your own `coleco.rom` |
| An arcade game from the [arcade guide](https://github.com/wilcox101-maker/Lafvin-ESP32-S3-Retro-Game-Handheld-Maxxed/blob/main/docs/lafvin/arcade.md#games). Not needed: Pac-Man, Ms. Pac-Man, Time Pilot, Xevious, Phoenix, Rescue, Agent Super Bond, Minefield | It starts, the picture is the right way up, and it sounds right |
| MENU > USB gamepad, cable in the socket marked USB | The PC sees a game controller |
| Going back to stock (part 3) | LAFVIN's menu is back |

Please **don't** install an update while the card is in an SD mode, and don't try SD 1-bit at 40 MHz. Neither has been tried.

## 6. Report

[Open an issue](https://github.com/wilcox101-maker/Lafvin-ESP32-S3-Retro-Game-Handheld-Maxxed/issues/new/choose). "It all worked"
is a useful report too. Please say:

- the version (MENU > About) and where and when you bought the kit
- what you tried, what worked and what didn't
- for a fault: what you pressed just before it, whether it happens again, and a photo if it shows on the screen
- the size and make of your TF card

After a crash there may be a file `crash.log` in the top folder of the card. Attach it if it is there.

**Don't attach** games, BIOS files, your stock backup, `retro-go/config` or `retro-go/settings-backup.bin`. The last two can hold your Wi-Fi
password in readable form.
