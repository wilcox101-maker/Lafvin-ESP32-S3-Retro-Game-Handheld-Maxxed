#!/usr/bin/env python3
"""Turn Musashi's instruction list into the 68000 handlers of the Mega Drive app.

    python3 tools/lafvin/musashi/make_ops.py            write m68kops.h
    python3 tools/lafvin/musashi/make_ops.py --check    fail when m68kops.h is not up to date

m68k_in.c is Musashi 4.60's own file, unchanged (Karl Stenerud, MIT licence; https://github.com/kstenerud/Musashi,
commit 313ebf1). m68k_md.c, in the same layout, replaces the handlers that a Mega Drive needs differently.

This does the job of Musashi's m68kmake.c, for the 68000 only and with two differences that make it faster on an
ESP32: the jump table is a constant that stays in flash, and each handler returns its own time, so there is no
table of cycles to look up.
"""
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = HERE.parents[2] / "gwenesis/components/gwenesis/src/cpus/m68000/m68kops.h"

# Addressing modes: letter in the "allowed ea" column, name, code prefix, mask, match, extra cycles for 8/16 and 32 bits
MODES = [
    ("A", "ai", "AY_AI", 0x38, 0x10, 4, 8),
    ("+", "pi", "AY_PI", 0x38, 0x18, 4, 8),
    ("+", "pi7", "A7_PI", 0x3F, 0x1F, 4, 8),
    ("-", "pd", "AY_PD", 0x38, 0x20, 6, 10),
    ("-", "pd7", "A7_PD", 0x3F, 0x27, 6, 10),
    ("D", "di", "AY_DI", 0x38, 0x28, 8, 12),
    ("X", "ix", "AY_IX", 0x38, 0x30, 10, 14),
    ("W", "aw", "AW", 0x3F, 0x38, 8, 12),
    ("L", "al", "AL", 0x3F, 0x39, 12, 16),
    ("d", "pcdi", "PCDI", 0x3F, 0x3A, 8, 12),
    ("x", "pcix", "PCIX", 0x3F, 0x3B, 10, 14),
    ("I", "i", "I", 0x3F, 0x3C, 4, 8),
]

# Instructions whose address calculation has its own times (68000 User's Manual, tables 8-10 and 8-11)
OWN_TIMES = {
    "jmp": dict(ai=4, di=6, ix=10, aw=6, al=8, pcdi=6, pcix=10),
    "jsr": dict(ai=4, di=6, ix=10, aw=6, al=8, pcdi=6, pcix=10),
    "lea": dict(ai=4, di=8, ix=12, aw=8, al=12, pcdi=8, pcix=12),
    "pea": dict(ai=6, di=10, ix=14, aw=10, al=14, pcdi=10, pcix=14),
    "movem": dict(ai=0, di=4, ix=6, aw=4, al=8),
}

CONDITIONS = "t f hi ls cc cs ne eq vc vs pl mi ge lt gt le".split()


class Op:
    def __init__(self, line):
        # columns: name size proc ea pattern allowed mode*5 cycles*5
        f = line.split()
        self.name, self.size, self.proc, self.ea = f[0], int(f[1]), f[2], f[3]
        self.mask = int("".join("0" if c == "." else "1" for c in f[4]), 2)
        self.match = int(f[4].replace(".", "0"), 2)
        self.allowed = f[5]
        self.on_68000 = f[6] != "."
        self.cycles = int(f[11]) if self.on_68000 else 0
        self.key = (self.name, self.size, self.proc, self.ea)


def read(path):
    """The rows of the table and the handler bodies of a file in Musashi's layout."""
    text = path.read_text(encoding="latin-1").replace("\r", "")
    rows = []
    table = re.search(r"^M68KMAKE_TABLE_START\n(.*?)^\s*$", text, re.S | re.M)
    if table:
        rows = [Op(line) for line in table[1].splitlines() if line.strip()]
    bodies = {}
    for m in re.finditer(r"^M68KMAKE_OP\((.*?)\)\n(\{\n.*?^\})", text, re.S | re.M):
        name, size, proc, ea = [s.strip() for s in m[1].split(",")]
        bodies[(name, int(size), proc, ea)] = m[2]
    return rows, bodies


def time_of(op, mode):
    if not mode:
        return op.cycles
    name = mode[1]
    if op.name in OWN_TIMES:
        return op.cycles + OWN_TIMES[op.name][name]
    extra = mode[6] if op.size == 32 else mode[5]
    if name == "i" and (op.name in ("adda", "suba") or (op.name in ("add", "and", "or", "sub") and op.proc == "er")):
        # An immediate long operand has no idle bus cycles to hide the addition in: 16 cycles, not 14
        extra += 2 if op.size == 32 else 0
    if name == "i" and op.name == "btst":
        extra += 2
    return op.cycles + extra


def generate():
    rows, bodies = read(HERE / "m68k_in.c")
    our_rows, our_bodies = read(HERE / "m68k_md.c")
    ours = {op.key: op for op in our_rows}
    rows = [ours.pop(op.key, op) for op in rows]
    assert not ours, "m68k_md.c has a row that m68k_in.c does not know"
    assert all(k in bodies for k in our_bodies), "m68k_md.c has a handler that m68k_in.c does not know"
    bodies.update(our_bodies)

    functions, table = [], []

    def emit(op, body, name, mask, match, mode, cond):
        fn = "_".join(["op", name] + ([str(op.size)] if op.size else [])
                      + [s for s in (op.proc, op.ea if op.ea != "." else (mode[1] if mode else ".")) if s != "."])
        if mode:
            body = re.sub(r"M68KMAKE_GET_(EA|OPER)_AY_(8|16|32)", rf"\1_{mode[2]}_\2()", body)
            mask, match = mask | mode[3], match | mode[4]
        if cond:
            body = body.replace("M68KMAKE_NOT_CC", f"COND_NOT_{cond}()").replace("M68KMAKE_CC", f"COND_{cond}()")
        assert "M68KMAKE" not in body, fn
        body = re.sub(r"\breturn;", "return CYC;", body)
        body = re.sub(r"[ \t]*/\* auto-disable \(see m68kcpu.h\) \*/", "", body)
        lines = body.split("\n")
        assert lines[0] == "{" and lines[-1] == "}"
        lines[0] = f"{{\n\tenum {{ CYC = {time_of(op, mode)} }};"
        if not lines[-2].strip().startswith("return CYC;"):
            lines[-1] = "\treturn CYC;\n}"
        functions.append(f"static int {fn}(void)\n" + "\n".join(lines) + "\n")
        table.append((bin(mask).count("1"), mask, match, fn))

    for op in rows:
        if not op.on_68000:
            continue
        if op.key not in bodies:
            raise SystemExit(f"no handler for {op.key}")
        body = bodies[op.key]
        modes = [None]
        if op.allowed.strip("."):
            modes = [m for m in MODES if m[0] in op.allowed and not (m[1] in ("pi7", "pd7") and op.size != 8)]
        for cc in range(2, 16) if op.name in ("bcc", "dbcc", "scc", "trapcc") else [None]:
            name, mask, match, cond = op.name, op.mask, op.match, None
            if cc is not None:
                cond = CONDITIONS[cc].upper()
                name = op.name[:-2] + CONDITIONS[cc]
                mask, match = mask | 0x0F00, match | cc << 8
            for mode in modes:
                emit(op, body, name, mask, match, mode, cond)

    # The entry with the most fixed bits wins, as in Musashi
    handlers = ["op_illegal"] * 0x10000
    for _, mask, match, fn in sorted(table):
        free = ~mask & 0xFFFF
        sub = free
        while True:
            handlers[match | sub] = fn
            if not sub:
                break
            sub = (sub - 1) & free
    used = set(handlers)
    functions = [f for f in functions if re.match(r"static int (\w+)", f)[1] in used]

    out = ["""/*
 * The 68000's instructions. Written by tools/lafvin/musashi/make_ops.py from m68k_in.c and m68k_md.c: change those.
 *
 * From Musashi 4.60, copyright 1998-2001 Karl Stenerud, MIT licence (the full text is in m68kcpu.h).
 */
"""]
    out += functions
    out.append("#define X8(f) f, f, f, f, f, f, f, f\n#define X7(f) f, f, f, f, f, f, f\n#define X64(f) X8(f), X8(f), X8(f), "
               "X8(f), X8(f), X8(f), X8(f), X8(f)\n#define X256(f) X64(f), X64(f), X64(f), X64(f)\n\n"
               "static int (* const m68ki_jump_table[0x10000])(void) =\n{")
    i = 0
    while i < 0x10000:
        f = handlers[i]
        n = 1
        while i + n < 0x10000 and handlers[i + n] == f:
            n += 1
        at = i
        i += n
        parts = []
        for size in (256, 64, 8, 7):
            parts += [f"X{size}({f})"] * (n // size)
            n %= size
        parts += [f] * n
        out.append(f"\t/* {at:04X} */ " + ", ".join(parts) + ",")
    out.append("};\n")
    return "\n".join(out), len(functions)


if __name__ == "__main__":
    text, count = generate()
    if "--check" in sys.argv:
        if OUT.read_text() != text:
            sys.exit(f"{OUT.name} is not what make_ops.py writes: run it again")
        print(f"{OUT.name}: up to date, {count} handlers")
    else:
        OUT.parent.mkdir(parents=True, exist_ok=True)
        OUT.write_text(text, newline="\n")
        print(f"{OUT}: {count} handlers, {len(text)} bytes")
