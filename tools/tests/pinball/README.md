# Space Cadet on a PC, with no screen

Builds the engine in `retro-core/components/pinball` with a small test program that presses buttons by script and
writes what the game shows and plays. It needs your own copy of the game's data files (see
[`docs/lafvin/pinball.md`](../../../docs/lafvin/pinball.md)); they are not in this repository.

```sh
g++ -std=c++17 -O1 -Iretro-core/components/pinball retro-core/components/pinball/*.cpp \
    tools/tests/pinball/harness.cpp -o /tmp/pinball-harness
mkdir /tmp/pinball-out && cd /tmp/pinball-out
/tmp/pinball-harness /path/to/Pinball/ 1500      # the folder, with a slash on the end; number of frames
```

It writes, into the current folder:

- `frame-NNNN.ppm`: the game's own 600x416 picture, once a second
- `kit-NNNN.ppm`: the same moment as the kit shows it, 320x240
- `sound.raw`: the sound effects and the music, 16-bit mono at 22050 Hz

A third word after the frame count (`... 1500 idle`) presses nothing, which leaves the music almost alone in
`sound.raw`. Colours in the pictures were red-for-blue until 2026-12-29 (fixed in `gdrv.h`); compare with the game's
own `table.bmp` if in doubt.

The script holds the plunger for a second every ten seconds and works the two flippers in turn, which is enough to
launch a ball, score and lose it. Last run with the Windows XP files (PINBALL.DAT of 928,700 bytes): 1500 frames, the
score reaches 5000, the ball drains and the next is served.

Full Tilt!'s Dragon's Keep: give the table file itself, `/tmp/pinball-harness /path/to/DRAGON/DRAGON.DAT 3600`
(`DRAGON.EXE` next to it supplies the message texts). A third word `soak` presses the buttons at made-up moments and
starts a new game every three minutes, for long unattended runs; build with `-DFT_TRACE` to get every rule event and
message on stderr, and with `-fsanitize=address,undefined` to catch memory faults. Last run (2026-12-29, the table's
own rules): 60000 frames of `soak` with both sanitizers, no fault; skill shot, gems quest, two-ball play, bonus count
and game over seen. `CADET.DAT`, 1800 frames: last picture and sound identical to the build before these changes.

Skulduggery is the same with `PIRATES.DAT`. With `-DFT_TRACE`, a file named by `FT_SCRIPT` holds lines
`milliseconds mode N` (start mode N) and `milliseconds hit NAME` (a ball hit on that part), played as the game's
clock passes them; that reaches rules a made-up player rarely gets to. Last runs (2026-12-29): 60000 frames of `soak`
with both sanitizers and the sounds, no fault in the table code; a script through eleven modes hitting every part
twice in each, no fault. `CADET.DAT`, 20000 frames of `soak`: every picture identical to main's build.

## Save and load

`save_test.cpp` checks that a loaded game goes on exactly as the saved one did. Build it like the harness, with
`save_test.cpp` in place of `harness.cpp`, and run it twice in one empty folder:

    /tmp/save_test /path/to/DRAGON.DAT write 60000
    /tmp/save_test /path/to/DRAGON.DAT check 60000

The first run plays and saves every ten seconds or so. The second starts afresh, loads each save, saves it again (the
file must be the same), plays on to the next save and compares every picture and then the whole state. **Run it after
any change to a part's fields.** A field that `saved_state.cpp` does not name shows up here as a difference.
