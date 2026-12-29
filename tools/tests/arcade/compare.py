#!/usr/bin/env python3
"""Checks the arcade boards against MAME with made-up ROM sets (no game data needed).

Builds run_board, writes random ROM sets with a test program (boards.py), runs each set in both, and compares the
picture pixel by pixel. Also checks that a save state changes nothing.
Usage: compare.py [--keep DIR] [--seed N] [set ...]     Needs gcc and mame (tried with 0.264).
Licence: GPL-2.0.
"""
import argparse
import array
import functools
import math
import os
import random
import struct
import subprocess
import sys
import tempfile
import zipfile
import xml.etree.ElementTree as ElementTree
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.dont_write_bytecode = True
from boards import BOARDS

HERE = Path(__file__).resolve().parent
ARCADE = HERE.parents[2] / "retro-core/components/arcade"
os.environ["PATH"] += ":/usr/games"  # Where Debian and Ubuntu put MAME
FRAMES = 110


def ppm(path, w, h, rgb):
    path.write_bytes(b"P6 %d %d 255\n" % (w, h) + rgb)


def loudest(samples, rate):
    """Frequency and level of the strongest tone in the last half second (simple DFT over a coarse grid)."""
    s = samples[-rate // 2:]
    mean = sum(s) / max(len(s), 1)
    s = [v - mean for v in s]
    rms = math.sqrt(sum(v * v for v in s) / max(len(s), 1))
    ups = sum(1 for a, b in zip(s, s[1:]) if a < 0 <= b)
    return ups * rate / max(len(s), 1), rms


@functools.lru_cache(None)
def mame_roms(name):
    xml = subprocess.run(["mame", "-listxml", name], check=True, capture_output=True, text=True).stdout
    return [(m.get("name"), r) for m in ElementTree.fromstring(xml) for r in m.iter("rom")]


def check(job):
    name, seed, flip, tmp, exe, roms = job
    rng = random.Random("%s %d" % (name, seed))
    work = tmp / ("%s-%d" % (name, flip))
    romdir = work / "roms" / name
    romdir.mkdir(parents=True)
    files = [r for r in roms if r[0] == name]
    regions = {}
    for _, _, _, region, _, _, size in files:
        regions.setdefault(region, bytearray(rng.randbytes(size)))
    BOARDS[name](regions, rng, flip)
    with zipfile.ZipFile(work / "roms" / (name + ".zip"), "w") as z:
        for _, file, _, region, offset, size, _ in files:
            data = bytes(regions[region][offset:offset + size])
            (romdir / file).write_bytes(data)
            z.writestr(file, data)
        # Parts MAME insists on although no core needs them, such as timing PROMs
        # and the programs inside custom chips: empty ones do nothing, which is what the test wants
        for machine, rom in mame_roms(name):
            if machine == name and rom.get("status") != "nodump" and rom.get("name") not in z.namelist():
                z.writestr(rom.get("name"), bytes(int(rom.get("size"))))
    for chip in {m for m, _ in mame_roms(name)} - {name}:
        with zipfile.ZipFile(work / "roms" / (chip + ".zip"), "w") as z:
            for machine, rom in mame_roms(name):
                if machine == chip:
                    z.writestr(rom.get("name"), bytes(int(rom.get("size"))))
    problems = []
    def run(out, *extra):  # One game per process, as on the kit, so memory is not handed back at the end
        return subprocess.run([exe, name, romdir, work / out, str(FRAMES), *extra], check=True, capture_output=True,
                              text=True, env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0")).stderr.strip()

    speed = run("ours")
    run("ours-state", "state")
    if (work / "ours.rgb").read_bytes() != (work / "ours-state.rgb").read_bytes():
        problems.append("a save state changes the picture")
    env = dict(os.environ, ARC_OUT=str(work / "mame"), ARC_FRAMES=str(FRAMES), HOME=str(work))
    # The zip is enough; the loose files are for run_board
    mame = subprocess.run(["mame", name, "-rompath", work / "roms", "-video", "none", "-sound", "none", "-nothrottle",
                           "-skip_gameinfo", "-norotate", "-samplerate", "48000", "-wavwrite", work / "mame.wav",
                           "-seconds_to_run", "10", "-autoboot_delay", "0", "-autoboot_script", HERE / "mame_dump.lua"],
                          env=env, cwd=work, capture_output=True, text=True)
    if not (work / "mame.argb").exists():
        return name, flip, ["MAME gave no picture: " + (mame.stdout + mame.stderr)[-600:]], speed
    raw = (work / "mame.argb").read_bytes()
    w, h = struct.unpack("<II", raw[:8])
    theirs = bytes(b for i in range(8, len(raw), 4) for b in (raw[i + 2], raw[i + 1], raw[i]))
    ours = (work / "ours.rgb").read_bytes()
    ppm(work / "ours.ppm", w, h, ours), ppm(work / "mame.ppm", w, h, theirs)
    if len(ours) != len(theirs):
        problems.append("size: ours %d bytes, MAME %dx%d" % (len(ours), w, h))
    else:
        bad = [i for i in range(w * h) if any(abs(ours[i * 3 + k] - theirs[i * 3 + k]) > 1 for k in range(3))]
        if bad:
            xs, ys = [i % w for i in bad], [i // w for i in bad]
            problems.append("%d of %d pixels differ, x %d-%d, y %d-%d" % (len(bad), w * h, min(xs), max(xs), min(ys), max(ys)))
    if name == "mspacman":  # MAME keeps the unscrambled program at 10000
        mine, ref = (work / "ours.cpu").read_bytes(), (work / "mame.cpu").read_bytes()[0x10000:]
        if any(mine[a:b] != ref[a:b] for a, b in ((0, 0x4000), (0x8000, 0xB000))):
            problems.append("the unscrambled program differs")
    pcm = array.array("h", (work / "ours.pcm").read_bytes())
    wav = (work / "mame.wav").read_bytes()
    wav = array.array("h", wav[44:])[::wav[22]]  # Left channel
    a, b = loudest(pcm, 48000), loudest(wav, 48000)
    return name, flip, problems, "%s, tone %.0f Hz level %.0f (MAME %.0f Hz, %.0f)" % (speed, *a, *b)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--keep"), p.add_argument("--seed", type=int, default=1), p.add_argument("sets", nargs="*")
    args = p.parse_args()
    tmp = Path(args.keep or tempfile.mkdtemp())
    exe = tmp / "run_board"
    tmp.mkdir(parents=True, exist_ok=True)
    subprocess.run(["gcc", "-O2", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-w", "-I", ARCADE,
                    "-o", exe, HERE / "run_board.c", *sorted(ARCADE.glob("*.c")), "-lm"], check=True)
    roms = []
    for line in subprocess.run([exe, "list"], check=True, capture_output=True, text=True).stdout.splitlines():
        s, file, crc, region, *nums = line.split()
        roms.append((s, file, int(crc, 16), int(region), *(int(n, 16) for n in nums)))
    sets = args.sets or sorted({r[0] for r in roms})
    jobs = [(s, args.seed, flip, tmp, exe, roms) for s in sets for flip in (0, 1)]
    failed = 0
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        for name, flip, problems, info in pool.map(check, jobs):
            print("%-9s %-7s %s  [%s]" % (name, "flipped" if flip else "", "; ".join(problems) or "same picture as MAME", info))
            failed += bool(problems)
    return failed > 0


if __name__ == "__main__":
    sys.exit(main())
