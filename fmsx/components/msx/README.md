# MSX and MSX2 for this firmware

Our own emulator, GPL-2.0 like the rest of the program. It replaces fMSX, whose licence does not allow it in the same
program as GPL code. It was written from the documents below; no code or table was taken from fMSX. The app around it
(`fmsx/main`) keeps the slot's old name, and `main_fmsx.c` is the old app, built only with `MSX_OLD_CORE=1`.

Save states made with fMSX cannot be loaded here: the app says so and leaves the file alone. When a new save would take
its place, the old one is renamed to `<name>.sav.fmsx`.

| File | What |
|---|---|
| `msx.c` | slots, ports, keyboard, clock chip, timing, sound mix, save states |
| `vdp.c` | video chip V9938: all screens, sprites, commands |
| `cart.c` | cartridges: the boards, a guess at which one, battery memory, Konami's SCC sound |
| `disk.c` | disks through the disk ROM's own driver entries, and a WD2793 for programs that use the chip |
| `shared.c` | the Z80 and the AY-3-8910 from `retro-core/components/arcade` |

## Sources
- Yamaha, *V9938 MSX-VIDEO Technical Data Book* (registers, commands, sprites, colours)
- ASCII, *MSX2 Technical Handbook* (slots, BIOS, keyboard matrix, clock chip, disk work area)
- The openMSX team's published measurements of V9938 memory timing (how long commands take), as text
- MSX Wiki, *MegaROM Mappers*, and Enen's notes on cartridge boards (bank addresses)
- BiFi's description of the SCC (registers, wave memory, period)
- Nextor's `drv.mac` (what a disk driver's entries are given and return)
- Western Digital, *WD2793* data sheet

openMSX's software list was used to check the guesses about boards, not copied: `cart.c` knows two games by checksum,
because nothing in them tells their board.

## BIOS
None is included. The app reads, from `retro-go/bios/msx`: `MSX2.ROM` with `MSX2EXT.ROM`, else `MSX.ROM`, else the free
C-BIOS (cartridges only). `DISK.ROM` is used when a disk is started.

## What is not there
FM sound (FM-PAC, MSX-MUSIC), MSX2+ and turbo R, MSX-DOS 2, a second cartridge, cassettes. Save states of the old
emulator cannot be read.

## Tests
`tools/tests/msx/build.sh` builds two PC programs: `check` needs no files, `run` runs a game without a window.
`tools/lafvin/msx_qemu.py` runs the kit's app in Espressif's QEMU. `MSX_OLD_CORE=1` builds the app with fMSX, to compare.
