# ZX Spectrum 48K and 128K for this firmware

Our own emulator, GPL-2.0 like the rest of the program; no code or table was taken from another one. It is a component
of its own inside the MSX's app (`fmsx`), which hands over to `fmsx/main/main_zx.c` when a Spectrum game is started.
Nothing in here knows of the MSX, and only two small parts come from elsewhere: the processor and the sound chip of
`retro-core/components/arcade`, the second through `components/msx/shared.c`. Taking the Spectrum out of the app means
moving this folder and `main_zx.c`, and compiling `shared.c` with them.

| File | What |
|---|---|
| `zx.c` | memory, picture, sound, keyboard, typing LOAD "", save states |
| `cpu.c` | the Z80 on this machine's bus: slow memory, ports, the trap in the ROM's tape routine |
| `tape.c` | TAP and TZX, as pulses or straight into memory |
| `snapshot.c` | SNA and Z80 files |

## Sources
- comp.sys.sinclair FAQ, *48K* and *128K ZX Spectrum reference*, *File formats*, *Z80 file format*
  (worldofspectrum.org/faq/reference): T-states of a frame, slow memory, border, ports, snapshots
- *TZX format*, revision 1.20 (worldofspectrum.net/TZXformat.html)
- Fuse, `spectrum.c` and `loader.c`, read for how it does two things: when a port that nothing answers shows what the
  video chip reads, and how to tell a tape loader from a game reading the keys (ten reads in a row, each within 500
  T-states, with register B one further)

## What is exact and what is not
A frame has the right number of T-states, interrupts last as long as they should, and the border changes to within
one byte of the picture. Memory shared with the video chip is slowed by its real pattern, but the core counts an
instruction's time at its end, so the place of the second and later accesses inside one is an estimate. The picture is
drawn line by line, as the beam starts each. Programs that change colours within a line will not look right. Port
addresses in slow memory are not slowed further, and "snow" is not there.

The processor passes z80test 1.2a's `z80doc`, 160 of 160: every register and every documented flag as on a real 48K.
Of `z80full`, 152 pass. The other eight are bits 3 and 5 of the flags, which no manual names: after SCF and CCF on a Zilog
chip (ours does as NEC's), and after a block instruction that writes over itself.

## ROMs
None is included. The app reads `48.rom` and `128.rom` (or `128-0.rom` and `128-1.rom`) from `retro-go/bios/zx`. Three
bytes at 056Ch of the copy in memory are changed, so that a standard tape block loads at once.

## What is not there
The 16K, +2A, +3 and their disks (their snapshots run as a 128K), Pentagon timing, CSW and "generalized data" blocks in
TZX files, saving to tape, Interface 1, Multiface, other joysticks than those in the guide.

## Tests
`tools/tests/zx/build.sh` builds two PC programs. Both need the ROM files. `check` makes its own tapes (five kinds),
snapshots, save states and damaged files; `run` runs a file without a window and writes pictures and sound.
`tools/tests/zx/demo_tape.py` writes a small test program, and `tools/lafvin/zx_qemu.py` runs the kit's app in
Espressif's QEMU.
