"""Just enough of a Z80 assembler for the test programs in boards.py. Licence: GPL-2.0."""


class Asm:
    def __init__(self, org=0):
        self.org, self.code, self.labels, self.fixes = org, bytearray(), {}, []

    @property
    def pc(self):
        return self.org + len(self.code)

    def db(self, *values):
        self.code += bytes(v & 0xFF for v in values)

    def dw(self, v):
        self.db(v, v >> 8)

    def at(self, address):
        assert address >= self.pc, "code overlaps: %x" % self.pc
        self.code += bytes(address - self.pc)

    def label(self, name):
        self.labels[name] = self.pc

    def _abs(self, op, target):
        self.db(op)
        self.fixes.append((len(self.code), target, False))
        self.dw(0)

    def _rel(self, op, target):
        self.db(op)
        self.fixes.append((len(self.code), target, True))
        self.db(0)

    def done(self):
        for pos, target, rel in self.fixes:
            v = self.labels[target] if isinstance(target, str) else target
            if rel:
                d = v - (self.org + pos + 1)
                assert -128 <= d < 128
                self.code[pos] = d & 0xFF
            else:
                self.code[pos:pos + 2] = bytes((v & 0xFF, v >> 8))
        return bytes(self.code)

    def ld_a(self, v): self.db(0x3E, v)
    def ld_a_mem(self, nn): self._abs(0x3A, nn)
    def ld_mem_a(self, nn): self._abs(0x32, nn)
    def ld_hl(self, nn): self._abs(0x21, nn)
    def ld_de(self, nn): self._abs(0x11, nn)
    def ld_bc(self, nn): self._abs(0x01, nn)
    def ld_sp(self, nn): self._abs(0x31, nn)
    def jp(self, nn): self._abs(0xC3, nn)
    def jr(self, t): self._rel(0x18, t)
    def jr_nz(self, t): self._rel(0x20, t)
    def jr_z(self, t): self._rel(0x28, t)
    def jr_nc(self, t): self._rel(0x30, t)

    def poke(self, address, value):
        self.ld_a(value)
        self.ld_mem_a(address)

    def copy(self, src, dst, size):
        self.ld_hl(src), self.ld_de(dst), self.ld_bc(size), self.db(0xED, 0xB0)

    def clear(self, dst, size, value=0):
        self.ld_hl(dst), self.db(0x36, value), self.ld_de(dst + 1), self.ld_bc(size - 1), self.db(0xED, 0xB0)
