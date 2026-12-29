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
