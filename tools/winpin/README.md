# winpin: PC test tools for the Ultimate Pinball player

*Ultimate Pinball* (Wildfire Studios, 2003) is 40 Windows pinball tables, each its own program. This folder runs
those programs unchanged: a small 32-bit x86 interpreter (`x86.c`) plus a stand-in for the Windows functions they
call (`winpin.c`: DirectDraw 2 surfaces, DirectInput keyboard, the SEAL sound library, files, registry settings).
The two files live in `retro-core/components/winpin`, where the firmware builds them for the kit; this folder
holds the PC harness and the checks. Findings, numbers and the plan for the kit:
[`docs/lafvin/ultimate-pinball.md`](../../docs/lafvin/ultimate-pinball.md).

You need your own copy of the game. Its files are not in this repository and must not be added to it. The folder is
only read; a table's attempts to write files are refused, and its settings and high scores go to a file of ours.

```sh
cd tools/winpin; C=../../retro-core/components/winpin
gcc -O2 -Wall -Wextra -I$C harness.c $C/winpin.c $C/x86.c -o /tmp/winpin -lm
mkdir /tmp/out
/tmp/winpin /path/to/UltimatePinball SPACERAN.EXE 3000 -2 -o /tmp/out -e 60:1000 -w /tmp/out/sound.wav \
    -s "Screen mode=1" -s "Old screen mode=1" -k 960:0x02:5 -k 1020:0x1C:70 -k 1200:0x2A:10 -k 1230:0x36:10
```

- `-s "Screen mode=1"` asks the table for its 640x480 mode (the default is 800x600); `-2` halves the picture to
  the kit's 320x240.
- `-k FRAME:SCANCODE:FRAMES` holds a key: `0x02` is "1" (one player), `0x1C` Enter (plunger), `0x2A` and `0x36`
  the two Shift keys (flippers), `0x2C`, `0x35` and `0x39` the nudges.
- `-e EVERY:FROM` saves a picture every so many frames, `-w` the sound, `-t` lists every Windows call.
- `-S FILE` loads the table's settings and high scores from FILE and saves them there at the end.
- `-n` runs without the native routines (drawing and loading), to compare pictures and instruction counts.
- `-d` draws the pictures at half size as the kit does (`winpin_target`); the "half-size pictures" hash compares it with a
  run without `-d`. `WINPIN_HASHES=1` prints one for every picture.
- `-f N` plays at N pictures a second instead of 60 (`winpin_rate`); frame numbers of `-k` still count sixtieths.
- `-b N` runs each frame in pieces of N instructions (`winpin_step`, as the kit does) and checks the row reader.
- `-m MB` sets the size of the program's address space (16), `-r MB` how much of it is kept in memory: the rest
  goes to a temporary swap file, 4 KB pages at a time, as it would on the kit's card. The run ends with the pages
  read and written and a hash over every picture shown, to compare a limited run with a full one.
- `-x MB` is memory used on top of `-r` that can be given back (`-l N` does that every N frames), `-p MB` the pool of packed
  pages, `-q` fills the gaps in the 800-wide score panel. The kit's figures: `-m 24 -r 3.7 -x 1.3 -p 2 -f 30 -d`.
- A table needs `NAME.EXE`, `NAME.BNK` (sounds) and its `xx_G640.BNK` (pictures) in the folder.

## Checks

- `run_tables.py HARNESS FOLDER OUTDIR --script 3 -- -m 24 -r 3.7 -x 1.3 -p 2 -f 30 -d` runs every table and ranks them by how
  often they wait for the card; `--against OTHER/tables.csv` compares pictures and sound with an earlier run.
- `pager_test.c` checks the pager, the pool and the swap file with random accesses against a plain copy.

- `symbols.py compare FOLDER` reads the debug information the makers left in every table and compares the programs
  function by function. `symbols.py map TABLE.EXE` lists every function with its address.
- `lockstep.c` runs a table in our interpreter and in [Unicorn](https://www.unicorn-engine.org/) (QEMU's x86) one
  instruction at a time and reports the first difference in registers, flags or memory:

  ```sh
  UC=$(python3 -c "import unicorn,glob,os;print(glob.glob(os.path.dirname(unicorn.__file__)+'/lib/libunicorn.so*')[0])")
  gcc -O2 -w -I$C lockstep.c $C/x86.c -o /tmp/lockstep $UC -lm -Wl,-rpath,$(dirname $UC)
  /tmp/lockstep /path/to/UltimatePinball SPACERAN.EXE 2000 330000000 330500000   # folder, table, frames, first, last
  ```

  Not compared: floating point registers (their results are checked where they are stored to memory, every 20,000
  instructions), flags the processor manual leaves undefined, and the few instructions the two models treat
  differently on purpose (segment registers, CPUID, the time stamp counter).
- `profile.c` counts instructions per frame by function (`gcc -O2 -w -I$C profile.c $C/x86.c -o /tmp/profile -lm`).

## Sources

- Instruction behaviour: Intel 64 and IA-32 Architectures Software Developer's Manual, volume 2.
- Windows side: Microsoft's Win32, DirectDraw (`IDirectDraw2`, `IDirectDrawSurface2`) and DirectInput 3 documentation
  for the structures and the order of the methods in each interface.
- Sound: the SEAL Synthetic Audio Library 1.x programming interface (`audio.h`), which the tables import from
  `audiow32.dll`.
- Debug information: Open Watcom's description of its own "WATCOM Debugging Information" format.
- How others did the same job: [retrowin32](https://github.com/evmar/retrowin32) (an x86 interpreter with its own
  Windows and DirectDraw stand-ins, for programs of the same years) and
  [tiny386](https://github.com/hchunhui/tiny386) (a 386 PC emulator that runs on the ESP32-S3). No code from either
  is used here.
