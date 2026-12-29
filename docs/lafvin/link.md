# Linking two kits by radio

State: the link logic runs on a PC with two emulated consoles and a simulated radio. **No radio code
is in the kit's image and nothing here has run on a kit.** The kit's build only gains the link cable
hooks in the Game Boy emulator (8 bytes of RAM, 208 of flash), which do nothing until something is
plugged in.

## What it is meant to do

| Use | How | Needs |
|---|---|---|
| Two-player games (NES first) | Both kits run the same game and swap only the buttons, a fixed number of frames ahead | The same game file on both cards |
| Game Boy link cable | Each kit runs its own Game Boy; the bytes of the serial port travel | Each kit its own game |
| Short messages | Up to 160 bytes, repeated until confirmed | - |

No voice: the kit has no microphone.

## Which radio

Measured on `retro-core`, release build, main 685773a, ESP-IDF 5.3.2 (`idf.py size`):

| Build | Internal RAM left at link | `retro-core.bin` (slot 2,097,152) |
|---|---|---|
| As it is, Bluetooth pads included | 7,117 bytes | 1,812,560 (86%) |
| + Bluetooth LE link calls (peripheral and broadcaster roles) | 7,045 bytes | 1,816,816 (87%) |
| + ESP-NOW, standard Wi-Fi settings | does not link: 17,288 bytes too many | - |
| + ESP-NOW, Wi-Fi code out of IRAM, fewest buffers | does not link: 320 bytes too many | 2,017,008 (96%) |

The last size was read after moving one 5 KB buffer to PSRAM, so that it would link at all.

So the plan is **Bluetooth LE**, whose code is in the image already for the controllers. ESP-NOW is
quicker, but would leave the slot nearly full.

Not known yet: how much *heap* the Bluetooth controller takes when it is switched on, next to the
25 KB `retro-core` starts with. The emulators that are not running hold idle memory that could be lent
to it, the way the Arcade tab is about to do; only one of the two can borrow it at a time. Neither
figure can be measured in QEMU, which has no radio.

Delay, as measured by others: one ESP-NOW packet of 12 bytes about 5.6 ms, Bluetooth LE between ESP32s
14.6 ms (Bluedroid) and 22 ms (NimBLE), with 7.5 ms as the shortest connection interval
([Electric UI](https://electricui.com/blog/latency-comparison)). To be measured on two boards.

## How it works

`components/retro-go/libs/link/rg_linkcore.c` is portable C without allocation. It is not part of the
component's build yet.

* **Finding each other.** Both sides call out with a random number until each has heard its own number
  back. The lower number is player 1. A third kit is ignored.
* **Buttons.** A press is used `delay` frames later on both kits (2 by default, about 33 ms). Every
  packet repeats all presses the other side has not confirmed, so one lost packet costs nothing. If a
  press is still missing the game waits. Each side also sends a checksum of the console's memory, so
  that two games that drifted apart are noticed.
* **Link cable.** Real Game Boys share no clock, only the moment a byte is swapped, so the two emulators
  need not run in step. The side that clocks waits for the answer; the listener takes a byte only after
  it has run as long as the other one did since the last byte. The listener sends the byte it has ready
  ahead of time, so a game that swaps one byte per frame usually does not wait at all.
  A port that is not listening reads as zeroes
  ([a hardware test in gbdev/pandocs issue 558](https://github.com/gbdev/pandocs/issues/558)), a pulled
  cable as ones ([Pan Docs](https://gbdev.io/pandocs/Serial_Data_Transfer_(Link_Cable).html)).

`libs/netplay` is upstream's own start: Wi-Fi with an access point, marked untested by its author, and
written for an older ESP-IDF. It is left alone.

## PC test

    python3 tools/tests/link/run_tests.py

Two copies of the kit's own emulators run in simulated time with delay, jitter and loss. The programs
they run are written by `make_roms.py`; there are no game files. The kits draw different frames and
have slightly different clocks, as real ones would.

What it shows (60 simulated seconds each, emulation set to 60% of a frame):

| Radio | Two pads, 2 frames delay | Cable, 1 byte per frame | Cable, as fast as it goes |
|---|---|---|---|
| 1 ms, no loss | 59.7 fps, no waits | 59.7 fps | 28 fps, 320 bytes/s |
| 3 ms, 1% loss | 59.7 fps, 5 short waits | 58.8 fps | 14 fps, 158 bytes/s |
| 3 ms, 20% loss | 59.4 fps | 52.8 fps | 10 fps |
| Bluetooth, 7.5 ms interval, no loss | 59.7 fps, no waits | 59.7 fps | 11 fps, 117 bytes/s |
| Bluetooth, 7.5 ms interval, 5% loss | 59.7 fps, 24 short waits | 59.6 fps | 9.5 fps |
| Bluetooth, 15 ms interval, 5% loss | 59.7 fps, 1,229 waits of 5 ms | 53.4 fps | 5.5 fps |

The Bluetooth model sends at fixed moments plus 2.5 ms; that overhead is a guess to be replaced by a
measurement. Every byte arrived once and in order, and both consoles stayed identical, in all cases.

## Bluetooth carrier and the two-board test

`libs/link/rg_linkble.c` finds the other kit, connects at a 7.5 ms interval and moves the packets. It is
**not part of the kit's build**: it stays out until the figures below exist. The link is not encrypted.

`tools/lafvin/link-radio-test/` is a separate program for two bare ESP32-S3 N16R8 boards, both with the
same image and powered by USB. It prints on the serial port the internal memory before and after
Bluetooth starts (`MEM`), and for button delays of 1 to 4 frames how many frames had to wait (`PADS`) and
how early the other side's presses arrived (`LEAD`). It has only been compiled. Build it with ESP-IDF
5.3.2: `idf.py build` in that folder. Its free memory is that of a small program, not of `retro-core`: only
the difference before and after says something about the kit.

## Two-player NES mode (unfinished, on hold)

On hold until after a release. `retro-core/main/link_play.c` is compiled only with `RG_LINK=ble` or
`RG_LINK=serial` in the environment, so the kit's normal build has none of it. A linked game starts from a
fresh boot and has no save, load or reset. `tools/tests/link/qemu_pair.py` runs the real app on two chip
emulators, with test programs only. Open fault: in 2 of 4 runs of its "radio cut" case one emulated kit
went silent before the cut; the cause is not known.

A picture that is left out moves the moment sprite 0 is hit, which a game can see. Two kits that leave out
different pictures drift apart (the `split` cases in `run_tests.py`), so a linked game makes every picture
and only skips sending it to the screen. What that costs on a kit is not known.

## Limits and open points

* No commercial game has been run over the link. How often a game swaps bytes decides how it feels.
* Buttons mode needs an emulator that gives the same result on both kits. Shown for NES with one test
  program (mapper 0) only.
* Both Game Boys clocking at once is answered with zeroes; what hardware does then was not looked up.
* The Game Boy Color's fast serial clock runs at the normal speed, as before.
* GBA: `gbsp` carries gpSP's emulation of the wireless adapter (`rfu.c`), which already works in packets.
  Not tried.
