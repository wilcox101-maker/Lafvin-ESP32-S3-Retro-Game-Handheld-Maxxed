#!/usr/bin/env python3
"""Runs every Ultimate Pinball table in a folder through the PC harness and ranks them by how heavy they are.

run_tables.py HARNESS FOLDER OUTDIR [--only A,B] [--jobs N] [--script 1|2|3] [--frames N] [-- harness options]

Writes OUTDIR/NAME.log (the harness's own words), OUTDIR/tables.csv and prints the table, heaviest first. The figures
hold no game data. Compare two runs with --against OTHER/tables.csv: every hash must be the same.
"""
import argparse, concurrent.futures, csv, os, re, subprocess, sys, zlib

# Keys as sixtieths:scan code:length. Every script starts a one-player game and launches a ball, then plays on.
def keys(script, name, frames):
    k = [(960, 0x02, 5), (1020, 0x1C, 70)]
    if script == 1:
        k += [(1200, 0x2A, 10), (1230, 0x36, 10)]
    seed = zlib.crc32(name.encode()) if script == 3 else 7
    at = 1300
    while at < frames - 60 and len(k) < 250:
        seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
        step = 45 + (seed >> 8) % 60 if script > 1 else 75
        k.append((at, 0x2A if seed >> 16 & 1 else 0x36, 8 + (seed >> 20) % 10))
        if len(k) % 9 == 0:
            k.append((at + 20, 0x1C, 60))           # the plunger, in case a new ball waits
        at += step
    return k

FIELDS = [
    ("load_reads", r"swap: (\d+) pages read"), ("load_writes", r"and (\d+) written while loading"),
    ("play_reads", r"\) (\d+) read,"), ("play_writes", r"read, (\d+) written,"),
    ("stalls", r"(\d+) with more than 4"), ("worst_reads", r"worst frame (\d+)"),
    ("play_instr", r"in play .*?: (\d+) instructions"), ("play_most", r"on average, (\d+) at most"),
    ("packed", r"pool: (\d+) pages"), ("packed_size", r"tried, (\d+) bytes"), ("unpacked", r"average, (\d+) came"),
    ("frames", r"^frames (\d+)"), ("heap_peak", r"peak (\d+)"), ("small_hash", r"half-size pictures hash (\w+)"),
]

def run(a, name, exe):
    # With -f 30 the harness's frame numbers count thirtieths, the keys still sixtieths
    big = name in ("EVAL", "WORLDWAR")               # as winpin_big_pictures in winpin.c: these two need 800x600
    cmd = [a.harness, a.folder, exe, str(a.frames), "-s", "Screen mode=" + ("2" if big else "1"),
           "-s", "Old screen mode=" + ("2" if big else "1"), "-s", "Large dotpanel=" + ("4" if big else "3"),
           "-w", os.path.join(a.out, name + ".wav")]
    span = a.frames * 2 if "30" in a.options else a.frames
    for k in keys(a.script, name, span):
        cmd += ["-k", "%d:%d:%d" % k]
    r = subprocess.run(cmd + a.options, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, errors="replace")
    row = {"table": name}
    for field, pattern in FIELDS:
        m = re.search(pattern, r.stdout, re.M)
        row[field] = m.group(1) if m else ""
    m = re.search(r"^ERROR (.*)", r.stdout, re.M)
    row["error"] = m.group(1) if m else "" if r.returncode == 0 else "exit %d" % r.returncode
    wav = os.path.join(a.out, name + ".wav")
    if os.path.exists(wav):
        with open(wav, "rb") as f:
            row["sound"] = "%08x" % zlib.crc32(f.read())
        os.remove(wav)                               # the game's own sound: not kept
    with open(os.path.join(a.out, name + ".log"), "w") as f:
        f.write(r.stdout)
    return row

def main():
    argv, options = sys.argv[1:], []
    if "--" in argv:
        i = argv.index("--")
        argv, options = argv[:i], argv[i + 1:]
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("harness"); p.add_argument("folder"); p.add_argument("out")
    p.add_argument("--only", default=""); p.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    p.add_argument("--script", type=int, default=1); p.add_argument("--frames", type=int, default=3000)
    p.add_argument("--against")
    a = p.parse_args(argv)
    a.options = options
    os.makedirs(a.out, exist_ok=True)
    here = {f.upper(): f for f in os.listdir(a.folder)}
    only = [n.upper() for n in a.only.split(",") if n]
    names = [n[:-4] for n in sorted(here) if n.endswith(".EXE") and n[:-4] + ".BNK" in here and (not only or n[:-4] in only)]
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as pool:
        rows = list(pool.map(lambda n: run(a, n, here[n + ".EXE"]), names))
    rows.sort(key=lambda r: (bool(r["error"]), int(r["play_reads"] or 0)), reverse=True)
    columns = ["table"] + [f for f, _ in FIELDS] + ["sound", "error"]
    with open(os.path.join(a.out, "tables.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, columns, restval="")
        w.writeheader()
        w.writerows(rows)
    for r in [dict(zip(columns, columns))] + rows:
        print(" ".join("%-10s" % str(r.get(c, ""))[:40] for c in columns))
    total = {f: sum(int(r[f] or 0) for r in rows) for f in ("load_reads", "load_writes", "play_reads", "play_writes", "stalls", "packed", "unpacked")}
    print("all tables:", ", ".join("%s %d" % t for t in total.items()))
    bad = 0
    if a.against:
        with open(a.against, newline="") as f:
            old = {r["table"]: r for r in csv.DictReader(f)}
        for r in rows:
            o = old.get(r["table"])
            for c in ("small_hash", "sound", "error"):
                if o and o[c] != r.get(c, ""):
                    print("DIFFERENT %s %s: %s, was %s" % (r["table"], c, r.get(c, ""), o[c])); bad += 1
        print("%d differences from %s" % (bad, a.against))
    return bad != 0

if __name__ == "__main__":
    sys.exit(main())
