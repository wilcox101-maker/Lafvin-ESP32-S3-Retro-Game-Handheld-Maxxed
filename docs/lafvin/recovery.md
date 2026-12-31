# Recovery mode, firmware restore and settings backup

**State:** tried on a PC and in the chip emulator. On the kit the page opens, and the settings backup and restore on the
System page work (2026-12-30). Restoring firmware from this page and the crash count have not run there.

## Opening it

Hold a button, **MENU** for example, press RESET (or switch on) and keep the button held for a second. The page explains each entry under the list: first in
plain words, then the technical detail.

| Entry | What it does |
|---|---|
| Restore firmware | Installs a firmware file (`.img`) from `retro-go/firmware` on the card. Games, saves and settings stay |
| Restore settings | Brings back your backup, or undoes the last reset or restore. Shown when there is one |
| Reset all settings | Back to how the kit was at first. Asks first, and makes a backup before |
| Start the launcher | Leaves the page |

Only switching on and RESET open it. A game that hangs is ended by holding MENU too: that goes to the launcher, also
while the button is still down.

The page starts without your settings, so a bad setting can't keep you out.

## Restore firmware

Keep at least one `.img` that worked in `retro-go/firmware`. The list shows the version and the date from inside each file, newest
first, and says which one is installed now. A file for another device or a damaged one can't be chosen.

1. The whole file is checked before anything is written.
2. The installer app is refreshed first, then it writes the rest. A power cut in the middle does no harm: switch on again and
   it carries on where it was. If the file or the card is gone by then, it offers to choose another file.

**Signed files.** A firmware from the owner is signed ([how](signing.md)), and the kit says that it is genuine. A file with a wrong signature is
refused. One without a signature, such as one you built yourself, is installed from the card if you say yes; over Wi-Fi it is refused
and deleted. The kit also says when a file is older than the installed firmware.

## Settings backup

On the launcher's System page: **Back up settings** and **Restore settings**. The backup is one file,
`retro-go/settings-backup.bin`, with settings, favourites and the list of recent games. Copy it to a PC to keep it safe.

**Your Wi-Fi password is in that file**, readable for anyone who opens it. Don't post it or send it to anyone.

A reset or restore first keeps what was there in `retro-go/settings-undo.bin`. "Undo the last change" brings that back.

## When the kit no longer starts

| What is wrong | What happens |
|---|---|
| The launcher was only half written, or is damaged | The boot loader sees the wrong checksum and starts another app. Recovery mode works there too: hold a button at RESET, then Restore firmware |
| The launcher crashes at every start | After the third crash in a row the kit opens the recovery page by itself and says why. RESET and switching off don't count as crashes, and after 30 seconds of running the count starts again. "Try the launcher again" is there too |
| An app or game crashes | The kit shows the message and goes back to the launcher |
| The boot loader or the partition table is damaged | Only a USB cable helps. The installer never writes these two |

## For developers

- The page is `components/retro-go/rg_recovery.c`, part of every app; the backup's format is in `rg_backup.c`. The crash count
  (`__wrap_app_main` in `rg_system.c`) lives in memory that survives a restart of the chip but not a power cut.
- ESP-IDF's boot loader falls back to another app by itself (`bootloader_utility.c` in v5.3.2). Its own "factory reset" button would
  need a new boot loader, which can only be written over USB.
- Tests: `tools/tests/settings/run.sh` (backup, with a power cut after every write) and `tools/tests/recovery/run.sh` (the emulator:
  whole, signed, forged and interrupted restores, a damaged launcher, and one that crashes at every start).
