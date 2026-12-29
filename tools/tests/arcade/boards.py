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
