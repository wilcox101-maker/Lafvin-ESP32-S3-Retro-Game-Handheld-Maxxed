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
import zlib
import xml.etree.ElementTree as ElementTree
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.dont_write_bytecode = True
from boards import BOARDS, DIM_DOTS, DIPS, FLAT, KEYS, SHADED

HERE = Path(__file__).resolve().parent
ARCADE = HERE.parents[2] / "retro-core/components/arcade"
os.environ["PATH"] += ":/usr/games"  # Where Debian and Ubuntu put MAME
MINIZ = HERE.parents[2] / "components/retro-go/libs/miniz"  # On the kit the ESP32's ROM has it
FRAMES = 110


def ppm(path, w, h, rgb):
    path.write_bytes(b"P6 %d %d 255\n" % (w, h) + rgb)


def read_png(path):
    """Width, height and RGB bytes of an 8-bit RGB or RGBA PNG without interlacing (what MAME writes)."""
    raw = path.read_bytes()
    pos, idat = 8, b""
    while pos < len(raw):
        size, kind = struct.unpack(">I4s", raw[pos:pos + 8])
        body = raw[pos + 8:pos + 8 + size]
        if kind == b"IHDR":
            w, h, depth, colour = struct.unpack(">IIBB", body[:10])
            assert depth == 8 and colour in (2, 6), "unexpected PNG kind"
            n = 3 if colour == 2 else 4
        elif kind == b"IDAT":
            idat += body
        pos += size + 12
    data, out, prev = zlib.decompress(idat), bytearray(), bytearray(w * n)
    for y in range(h):
        f, line = data[y * (w * n + 1)], bytearray(data[y * (w * n + 1) + 1:(y + 1) * (w * n + 1)])
        for i in range(len(line)):
            a, b, c = (line[i - n] if i >= n else 0), prev[i], (prev[i - n] if i >= n else 0)
            p = a + b - c
            paeth = a if abs(p - a) <= abs(p - b) and abs(p - a) <= abs(p - c) else b if abs(p - b) <= abs(p - c) else c
            line[i] = (line[i] + (0, a, b, (a + b) // 2, paeth)[f]) & 255
        prev = line
        out += line if n == 3 else bytes(v for i, v in enumerate(line) if i % 4 != 3)
    return w, h, bytes(out)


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
    romdir = work / "roms"
    romdir.mkdir(parents=True)
    files = [r for r in roms if r[0] == name]
    regions = {}
    for _, _, _, region, _, _, size in files:
        regions.setdefault(region, bytearray(rng.randbytes(size)))
    BOARDS[name](regions, rng, flip)
    # Packed for one variant and stored for the other, so that run_board's zip reader meets both
    with zipfile.ZipFile(romdir / (name + ".zip"), "w", zipfile.ZIP_STORED if flip else zipfile.ZIP_DEFLATED) as z:
        for _, file, _, region, offset, size, _ in files:
            z.writestr(file, bytes(regions[region][offset:offset + size]))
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
    # A button with no name in KEYS is one MAME cannot press the same way (a knob, say): not pressed here either
    skip = "%x" % sum(1 << i for i, key in enumerate(KEYS.get(name, "x").split("|")) if not key)
    def run(out, *extra):  # One game per process, as on the kit, so memory is not handed back at the end
        return subprocess.run([exe, name, romdir, work / out, str(FRAMES), *extra], check=True, capture_output=True,
                              text=True, env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0", ARC_SKIP=skip)).stderr.strip()

    speed = run("ours", *DIPS.get(name, ()))
    run("ours-state", "state", *DIPS.get(name, ()))
    if (work / "ours.rgb").read_bytes() != (work / "ours-state.rgb").read_bytes():
        problems.append("a save state changes the picture")
    env = dict(os.environ, ARC_OUT=str(work / "mame"), ARC_FRAMES=str(FRAMES), HOME=str(work), ARC_SNAP="1")
    if name in KEYS:
        env["ARC_KEYS"] = KEYS[name]
    mame = subprocess.run(["mame", name, "-rompath", work / "roms", "-video", "none", "-sound", "none", "-nothrottle",
                           "-skip_gameinfo", "-samplerate", "48000", "-wavwrite", work / "mame.wav",
                           "-seconds_to_run", "10", "-snapshot_directory", work / "snap", "-snapsize", "auto", "-snapview", "native", "-autoboot_delay", "0", "-autoboot_script", HERE / "mame_dump.lua"],
                          env=env, cwd=work, capture_output=True, text=True)
    if not (work / "mame.argb").exists():
        return name, flip, ["MAME gave no picture: " + (mame.stdout + mame.stderr)[-600:]], speed
    raw = (work / "mame.argb").read_bytes()
    w, h = struct.unpack("<II", raw[:8])
    theirs = bytes(b for i in range(8, len(raw), 4) for b in (raw[i + 2], raw[i + 1], raw[i]))
    ours = (work / "ours.rgb").read_bytes()
    wide = len(theirs) == 3 * len(ours)  # Galaxian video: MAME draws every pixel three times
    if wide:  # A star can be a third of a pixel wide: take the one of the three that this code shows, if any
        third = [theirs[k:k + 3] for k in range(0, len(theirs), 3)]
        pick = lambda i: next((third[i * 3 + j] for j in (1, 0, 2) if third[i * 3 + j] == ours[i * 3:i * 3 + 3]), third[i * 3 + 1])
        theirs, w = b"".join(pick(i) for i in range(len(third) // 3)), w // 3
    ppm(work / "ours.ppm", w, h, ours), ppm(work / "mame.ppm", w, h, theirs)
    if len(ours) != len(theirs):
        problems.append("size: ours %d bytes, MAME %dx%d" % (len(ours), w, h))
    else:
        near = 2 if name in SHADED else 1
        bad = [i for i in range(w * h) if any(abs(ours[i * 3 + k] - theirs[i * 3 + k]) > near for k in range(3))]
        if name in DIM_DOTS:  # See boards.py: the same pixel at six tenths of the brightness is MAME's blip
            bad = [i for i in bad if any(abs(ours[i * 3 + k] * 6 // 10 - theirs[i * 3 + k]) > 1 for k in range(3))]
        if bad:
            xs, ys = [i % w for i in bad], [i // w for i in bad]
            problems.append("%d of %d pixels differ, x %d-%d, y %d-%d" % (len(bad), w * h, min(xs), max(xs), min(ys), max(ys)))
    snap = list((work / "snap").rglob("*.png"))
    if not snap:
        problems.append("MAME gave no upright picture")
    else:
        sw, sh, upright = read_png(snap[0])
        if wide:
            upright, sh = b"".join(upright[y * sw * 3:(y + 1) * sw * 3] for y in range(1, sh, 3)), sh // 3
        ppm(work / "mame-upright.ppm", sw, sh, upright)
        mine = (work / "ours.up").read_bytes()
        # MAME takes this one a frame later, so counters and stars have moved: the check is for the turn itself
        off = sum(any(abs(mine[i + k] - upright[i + k]) > (2 if name in SHADED else 0) for k in range(3))
                  for i in range(0, min(len(mine), len(upright)), 3))
        if (sw, sh) != ((w, h) if name in FLAT else (h, w)) or off > w * h // 100:
            problems.append("the upright picture differs (%dx%d, %d pixels)" % (sw, sh, off))
    if name == "mspacman":  # MAME keeps the unscrambled program at 10000
        mine, ref = (work / "ours.cpu").read_bytes(), (work / "mame.cpu").read_bytes()[0x10000:]
        if any(mine[a:b] != ref[a:b] for a, b in ((0, 0x4000), (0x8000, 0xC000))):
            problems.append("the unscrambled program differs")
    pcm = array.array("h", (work / "ours.pcm").read_bytes())
    wav = (work / "mame.wav").read_bytes()
    wav = array.array("h", wav[44:])[::wav[22]]  # Left channel
    a, b = loudest(pcm, 48000), loudest(wav, 48000)
    return name, flip, problems, "%s, tone %.0f Hz level %.0f (MAME %.0f Hz, %.0f)" % (speed, *a, *b)


def zip_check(tmp, exe):
    """A file is found by its checksum whatever its name, then by name; a bigger file gives its first part."""
    data = bytes(range(256)) * 20
    with zipfile.ZipFile(tmp / "ziptest.zip", "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("folder/renamed.bin", data)
        z.writestr("Named.BIN", b"by name" * 100)
    ask = lambda name, crc, size: subprocess.run([exe, "unzip", tmp, "ziptest", name, "%x" % crc, str(size)],
                                                 capture_output=True, text=True,
                                                 env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0")).stdout.strip()
    ok = (ask("other.bin", zlib.crc32(data), len(data)) == data.hex() and ask("named.bin", 1, 700) == (b"by name" * 100).hex()
          and ask("named.bin", 1, 14) == (b"by name" * 2).hex() and ask("absent.bin", 1, 16) == "missing")
    print("zip reader: %s" % ("ok" if ok else "WRONG"))
    return 0 if ok else 1


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--keep"), p.add_argument("--seed", type=int, default=1), p.add_argument("sets", nargs="*")
    args = p.parse_args()
    tmp = Path(args.keep or tempfile.mkdtemp())
    exe = tmp / "run_board"
    tmp.mkdir(parents=True, exist_ok=True)
    subprocess.run(["gcc", "-O2", "-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-w", "-I", ARCADE,
                    "-o", exe, "-I", MINIZ, HERE / "run_board.c", *sorted(ARCADE.glob("*.c")), MINIZ / "miniz.c", "-lm"], check=True)
    roms = []
    for line in subprocess.run([exe, "list"], check=True, capture_output=True, text=True).stdout.splitlines():
        s, file, crc, region, *nums = line.split()
        roms.append((s, file, int(crc, 16), int(region), *(int(n, 16) for n in nums)))
    sets = args.sets or sorted({r[0] for r in roms})
    failed = zip_check(tmp, exe)
    jobs = [(s, args.seed, flip, tmp, exe, roms) for s in sets for flip in (0, 1)]
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        for name, flip, problems, info in pool.map(check, jobs):
            print("%-9s %-7s %s  [%s]" % (name, "flipped" if flip else "", "; ".join(problems) or "same picture as MAME", info))
            failed += bool(problems)
    return failed > 0


if __name__ == "__main__":
    sys.exit(main())
