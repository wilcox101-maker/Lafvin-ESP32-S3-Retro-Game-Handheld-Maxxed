"""Made-up ROM sets, one per board: random graphics and colours plus a test program written here.

No game data. Each program fills the video memory with random contents, sets sprites and sound, and lets the
interrupt handler write what the input ports read (once per button held, see run_board.c) into video memory, so
that one picture shows whether memory map, interrupts, inputs, tiles, sprites and colours are right.
Licence: GPL-2.0.
"""
import random

from z80asm import Asm

BOARDS = {}


def board(*sets):
    def add(f):
        for s in sets:
            BOARDS[s] = f
        return f
    return add


def handler(a, count, ports, before=(), after=()):
    """Interrupt handler: every 8th frame, copy each port to its spot. ports: [(port, destination)]"""
    a.db(0xF5, 0xE5, 0xD5)  # push af, hl, de
    for address, value in before:
        a.poke(address, value)
    a.ld_hl(count), a.db(0x34, 0x7E)          # inc (hl); ld a,(hl)
    a.db(0xFE, 96), a.jr_nc("skip")           # cp 96
    a.db(0xE6, 7, 0xFE, 4), a.jr_nz("skip")   # and 7; cp 4
    a.db(0x7E, 0x0F, 0x0F, 0x0F, 0xE6, 0x1F, 0x5F, 0x16, 0)  # e = count / 8, d = 0
    for port, dst in ports:
        a.ld_hl(dst), a.db(0x19), a.ld_a_mem(port), a.db(0x77)
    a.label("skip")
    for address, value in after:
        a.poke(address, value)
    a.db(0xD1, 0xE1, 0xF1, 0xFB, 0xC9)


@board("pacman", "puckman", "mspacman", "mspacmab")
def pacman(rom, rng, flip):
    # Regions: 0 program, 3 graphics, 4 colour PROMs, 5 waveforms (left random)
    a = Asm()
    a.db(0xF3), a.ld_sp(0x4FE0), a.jp("start")
    a.at(0x100)
    a.label("irq")
    handler(a, 0x4C00, [(0x5000, 0x4100), (0x5040, 0x4140), (0x5080, 0x4180)], [(0x5000, 0)], [(0x5000, 1)])
    a.at(0x200)
    a.label("start")
    a.ld_a_mem(0x3FF8)                       # Ms. Pac-Man: turns the extra board's ROMs on
    a.clear(0x4C00, 0x100)
    a.copy(0x1800, 0x4000, 0x800)            # Not 1600-1607: reading there turns them off
    a.copy(0x2000, 0x4FF0, 0x10)
    a.copy(0x2010, 0x5060, 0x10)
    for reg, v in ((0x05, 1), (0x11, 0), (0x12, 5), (0x13, 1), (0x14, 0), (0x15, 9)):  # one voice
        a.poke(0x5040 + reg, v)
    a.poke(0x5001, 1), a.poke(0x5003, flip), a.poke(0x5006, 1)  # sound on, flip, coin slot open
    a.ld_a(0x0E), a.db(0xED, 0x47)           # ld i,a: vectors at 0e00
    a.ld_a(0x40), a.db(0xD3, 0)              # out (0),a
    a.db(0xED, 0x5E), a.poke(0x5000, 1), a.db(0xFB)  # im 2; ei
    a.label("loop"), a.ld_mem_a(0x50C0), a.jr("loop")
    a.at(0xE40), a._abs(0x00, "irq")         # table entry, one byte early
    code = a.done()
    code = code[:0xE40] + bytes((0x00, 0x01))
    rom[0][:len(code)] = code
    if len(rom[0]) > 0x4000:
        rom[0][0x3000:] = rng.randbytes(len(rom[0]) - 0x3000)


def namco(a, stack, cell, irq_latch):
    """Start of a Galaga board program: counts its interrupts in a video memory cell."""
    a.db(0xF3), a.ld_sp(stack), a.jp("start")
    a.at(0x38)
    a.db(0xF5), a.ld_a_mem(cell), a.db(0x3C), a.ld_mem_a(cell)   # push af; inc
    if irq_latch:
        a.poke(irq_latch, 0), a.poke(irq_latch, 1)
    a.db(0xF1, 0xFB, 0xC9)
    a.at(0x66)
    a.db(0xF5), a.ld_a_mem(cell + 2), a.db(0x3C), a.ld_mem_a(cell + 2), a.db(0xF1, 0xED, 0x45)  # retn
    a.at(0x100)
    a.label("start")


@board("galaga", "galagao", "galagamw", "digdug", "digdug1", "digdugat")
def galaga(rom, rng, flip):
    # Regions: 0-2 programs, 3 characters, 4 sprites, 5 colour PROMs, 6 waveforms, 7 Dig Dug background
    digdug = 7 in rom
    a = Asm()
    namco(a, 0x8B00, 0x8050, 0x6820)  # 8050 interrupts, 8052 NMIs from the 06xx
    a.copy(0x1000, 0x8000, 0x800)
    for base in (0x8B80, 0x9380, 0x9B80):
        a.copy(0x1800 + (base >> 4 & 0x300), base, 0x80)
    a.clear(0x8050, 4)
    latch = rng.randrange(128) | flip << 7
    if not digdug:
        latch |= 0x20  # stars on
    for bit in range(8):
        a.poke(0xA000 + bit, latch >> bit & 1)
    for reg, v in ((0x05, 1), (0x11, 0), (0x12, 5), (0x13, 1), (0x14, 0), (0x15, 9)):
        a.poke(0x6800 + reg, v)
    if digdug:  # High score memory: erase, write, read back to the screen
        a.poke(0xB805, 0xA5), a.poke(0xB840, 0x0E), a.poke(0xB840, 0x0A), a.poke(0xB840, 0x00)
        a.poke(0xB805, 0x00), a.poke(0xB840, 0x09), a.poke(0xB840, 0x08)
        a.ld_a_mem(0xB800), a.ld_mem_a(0x8054)
    a.poke(0x6822, 0), a.poke(0x6823, 1)
    a.poke(0x7100, 0x71 if flip else 0xA8)   # 06xx: a read every 512 cycles, or a write every 2048
    a.db(0xED, 0x56), a.poke(0x6820, 1), a.poke(0x6821, 1), a.db(0xFB)
    a.label("loop"), a.ld_mem_a(0x6830), a.jr("loop")   # watchdog
    code = a.done()
    rom[0][:len(code)] = code
    for cpu, stack, cell, irq in ((1, 0x9300, 0x8051, 0x6821), (2, 0x9B00, 0x8051, 0)):
        a = Asm()
        namco(a, stack, cell, irq)   # 8051 the second CPU's interrupts, 8053 the third CPU's NMIs
        a.db(0xED, 0x56, 0xFB)
        a.label("loop"), a.jr("loop")
        code = a.done()
        rom[cpu][:len(code)] = code
