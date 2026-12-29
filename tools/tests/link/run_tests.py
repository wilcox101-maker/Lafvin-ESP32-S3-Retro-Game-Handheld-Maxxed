#!/usr/bin/env python3
"""Two emulated consoles joined by a simulated radio with delay, jitter and loss.

    python3 tools/tests/link/run_tests.py

Needs a C compiler (Linux, for ucontext and dlopen). Uses the kit's own gnuboy, nofrendo and
rg_linkcore sources and two small test programs written by make_roms.py; no game files.
The speeds printed are simulated: they show what the link costs, not how fast the kit is.
"""
import concurrent.futures
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
CORES = ROOT / "retro-core/components"
LINK = ROOT / "components/retro-go/libs/link"

# name, mode, seconds, latency us, jitter us, loss %, load %, delay (frames), seed, pause s, expect
#   latency 1-6 ms spans what others measured for ESP-NOW one way; see docs/lafvin/link.md
CASES = [(f"{mode} {lat/1000:g} ms, jitter {jit/1000:g}, loss {loss}%", mode, 60, lat, jit, loss, 60, 2, seed, 0, 0)
         for mode in ("pads", "cable", "fast")
         for seed, (lat, jit, loss) in enumerate(
             [(1000, 300, 0), (3000, 1000, 1), (6000, 1500, 1), (6000, 3000, 5), (3000, 1000, 20), (15000, 5000, 5)], 1)]
CASES += [(f"{mode} over Bluetooth, interval {-lat/1000:g} ms, loss {loss}%", mode, 60, lat, 0, loss, 60, 2, 12, 0, 0)
          for mode in ("pads", "cable", "fast") for lat, loss in ((-7500, 0), (-7500, 5), (-15000, 5))]
CASES += [(f"pads, delay {d} frames, 6 ms, loss 5%", "pads", 60, 6000, 3000, 5, 60, d, 7, 0, 0) for d in (1, 3, 4)]
CASES += [(f"{mode}, one kit pauses 1.5 s", mode, 30, 3000, 1000, 1, 60, 2, 8, 1.5, 0) for mode in ("pads", "cable", "fast")]
CASES += [(f"{mode}, busy kit (95% load)", mode, 30, 3000, 1000, 1, 95, 2, 9, 0, 0) for mode in ("pads", "cable", "fast")]
CASES += [(f"cable, light kit (30% load), 6 ms", "cable", 30, 6000, 1500, 1, 30, 2, 13, 0, 0)]
CASES += [(f"text, loss {loss}%", "text", 60, 3000, 1000, loss, 0, 2, 10, 0, 0) for loss in (0, 5, 30)]
CASES += [("pads, screen split by sprite 0", "split", 30, 3000, 1000, 1, 60, 2, 14, 0, 0)]
CASES += [("pads, memory changed on purpose: must be noticed", "broken", 30, 3000, 1000, 1, 60, 2, 11, 0, 1)]
CASES += [("pads, split, pictures left out: must be noticed", "skip", 30, 3000, 1000, 1, 60, 2, 14, 0, 1)]


def cc(out, *args):
    subprocess.run(["cc", "-O2", "-o", out, *map(str, args)], check=True)


def main():
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        subprocess.run([sys.executable, HERE / "make_roms.py", tmp], check=True)
        shared = ["-w", "-fPIC", "-shared", "-Wl,-Bsymbolic"]
        gb, nes = CORES / "gnuboy", CORES / "nofrendo"
        cc(tmp / "gb.so", *shared, f"-I{gb}", *gb.glob("*.c"))
        cc(tmp / "nes.so", *shared, f"-I{nes}", *(nes / "nes").glob("*.c"), *(nes / "mappers").glob("*.c"))
        host = ["-Wall", "-Wno-format-truncation", f"-I{LINK}", HERE / "sim.c", LINK / "rg_linkcore.c", "-ldl", "-lm"]
        cc(tmp / "sim_gb", "-DSIM_GB", f"-I{gb}", *host)
        cc(tmp / "sim_nes", f"-I{nes}", *host)
        cc(tmp / "sim_skip", "-DSKIP_DRAWING", f"-I{nes}", *host)
        cc(tmp / "sim_broken", "-DBREAK_SYNC", f"-I{nes}", *host)

        def run(case):
            name, mode, *numbers, pause, expect = case
            cable = mode in ("cable", "fast")
            sim = "sim_gb" if cable else f"sim_{mode}" if mode in ("broken", "skip") else "sim_nes"
            rom = "link.gb" if cable else "split.nes" if mode in ("split", "skip") else "pads.nes"
            command = [tmp / sim, "pads" if mode in ("broken", "split", "skip") else mode,
                       tmp / ("gb.so" if cable else "nes.so"), tmp / rom, *numbers, pause]
            try:
                done = subprocess.run(list(map(str, command)), capture_output=True, text=True, timeout=120)
            except subprocess.TimeoutExpired:
                return False, name, "did not finish"
            return done.returncode == expect, name, "\n      ".join(
                line for line in done.stdout.splitlines()
                if line.startswith(("bytes", "frames", "texts", "kit ", "no conn", "own pad"))) or f"exit {done.returncode}"

        with concurrent.futures.ThreadPoolExecutor() as pool:
            results = list(pool.map(run, CASES))
    for ok, name, text in results:
        print(f"{'ok  ' if ok else 'FAIL'}  {name}\n      {text}")
    failed = sum(not ok for ok, *_ in results)
    print(f"{len(results) - failed} of {len(results)} passed")
    return bool(failed)


if __name__ == "__main__":
    sys.exit(main())
