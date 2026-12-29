# mg24quake

Quake for the ESP32-S3 from [recrof/Quake-ESP32S3](https://github.com/recrof/Quake-ESP32S3) (`b4c8c22`), which builds on
MG24Quake by Nicola Wrachien (next-hack) and id Software's WinQuake. GPL-2.0-or-later (`engine/COPYING`);
`port/printf.[ch]` by Marco Paland is MIT.

`engine/` is the port's `quake/` folder. Changed there, 2026-12-29:

- `host.c`, `host_cmd.c`: settings and savegames are written out to files on the card; a savegame carries the build that
  wrote it, and one from another build starts its level again instead of loading stray pointers.
- `menu.c`, `screen.c`: questions can be answered with A and B, and say so.
- `mathlib.h`: a plain division instead of `recip0.s` in QEMU test builds only.

`port/` takes the place of the port's `main/`. Taken over: `esp_printf.c`, `esp_parallel.*`, `esp_extmem.c` (settings and saves
moved from a flash partition to the card, worker task on core 1), and headers. New here: `qk_video.c`, `qk_audio.c`,
`qk_input.c`, `qk_system.c` (Retro-Go's screen, sound, buttons, saves and menus) and `qk_selftest.c`.

User guide, sources and test: [`docs/lafvin/quake.md`](../../../docs/lafvin/quake.md).
