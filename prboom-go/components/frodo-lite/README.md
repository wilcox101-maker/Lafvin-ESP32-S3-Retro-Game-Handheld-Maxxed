# frodo-lite

The C64 emulator: Frodo 4.5 "Lite" (one line at a time) by Christian Bauer, GPL-2 or later (`COPYING`), from its ESP32-S3
port by TomaszOp, `Esp32s3_c64Frodo` commit 09f1bb0 (2026-12-28), itself from `cebix/frodo4`.

Changed for this firmware:

- `esp32_platform.h` names the few things the core needs from its host; `../c64` provides them on the kit and
  `tools/tests/c64` on a PC. `Display_rg.cpp` takes the place of the port's display and `sysconfig.h` of its settings.
- `C64::EmulateFrame()` runs one picture and its sound, in eight slices, and returns: the host sets the pace. The port
  ran its own loop with a separate sound task.
- No ROMs are built in. The patches for the fast drive and the automatic start go only into Commodore's ROMs, told by
  the checksum of the patched places; other ROMs are left alone and `StartProgram()` starts the game.
- Saved states also hold the NMI line and the cycles borrowed from the next line, so a loaded game continues exactly.
- Ultimax cartridges: their upper ROM takes the KERNAL's place and is what the VIC sees at $3000 of every bank
  (CPU side as in `esp32cbm`'s memory table; VIC side: c64preservation.com, "Ultimax", has $F000 seen at $3000).
  Writes under the cartridge still reach RAM, which a real Ultimax does not have there.
- `C64::TapeLoading()` counts the tape pulses the program has noticed, and `SkipPicture()` leaves out drawing on lines
  without sprites: for loading tapes at more than the original speed.
- Speed: `SkipPicture()` is also used for frames that are late, the VIC draws a line in internal RAM and copies only the
  shown part (`VIEW_*`), the SID calculates in single precision, and its filter tables are in external RAM.
- `std::regex`, `std::format` and file streams are gone from the kit's build: 280 KB less flash.
