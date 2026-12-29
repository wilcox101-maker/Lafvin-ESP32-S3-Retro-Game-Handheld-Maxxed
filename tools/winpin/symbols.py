#!/usr/bin/env python3
"""Reads the Watcom debug information that every Ultimate Pinball table program carries at its end.

    symbols.py map TABLE.EXE            address, source file and name of every function
    symbols.py compare FOLDER           how much code the table programs in FOLDER share, function by function

Format: Open Watcom "WATCOM Debugging Information" (master header at the end of the file, signature 0x8386;
module, global symbol and address sections). Standard library only.
"""
import bisect, glob, hashlib, os, struct, sys
from collections import defaultdict


def debug_info(data):
    sig, _, _, _, _, lang_size, seg_size, size = struct.unpack("<HBBBBHHI", data[-14:])
    if sig != 0x8386:
        raise ValueError("no Watcom debug information")
    p = len(data) - size + lang_size + seg_size
    mods_at, globals_at, addrs_at, sect_size, _ = struct.unpack("<IIIIH", data[p:p + 18])
    modules, q = [], p + mods_at
    while q < p + globals_at:
        n = data[q + 20]
        modules.append(data[q + 21:q + 21 + n].decode("latin1"))
        q += 21 + n
    symbols, q = [], p + globals_at
    while q < p + addrs_at:
        offset, segment, module, _, n = struct.unpack("<IHHBB", data[q:q + 10])
        symbols.append((segment, offset, modules[module], data[q + 10:q + 10 + n].decode("latin1")))
        q += 10 + n
    return symbols


def sections(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    count, opt = struct.unpack_from("<H", data, pe + 6)[0], struct.unpack_from("<H", data, pe + 20)[0]
    base = struct.unpack_from("<I", data, pe + 52)[0]
    out = []
    for i in range(count):
        s = pe + 24 + opt + i * 40
        vsize, rva, rsize, raw = struct.unpack_from("<IIII", data, s + 8)
        out.append((data[s:s + 8].rstrip(b"\0").decode(), rva, rsize, raw))
    return base, out


def relocations(data, secs):
    """Addresses of the 32-bit words the loader would adjust; they differ between tables for the same code."""
    found = set()
    for name, _, rsize, raw in secs:
        if name != ".reloc":
            continue
        q = raw
        while q < raw + rsize:
            page, size = struct.unpack_from("<II", data, q)
            if not size:
                break
            for k in range(q + 8, q + size, 2):
                e = struct.unpack_from("<H", data, k)[0]
                if e >> 12 == 3:
                    found.add(page + (e & 0xFFF))
            q += size
    return found


def functions(path):
    """{(source file, name): (digest of the code with addresses blanked, size)}"""
    data = open(path, "rb").read()
    base, secs = sections(data)
    _, code_rva, code_size, code_raw = secs[0]
    relocs = relocations(data, secs)
    syms = sorted((o, m, n) for s, o, m, n in debug_info(data) if s == 1)
    starts = {}
    for o, m, n in syms:
        starts.setdefault(o, (m, n))
    offsets = sorted(starts) + [code_size]
    out = {}
    for o, (m, n) in starts.items():
        end = offsets[bisect.bisect_right(offsets, o)]
        body = bytearray(data[code_raw + o:code_raw + end])
        for a in range(code_rva + o, code_rva + end):
            if a in relocs:
                body[a - code_rva - o:a - code_rva - o + 4] = b"\0\0\0\0"
        for i in range(len(body) - 4):
            if body[i] in (0xE8, 0xE9):                    # call or jump to another function
                target = o + i + 5 + int.from_bytes(body[i + 1:i + 5], "little", signed=True)
                if target in starts:
                    body[i + 1:i + 5] = b"\0\0\0\0"
        m = m.lower().replace("/", "\\")
        group = "table" if "\\code\\" in m else "engine" if "\\engine\\" in m else "library" if "\\library\\" in m else "runtime"
        out[(group, m.split("\\")[-1] if group == "table" else m, n)] = (hashlib.md5(bytes(body).rstrip(b"\x90\0\xcc")).hexdigest(), end - o)
    return out


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "map":
        data = open(sys.argv[2], "rb").read()
        base, secs = sections(data)
        for s, o, m, n in sorted(debug_info(data)):
            if s == 1:
                print("%x %s|%s" % (base + secs[0][1] + o, m.replace("\\", "/").split("/")[-1], n))
    elif len(sys.argv) == 3 and sys.argv[1] == "compare":
        tables = {}
        for path in sorted(glob.glob(os.path.join(sys.argv[2], "*"))):
            if path.lower().endswith(".exe"):
                try:
                    tables[os.path.basename(path)] = functions(path)
                except (ValueError, struct.error):
                    pass
        every = defaultdict(dict)
        for t, f in tables.items():
            for k, v in f.items():
                every[k][t] = v
        totals = defaultdict(lambda: [0, 0])
        for (group, _, _), v in every.items():
            size = max(x[1] for x in v.values())
            same = len(v) == len(tables) and len({x[0] for x in v.values()}) == 1
            totals[group][0 if same else 1] += size
        print("%d table programs" % len(tables))
        for group in ("engine", "library", "runtime", "table"):
            print("%-8s %7d bytes the same in every table, %7d bytes that differ" % (group, *totals[group]))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
