#!/usr/bin/env python3
"""Copies Gwenesis's old 68000 core with everything changed that the new one does differently on purpose, so that games
can be compared frame by frame. This is the complete list of those differences.

    corrected_68k.py <cpus/M68K folder> <copy>
"""
import pathlib, re, shutil, sys

src, dst = map(pathlib.Path, sys.argv[1:3])
shutil.copytree(src, dst, dirs_exist_ok=True)


def edit(name, *subs):
    text = (dst / name).read_text()
    for pattern, new, count in subs:
        text, n = re.subn(pattern, new, text)
        assert n == count, (name, pattern, n)
    (dst / name).write_text(text)


edit("m68kops.h",
     # 1. BCHG, BCLR and BSET on bits 0 to 15 of a register are 2 cycles faster than on bits 16 to 31
     (r"(void m68k_op_(?:bchg|bclr|bset)_32_[rs]_d\(void\)\n\{\n  uint\* r_dst = &DY;\n  uint mask = [^\n]*\n)",
      r"\1  if(!(mask >> 16)) USE_CYCLES(-2 * MUL);\n", 6),
     # 2. CHK that finds a value out of bounds takes 38 or 40 cycles, not 50
     (r"  m68ki_exception_trap\(EXCEPTION_CHK\);",
      "  USE_CYCLES((src > bound || (sint16)(src - bound) > 0 ? -12 : -10) * MUL);\n\\g<0>", 11),
     # ... and one that is in bounds clears N
     (r"  if\(src >= 0 && src <= bound\)\n  \{\n", "\\g<0>    FLAG_N = 0;\n", 11),
     # 3. A division that overflows clears Z, one by zero clears N, Z and V: Motorola leaves these undefined
     (r"( +)FLAG_N = NFLAG_SET; /\* undoc[^\n]*\n", r"\g<0>\1FLAG_Z = 1;\n", 22),
     (r"  m68ki_exception_trap\(EXCEPTION_ZERO_DIVIDE\);", "  FLAG_N = 0; FLAG_Z = 1; FLAG_V = 0;\n\\g<0>", 22))
edit("m68kcpu.h",
     # 4. TRAP and TRAPV take 34 cycles in all, not 38
     (r"34(\*MUL, /\* +(?:7|3[2-9]|4[0-7]): TRAP)", r"30\1", 17),
     # 5. Instructions that start with A or F take 34 cycles to refuse, not 4
     (r" 4(\*MUL, /\* 1[01]: 1)", r"34\1", 2))
# ... and those with F crashed the old core: the shorter of its two sets of tables stops before them
text = (dst / "m68kcpu.c").read_text()
(dst / "m68kcpu.c").write_text("#define TABLES_FULL\n" + text)
edit("m68k.h",
     # 6. Data next to code that runs in the work RAM is read from there, not from beyond the cartridge
     (r"#define m68k_read_pcrelative_(\d+)\(A\).*", r"#define m68k_read_pcrelative_\1(A) m68ki_read_\1(A)", 3),
     # 7. The program counter has 24 bits on the bus
     (r"#define m68k_read_immediate_(\d+)\(A\).*",
      r"#define m68k_read_immediate_\1(A) ((A) & 0x800000 ? FETCH\1RAM((A) & 0xffffff) : FETCH\1ROM((A) & 0xffffff))", 2))
