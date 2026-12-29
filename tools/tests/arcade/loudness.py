#!/usr/bin/env python3
"""How loud the games come out, and what level.c should say.

    loudness.py [--check] [--seed N] ZIPDIR [sets]

ZIPDIR holds your own MAME sets; made-up ones would say nothing. Each game is played for two and a half minutes with
random buttons, and ffmpeg measures the sound as EBU R 128 lays down (integrated loudness, LUFS). The wanted gain goes
to TARGET, but leaves all but the highest thousandth of the samples below full scale. Average a few seeds before
changing level.c: most games move by half a dB from one to the next, a few by two. --check measures with level.c's gain on instead, and fails
if a game is more than 2.5 dB off without its peaks being the reason. Licence: GPL-2.0.
"""
import argparse, array, math, os, pathlib, random, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[2]
FRAMES, RATE, TARGET = 9000, 48000, -19  # About the middle of the games as MAME plays them


def buttons(seed):
    r = random.Random(seed)
    ev = [(f, r.choice((1, 2, 4, 8)) | r.choice((0, 16, 16, 32))) for f in range(1300, FRAMES, 12)]
    for f in range(400 + seed * 37, FRAMES, 900):
        ev += [(f, 0x80), (f + 100, 0x40)]
    return ",".join("%d:%x" % e for e in sorted(ev))


def measure(exe, name, zips, tmp, press, check):
    env = dict(os.environ, ARC_PRESS=press, **({"ARC_LEVEL": "1"} if check else {}))
    if subprocess.run([exe, name, zips, tmp / name, str(FRAMES)], env=env, capture_output=True).returncode:
        return None  # Not among the zips
    pcm = tmp / (name + ".pcm")
    text = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-f", "s16le", "-ar", str(RATE), "-ac", "1", "-i", pcm,
                           "-af", "ebur128", "-f", "null", "-"], capture_output=True, text=True, check=True).stderr
    loud = float(re.search(r"I:\s+(-?[\d.]+)", text[text.rindex("Summary"):])[1])
    x = array.array("h", pcm.read_bytes())
    pcm.unlink()
    mean = sum(x) / len(x)
    peak = sorted(abs(v - mean) for v in x)[-len(x) // 1000]
    return loud, peak


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("zips"), ap.add_argument("sets", nargs="*")
    ap.add_argument("--check", action="store_true"), ap.add_argument("--seed", type=int, default=3)
    args = ap.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        tmp, core, miniz = pathlib.Path(tmp), ROOT / "retro-core/components/arcade", ROOT / "components/retro-go/libs/miniz"
        exe = tmp / "run_board"
        subprocess.run(["gcc", "-O2", "-w", "-I", core, "-I", miniz, HERE / "run_board.c", *core.glob("*.c"),
                        miniz / "miniz.c", "-lm", "-o", exe], check=True, stderr=subprocess.DEVNULL)
        listed = subprocess.run([exe, "list"], capture_output=True, text=True, check=True).stdout.splitlines()
        sets = args.sets or list(dict.fromkeys(line.split()[0] for line in listed))
        press, bad = buttons(args.seed), 0
        with ThreadPoolExecutor(os.cpu_count()) as pool:
            results = pool.map(lambda s: measure(exe, s, args.zips, tmp, press, args.check), sets)
            for name, result in zip(sets, results):
                if not result:
                    continue
                loud, peak = result
                room = 20 * math.log10(32767 / max(peak, 1))
                gain = min(TARGET - loud, room)
                off = args.check and abs(gain) > 2.5
                bad += off
                print("%-9s %6.1f LUFS, room %4.1f dB, %s %+5.1f dB%s" % (
                    name, loud, room, "still off by" if args.check else "gain", gain, "  <--" if off else ""))
    return bad > 0


if __name__ == "__main__":
    sys.exit(main())
