"""Writes a copy of the old Z80 core with its known mistakes corrected, for the comparison in test_z80_same.c.

This is the complete list of what the new core does differently on purpose. Each point was checked against
Sean Young's "The Undocumented Z80 Documented" and Genesis Plus GX's copy of the same core.
    corrected.py <z80.c> <output.c>
"""
import re
import sys

s = open(sys.argv[1]).read()


def swap(old, new, count):
    global s
    n = s.count(old)
    assert n == count, f"{old!r}: found {n} times, expected {count}"
    s = s.replace(old, new)


# 1. RLC looked its flags up past the end of the table whenever bit 7 was set
swap("res = ((res << 1) | (res >> 7));                \\\n  F = SZP[res] | c; ",
     "res = ((res << 1) | (res >> 7)) & 0xFF;         \\\n  F = SZP[res] | c; ", 1)
# 2. INC 7F to 80 did not set the half-carry flag
swap("if (res == 0x80) F |= VF;  ", "if (res == 0x80) F |= VF|HF;", 1)
# 3. An instruction behind a DD or FD that has no effect on it was skipped; it runs as if the prefix were not there
swap("OP(0xdd, { opcode = ROP(); goto exec_dd;                   });", "", 1)
swap("OP(0xfd, { opcode = ROP(); goto exec_fd;                   });", "", 1)
for xy in ("dd", "fd"):
    a = s.index(f"NO_INLINE void EXEC_{xy.upper()}(UINT8 opcode)")
    b = s.index("// EXEC_OP(opcode);", a)
    s = s[:b] + f"z80_ICount += cc[Z80_TABLE_{xy}][opcode] - 4; EXEC_OP(opcode);" + s[b + 19:]
s = s.replace("ALWAYS_INLINE void EXEC_OP(", "static void EXEC_OP(")
s = s.replace("NO_INLINE void EXEC_CB(", "static void EXEC_OP(UINT8 opcode);\nNO_INLINE void EXEC_CB(", 1)
# 4. IN r,(C) and OUT (C),r other than with A left the hidden WZ register alone
s, n = re.subn(r"(OP\(0x[4-7][08], \{.*?SZP\[\w+\];)([ }]*\);)", r"\1 WZ = BC_IN + 1;\2", s)
s = re.sub(r"(OP\(0x[4-7][08], \{)(.*?WZ = )BC_IN", r"\1UINT32 port = BC; \2port", s)
s, m = re.subn(r"(OP\(0x[4-7][19], \{OUT\(BC, \w\);)( *\}\);)", r"\1 WZ = BC + 1;\2", s)
assert (n, m) == (7, 7), (n, m)
# 5. Bits 3 and 5 of the flags, which only PUSH AF shows: BIT n,(HL) takes them from WZ, SCF and CCF from A
swap("BIT((opcode & 7), *r);", "if (r == &hl) { BIT_HL((opcode & 7), hl); } else { BIT((opcode & 7), *r); }", 1)
swap("F = (F & (SF|ZF|YF|XF|PF)) | CF", "F = (F & (SF|ZF|PF)) | CF", 1)
swap("F = ((F&(SF|ZF|YF|XF|PF|CF))", "F = ((F&(SF|ZF|PF|CF))", 1)
open(sys.argv[2], "w").write(s)
