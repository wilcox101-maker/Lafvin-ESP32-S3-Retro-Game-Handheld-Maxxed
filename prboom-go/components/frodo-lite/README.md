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
- `std::regex`, `std::format` and file streams are gone from the kit's build: 280 KB less flash.
