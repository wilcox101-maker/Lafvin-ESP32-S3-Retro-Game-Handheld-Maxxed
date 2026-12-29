"""Made-up ROM sets, one per board: random graphics and colours plus a test program written here.

No game data. Each program fills the video memory with random contents, sets sprites and sound, and lets the
interrupt handler write what the input ports read (once per button held, see run_board.c) into video memory, so
that one picture shows whether memory map, interrupts, inputs, tiles, sprites and colours are right.
Licence: GPL-2.0.
"""
import os
import random

from z80asm import Asm

BOARDS = {}
# Switch settings to run a set with, where MAME 0.264's factory setting is not this code's (1942: 2 lives there)
# What MAME calls the buttons that this code puts on up, down, left, right, A, B, START, SELECT and second start
KEYS = {"pbaction": "P1 Button 4||P1 Button 1||P1 Button 2|P1 Button 3|1 Player Start|Coin 1|2 Players Start",
        "losttomb": "P1 Left Stick/Up|P1 Left Stick/Down|P1 Left Stick/Left|P1 Left Stick/Right|P1 Button 1||"
                    "1 Player Start|Coin 1|2 Players Start",
        "rescue": "P1 Left Stick/Up|P1 Left Stick/Down|P1 Left Stick/Left|P1 Left Stick/Right|P1 Button 1||"
                  "1 Player Start|Coin 1|2 Players Start",
        "minefld": "P1 Left Stick/Up|P1 Left Stick/Down|P1 Left Stick/Left|P1 Left Stick/Right|P1 Button 1||"
                   "1 Player Start|Coin 1|2 Players Start",
        "moonwar": "P1 Button 3|P1 Button 4|||P1 Button 1|P1 Button 2|1 Player Start|Coin 1|2 Players Start"}
# The AY-3-8910 volume the test tones play at: ARC_AY_VOLUME=12 checks the chip's volume steps against MAME's
AY_VOLUME = int(os.environ.get("ARC_AY_VOLUME", "15"))
DIPS = {"1942": ("0x77", "0xFF"), "1942a": ("0x77", "0xFF"), "1942b": ("0x77", "0xFF"),
        "invaders": ("0x00", "0x01")}  # Space Invaders: without the colour film, which MAME keeps in a layout file


def board(*sets):
    def add(f):
        for s in sets:
            named = "name" in f.__code__.co_varnames[:f.__code__.co_argcount]
            BOARDS[s] = (lambda s: lambda rom, rng, flip: f(rom, rng, flip, s))(s) if named else f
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


FLAT = {"ponpoko", "rallyx", "nrallyx", "higemaru"}
# Rally-X's radar blips: MAME draws them a second time through its shadow table to recolour the ones that lie on a
# sprite, and that table also dims every other blip to 60%. Its own notes (rallyx_v.cpp) say a blip takes its colour
# from the second half of the palette PROM unchanged, which is what the board code here shows.
DIM_DOTS = {"rallyx", "nrallyx", "jungler", "locomotn", "tactcian", "commsega"}  # Monitor not turned: MAME's snapshot is the raster itself
# Minefield's shaded background has 248 steps in MAME; here two columns share a step so that the picture's 256
# colours are enough (the kit's screen cannot show the difference): its colours may be 2 of 255 apart
SHADED = {"minefld"}
SANRITSU = {"dremshpr", "vanvan"}


def pacplus_encode(code):
    """What the Pac-Man Plus CPU module turns into this program (pacplus.cpp, tried byte by byte)."""
    swaps = [(7, 6, 5, 4, 3, 2, 1, 0, 0x00), (7, 6, 5, 4, 3, 2, 1, 0, 0x28), (6, 1, 3, 2, 5, 7, 0, 4, 0x96),
             (6, 1, 5, 2, 3, 7, 0, 4, 0xbe), (0, 3, 7, 6, 4, 2, 1, 5, 0xd5), (0, 3, 4, 6, 7, 2, 1, 5, 0xdd)]
    pick = [0, 2, 4, 2, 4, 0, 4, 2, 2, 0, 2, 2, 4, 0, 4, 2, 2, 2, 4, 0, 4, 2, 4, 0, 0, 4, 0, 4, 4, 2, 4, 2]
    out = bytearray()
    for a, want in enumerate(code):
        m = swaps[pick[(a & 1) | (a >> 1 & 2) | (a >> 3 & 4) | (a >> 4 & 8) | (a >> 5 & 16)] ^ (a >> 11 & 1)]
        decode = lambda e: sum((e >> m[b] & 1) << (7 - b) for b in range(8)) ^ m[8]
        out.append(next(e for e in range(256) if decode(e) == want))
    return out


JRPACMAN_RUNS = (
    (0x00C1, 0x00), (0x0002, 0x80), (0x0004, 0x00), (0x0006, 0x80), (0x0003, 0x00), (0x0002, 0x80), (0x0009,
    0x00), (0x0004, 0x80), (0x9968, 0x00), (0x0001, 0x80), (0x0002, 0x00), (0x0001, 0x80), (0x0009, 0x00),
    (0x0002, 0x80), (0x0009, 0x00), (0x0001, 0x80), (0x00AF, 0x00), (0x000E, 0x04), (0x0002, 0x00), (0x0004,
    0x04), (0x001E, 0x00), (0x0001, 0x80), (0x0002, 0x00), (0x0001, 0x80), (0x0002, 0x00), (0x0002, 0x80),
    (0x0009, 0x00), (0x0002, 0x80), (0x0009, 0x00), (0x0002, 0x80), (0x0083, 0x00), (0x0001, 0x04), (0x0001,
    0x01), (0x0001, 0x00), (0x0002, 0x05), (0x0001, 0x00), (0x0003, 0x04), (0x0003, 0x01), (0x0002, 0x00),
    (0x0001, 0x04), (0x0003, 0x01), (0x0003, 0x00), (0x0003, 0x04), (0x0001, 0x01), (0x002E, 0x00), (0x0078,
    0x01), (0x0001, 0x04), (0x0001, 0x05), (0x0001, 0x00), (0x0001, 0x01), (0x0001, 0x04), (0x0002, 0x00),
    (0x0001, 0x01), (0x0001, 0x04), (0x0002, 0x00), (0x0001, 0x01), (0x0001, 0x04), (0x0002, 0x00), (0x0001,
    0x01), (0x0001, 0x04), (0x0001, 0x05), (0x0001, 0x00), (0x0001, 0x01), (0x0001, 0x04), (0x0002, 0x00),
    (0x0001, 0x01), (0x0001, 0x04), (0x0002, 0x00), (0x0001, 0x01), (0x0001, 0x04), (0x0001, 0x05), (0x0001,
    0x00), (0x01B0, 0x01), (0x0001, 0x00), (0x0002, 0x01), (0x00AD, 0x00), (0x0031, 0x01), (0x005C, 0x00),
    (0x0005, 0x01), (0x604E, 0x00))


@board("pacman", "puckman", "mspacman", "mspacmab", "crush", "eyes", "mrtnt", "lizwiz", "pacplus", "ponpoko",
       "dremshpr", "vanvan", "jrpacman", "jrpacmanf")
def pacman(rom, rng, flip, name="pacman"):
    # Regions: 0 program, 3 graphics, 4 colour PROMs, 5 waveforms (left random)
    sanritsu = name in SANRITSU
    a = Asm()
    a.db(0xF3), a.ld_sp(0x4FE0), a.jp("start")
    a.at(0x66 if sanritsu else 0x100)  # Sanritsu's boards interrupt through NMI
    a.label("irq")
    handler(a, 0x4C00, [(0x5000, 0x4100), (0x5040, 0x4140), (0x5080, 0x4180), (0x50C0, 0x41C0), (0x5085, 0x4200)],
            [(0x5000, 0)], [(0x5000, 1), (0x5004, 1)])  # 5004: clocks Crush Roller's protection chip
    a.at(0x200)
    a.label("start")
    a.ld_a_mem(0x3FF8)                       # Ms. Pac-Man: turns the extra board's ROMs on
    a.clear(0x4C00, 0x100)
    high = len(rom[0]) > 0x4000 and name not in ("mspacman", "mspacmab")
    if name == "mspacman":                   # Half the picture with the extra ROMs off, half with them on
        a.ld_a_mem(0x0038), a.copy(0x3400, 0x4000, 0x200), a.copy(0xB400, 0x4200, 0x200)
        a.ld_a_mem(0x3FF8), a.copy(0x3400, 0x4400, 0x200), a.copy(0x8800, 0x4600, 0x200)
    else:
        a.copy(0x8800 if high else 0x1800, 0x4000, 0x800)
    a.poke(0x4900, 0x5A), a.ld_a_mem(0x4900), a.ld_mem_a(0x4041)  # Memory on Sanritsu's boards, nothing on Namco's
    a.copy(0x2000, 0x4FF0, 0x10)
    a.copy(0x2010, 0x5060, 0x10)
    if name == "dremshpr":                   # AY-3-8910: register number to port 7, value to port 6
        for reg, v in ((0, 0x7F), (1, 0), (7, 0x3E), (8, AY_VOLUME)):
            a.ld_a(reg), a.db(0xD3, 7), a.ld_a(v), a.db(0xD3, 6)
    elif name == "vanvan":                   # Two SN76496: a tone on the first, everything else off
        for port, v in ((1, 0x8F), (1, 0x07), (1, 0x90), (1, 0xBF), (1, 0xDF), (1, 0xFF),
                        (2, 0x9F), (2, 0xBF), (2, 0xDF), (2, 0xFF)):
            a.ld_a(v), a.db(0xD3, port)
    for reg, v in ((0x05, 1), (0x11, 0), (0x12, 5), (0x13, 1), (0x14, 0), (0x15, 9)):  # one voice
        a.poke(0x5040 + reg, v)
    a.poke(0x5001, 1), a.poke(0x5003, flip), a.poke(0x5006, 1)  # sound on, flip, coin slot open
    if name.startswith("jrpacman"):           # Second latch: colour banks, maze over the sprites, graphics sets; scroll
        for bit in (0, 1, 3, 4, 5):
            a.poke(0x5070 + bit, rng.randrange(2))
        a.poke(0x5080, rng.randrange(256))
    a.ld_a(0x0E), a.db(0xED, 0x47)           # ld i,a: vectors at 0e00
    a.ld_a(0x40), a.db(0xD3, 0)              # out (0),a
    a.db(0xED, 0x5E), a.poke(0x5000, 1), a.db(0xFB)  # im 2; ei
    a.label("loop"), a.ld_mem_a(0x50C0), a.jr("loop")
    a.at(0xE40), a._abs(0x00, "irq")         # table entry, one byte early
    code = a.done()
    code = code[:0xE40] + bytes((0x00, 0x01))
    if name in ("eyes", "mrtnt"):            # Data lines 3 and 5 crossed
        code = bytes(b ^ 0x28 if (b >> 3 ^ b >> 5) & 1 else b for b in code)
        rom[0][len(code):0x4000] = bytes(b ^ 0x28 if (b >> 3 ^ b >> 5) & 1 else b for b in rom[0][len(code):0x4000])
    elif name == "pacplus":
        code = pacplus_encode(code)
    rom[0][:len(code)] = code
    if name.startswith("jrpacman"):           # The PALs' garbling, undone by the board file as MAME undoes it
        at = 0
        for count, value in JRPACMAN_RUNS:
            for i in range(at, min(at + count, len(rom[0]))):
                rom[0][i] ^= value
            at += count
    if name in ("mspacman", "mspacmab"):
        rom[0][0x3000:] = rng.randbytes(len(rom[0]) - 0x3000)


@board("pengo", "pengoj")
def pengo(rom, rng, flip):
    # Regions: 0 program, 3 graphics (two sets), 4 colour PROMs, 5 waveforms (left random)
    a = Asm()
    a.db(0xF3), a.ld_sp(0x8FE0), a.jp("start")
    a.at(0x38)
    handler(a, 0x8800, [(0x9000, 0x8100), (0x9040, 0x8140), (0x9080, 0x8180), (0x90C0, 0x81C0)],
            [(0x9040, 0)], [(0x9040, 1)])
    a.at(0x200)
    a.label("start")
    a.clear(0x8800, 0x100)
    a.copy(0x1800, 0x8000, 0x800)
    a.copy(0x2000, 0x8FF0, 0x10)
    a.copy(0x2010, 0x9020, 0x10)
    for reg, v in ((0x05, 1), (0x11, 0), (0x12, 5), (0x13, 1), (0x14, 0), (0x15, 9)):  # one voice
        a.poke(0x9000 + reg, v)
    banks = rng.randrange(8)                 # which half of the palette, of the colour table and of the graphics
    a.poke(0x9041, 1), a.poke(0x9043, flip)
    a.poke(0x9042, banks & 1), a.poke(0x9046, banks >> 1 & 1), a.poke(0x9047, banks >> 2)
    a.db(0xED, 0x56), a.poke(0x9040, 1), a.db(0xFB)  # im 1; ei
    a.label("loop"), a.ld_mem_a(0x9070), a.jr("loop")
    code = a.done()
    rom[0][:len(code)] = code


@board("invaders")
def invaders(rom, rng, flip):
    # Region 0: program. An Intel 8080 in MAME, so only 8080 instructions here. Ports are I/O ports.
    def copy(a, src, dst, size, name):       # lxi h; lxi d; lxi b; mov a,m; stax d; inx h; inx d; dcx b; mov a,b; ora c; jnz
        a.ld_hl(src), a.ld_de(dst), a.ld_bc(size), a.label(name)
        a.db(0x7E, 0x12, 0x23, 0x13, 0x0B, 0x78, 0xB1), a._abs(0xC2, name)
    a = Asm()
    a.db(0xF3), a.ld_sp(0x2400), a.jp("start")
    a.at(0x08), a.db(0xFB, 0xC9)             # Middle of the picture: ei; ret
    a.at(0x10), a.jp("tick")                 # End of the picture
    a.at(0x100)
    a.label("tick")
    a.db(0xF5, 0xE5, 0xD5), a.ld_hl(0x2000), a.db(0x34, 0x7E, 0xFE, 96), a._abs(0xD2, "skip")
    a.db(0xE6, 7, 0xFE, 4), a._abs(0xC2, "skip")
    a.db(0x7E, 0x0F, 0x0F, 0x0F, 0xE6, 0x1F, 0x5F, 0x16, 0)
    for port, dst in ((0, 0x2A00), (1, 0x2A40), (2, 0x2A80), (5, 0x2AC0)):
        a.ld_hl(dst), a.db(0x19, 0xDB, port, 0x77)
    a.label("skip"), a.db(0xD1, 0xE1, 0xF1, 0xFB, 0xC9)
    a.at(0x200)
    a.label("start")
    a.ld_a(0), a.ld_mem_a(0x2000)
    copy(a, 0x0400, 0x2400, 0x1C00, "fill")
    for i, (first, second, count) in enumerate(((0xA5, 0x3C, 0), (0x81, 0xFF, 3), (0x5A, 0x0F, 5), (0x12, 0x34, 7))):
        a.ld_a(first), a.db(0xD3, 4), a.ld_a(second), a.db(0xD3, 4), a.ld_a(count), a.db(0xD3, 2)
        a.db(0xDB, 3), a.ld_mem_a(0x2B00 + i), a.db(0xDB, 7), a.ld_mem_a(0x2B20 + i)   # the shift register chip
    a.ld_a(0), a.db(0xD3, 5), a.ld_a(0x30), a.db(0xD3, 3)   # amplifier on, the extra-base tone (480 Hz in bursts)
    a.db(0xFB)
    a.label("loop"), a.db(0xD3, 6), a.jp("loop")
    code = a.done()
    rom[0][:len(code)] = code


@board("phoenix")
def phoenix(rom, rng, flip):
    # Regions: 0 program, 1 and 2 graphics, 3 colour PROMs. An Intel 8085 in MAME, so only 8080 instructions, and it
    # has no interrupts: the program watches the vertical blank bit. The second run shows the other player's page.
    def copy(a, src, dst, size, name):
        a.ld_hl(src), a.ld_de(dst), a.ld_bc(size), a.label(name)
        a.db(0x7E, 0x12, 0x23, 0x13, 0x0B, 0x78, 0xB1), a._abs(0xC2, name)
    for prom in (0, 0x100):                  # Black and white are in the palette, as in the real one
        rom[3][prom], rom[3][prom + 1] = 0, 0xFF
    a = Asm()
    a.db(0xF3), a.ld_sp(0x4BF0)
    for page in (1 - flip, flip):            # Video register: page, palette half
        a.poke(0x5000, page | flip << 1)
        copy(a, 0x1000 + page * 0x1000, 0x4000, 0x340, "front%d" % page)
        copy(a, 0x1400 + page * 0x1000, 0x4800, 0x340, "back%d" % page)
    a.poke(0x5800, rng.randrange(256))
    a.poke(0x6000, 0x0F), a.poke(0x6800, 0x08)  # Effect 1 on a steady note, everything else quiet
    a.ld_a(0), a.ld_mem_a(0x4B80)
    a.label("loop")
    a.label("picture"), a.ld_a_mem(0x7800), a.db(0x17), a._abs(0xD2, "picture")  # ral: wait for bit 7 to be 1 ...
    a.label("blank"), a.ld_a_mem(0x7800), a.db(0x17), a._abs(0xDA, "blank")      # ... and then 0
    a.ld_hl(0x4B80), a.db(0x34, 0x7E, 0xFE, 96), a._abs(0xD2, "loop")
    a.db(0xE6, 7, 0xFE, 4), a._abs(0xC2, "loop")
    a.db(0x7E, 0x0F, 0x0F, 0x0F, 0xE6, 0x1F, 0x5F, 0x16, 0)
    for port, dst in ((0x7000, 0x4100), (0x73FF, 0x4140), (0x7800, 0x4180)):
        a.ld_hl(dst), a.db(0x19), a.ld_a_mem(port), a.db(0x77)
    a.jp("loop")
    code = a.done()
    rom[0][:len(code)] = code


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


@board("xevious")
def xevious(rom, rng, flip):
    # Regions: 0-2 programs, 3 letters, 4 sprites, 5 colour PROMs, 6 waveforms, 7 background tiles then the map ROMs
    a = Asm()
    namco(a, 0x7F00, 0xC210, 0x6820)         # C210 interrupts, C212 NMIs from the 06xx
    a.copy(0x1000, 0xB000, 0x2000)           # Both layers and their colours
    for n, base in enumerate((0x8780, 0x9780, 0xA780)):
        a.copy(0x3000 + n * 0x80, base, 0x80)
    a.clear(0xC210, 4)
    for reg in range(4):                     # Scroll: nine bits each, the ninth in the address
        a.poke(0xD000 + reg * 16 + rng.randrange(2), rng.randrange(256))
    a.poke(0xD070, flip)
    a.poke(0xF000, rng.randrange(256)), a.poke(0xF001, rng.randrange(256))   # A spot on the map and what is there
    a.ld_a_mem(0xF000), a.ld_mem_a(0xC220), a.ld_a_mem(0xF001), a.ld_mem_a(0xC221)
    for bit in range(8):                     # Switches
        a.ld_a_mem(0x6800 + bit), a.ld_mem_a(0xC228 + bit)
    for reg, v in ((0x05, 1), (0x11, 0), (0x12, 5), (0x13, 1), (0x14, 0), (0x15, 9)):
        a.poke(0x6800 + reg, v)
    a.poke(0x6822, 0), a.poke(0x6823, 1)
    a.poke(0x7100, 0x71 if flip else 0xA8)   # 06xx: a read every 512 cycles, or a write every 2048
    a.db(0xED, 0x56), a.poke(0x6820, 1), a.poke(0x6821, 1), a.db(0xFB)
    a.label("loop"), a.ld_mem_a(0x6830), a.jr("loop")   # watchdog
    code = a.done()
    rom[0][:len(code)] = code
    for cpu, stack, cell, irq in ((1, 0x7E00, 0xC211, 0x6821), (2, 0x7D00, 0xC211, 0)):
        a = Asm()
        namco(a, stack, cell, irq)   # C211 the second CPU's interrupts, C213 the third CPU's NMIs
        a.db(0xED, 0x56, 0xFB)
        a.label("loop"), a.jr("loop")
        code = a.done()
        rom[cpu][:len(code)] = code
    rom[5][0x500:0x700] = bytes(v & 7 for v in rom[5][0x500:0x700])   # The palette has 128 colours


@board("bombjack", "bombjack2")
def bombjack(rom, rng, flip):
    # Regions: 0 program (the last ROM, which sits at C000, at 8000), 1 sound program, 3 characters, 4 background
    # tiles, 5 sprites, 6 background pictures
    a = Asm()
    a.db(0xF3), a.ld_sp(0x9000), a.jp("start")
    a.at(0x66)
    handler(a, 0x8000, [(0xB000, 0x9100), (0xB002, 0x9140), (0xB004, 0x9180), (0xB005, 0x91C0)],
            [(0xB000, 0)], [(0xB000, 1)])
    a.at(0x200)
    a.label("start")
    a.clear(0x8000, 0x10)
    a.copy(0x1000, 0x9000, 0x800)            # Characters and their colours
    a.copy(0x2000, 0x9800, 0x80)             # Sprites
    a.copy(0x2100, 0x9C00, 0x100)            # Palette
    a.poke(0x9A00, 8), a.poke(0x9A01, 5)     # Pairs 6 to 8 are large sprites
    a.poke(0x9E00, 0x10 | rng.randrange(8))  # One of the background pictures
    a.poke(0xB004, flip)
    a.poke(0xB800, 93)                       # Sound command
    a.poke(0xB000, 1)
    a.label("loop"), a.ld_a_mem(0xB003), a.jr("loop")   # watchdog
    code = a.done()
    rom[0][:len(code)] = code
    # MAME 0.264, which this is compared with, goes by an older reading of the board than the one the code here
    # follows (0.283): there a sprite is large when its code has the top bit, and a flipped large one is placed by
    # bit 5 of its colour byte. The sprites are made up so that both readings give the same picture.
    for n in range(32):
        at = 0x2000 + n * 4
        large = 6 <= n >> 1 <= 8
        if large and not n & 1:
            rom[0][at] = 0xA0 | rom[0][at] & 0x1F
            rom[0][at + 1] |= 0x20
        else:
            rom[0][at] &= 0x7F
            rom[0][at + 1] &= ~0x20
            if large:                        # The second of a pair: off the picture in the older reading
                rom[0][at + 2] = 241 if flip else 0
    # Sound: every picture the interrupt looks for a command; the main loop makes it the pitch of the third chip
    a = Asm()
    a.db(0xF3), a.ld_sp(0x4400), a.jp("start")
    a.at(0x66)
    a.db(0xF5), a.ld_a_mem(0x6000), a.db(0xB7), a.jr_z("none")   # push af; or a
    a.ld_mem_a(0x4000)
    a.label("none")
    a.db(0xF1, 0xED, 0x45)                                        # pop af; retn
    a.at(0x100)
    a.label("start")
    a.clear(0x4000, 4)
    for chip in (0x00, 0x10, 0x80):
        a.db(0x3E, 7, 0xD3, chip, 0x3E, 0x3F, 0xD3, chip + 1)     # all channels off
    for reg, v in ((7, 0x3E), (0, 200), (1, 0), (8, AY_VOLUME)):
        a.db(0x3E, reg, 0xD3, 0x80, 0x3E, v, 0xD3, 0x81)
    a.label("loop"), a.ld_a_mem(0x4000), a.db(0xB7), a.jr_z("loop")
    a.db(0x47, 0xAF, 0xD3, 0x80, 0x78, 0xD3, 0x81)               # register 0 = the command
    a.jr("loop")
    code = a.done()
    rom[1][:len(code)] = code


@board("timeplt", "timepltc", "timeplta")
def timeplt(rom, rng, flip):
    # Regions: 0 program, 1 sound program, 3 characters, 4 sprites, 5 colour PROMs
    a = Asm()
    a.db(0xF3), a.ld_sp(0xB000), a.jp("start")
    a.at(0x66)
    handler(a, 0xA800, [(0xC300, 0xA500), (0xC320, 0xA540), (0xC360, 0xA580), (0xC200, 0xA5C0)],
            [(0xC300, 0)], [(0xC300, 1)])
    a.at(0x200)
    a.label("start")
    a.clear(0xA800, 0x10)
    a.copy(0x1000, 0xA000, 0x800)            # Colours, then characters
    a.copy(0x1800, 0xB000, 0x100)            # Sprites: place and picture
    a.copy(0x1900, 0xB400, 0x100)            # Sprites: colour and line
    a.poke(0xC302, 0 if flip else 1), a.poke(0xC308, 1), a.poke(0xC306, 0)
    a.poke(0xC000, 93)                       # Sound command: the sound program below makes it the pitch
    a.poke(0xC304, 0), a.poke(0xC304, 1)     # Interrupt the sound CPU
    a.poke(0xC300, 1)
    # As the game does for its clouds: one sprite is somewhere else in the lower half of the picture
    a.label("loop"), a.ld_mem_a(0xC200)      # watchdog
    a.ld_a_mem(0xC000), a.db(0xFE, 128, 0x9F, 0xE6, 0x60, 0xC6, 0x40)   # cp 128; sbc a,a; and 60h; add a,40h
    a.ld_mem_a(0xB03E), a.jr("loop")
    code = a.done()
    rom[0][:len(code)] = code
    rom[0][0x193F] = 121                     # That sprite lies across the middle line
    timeplt_sound(rom)


def timeplt_sound(rom, stack=0x3400):
    a = Asm()
    a.db(0xF3), a.ld_sp(stack), a.jp("start")
    a.at(0x38)
    a.ld_a(14), a.ld_mem_a(0x5000), a.ld_a_mem(0x4000), a.db(0x47)   # b = port A of the first chip: the command
    a.db(0xAF), a.ld_mem_a(0x5000), a.db(0x78), a.ld_mem_a(0x4000), a.db(0xFB, 0xC9)   # register 0 = b; ei; ret
    a.at(0x100)
    a.label("start")
    for chip in (0x4000, 0x6000):
        a.ld_a(7), a.ld_mem_a(chip + 0x1000), a.ld_a(0x3F), a.ld_mem_a(chip)   # all channels off
    for reg, v in ((7, 0x3E), (0, 200), (1, 0), (8, AY_VOLUME)):
        a.ld_a(reg), a.ld_mem_a(0x5000), a.ld_a(v), a.ld_mem_a(0x4000)
    a.db(0xED, 0x56, 0xFB)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[1][:len(code)] = code


@board("pooyan", "pooyans", "pootan")
def pooyan(rom, rng, flip):
    # Regions: 0 program, 1 sound program (the same as Time Pilot's test), 3 characters, 4 sprites, 5 colour PROMs
    a = Asm()
    a.db(0xF3), a.ld_sp(0x9000), a.jp("start")
    a.at(0x66)
    handler(a, 0x8800, [(0xA080, 0x8500), (0xA0A0, 0x8540), (0xA0E0, 0x8580), (0xA000, 0x85C0)],
            [(0xA180, 0)], [(0xA180, 1)])
    a.at(0x200)
    a.label("start")
    a.clear(0x8800, 0x10)
    a.copy(0x1000, 0x8000, 0x800)            # Colours, then characters
    a.copy(0x1800, 0x9000, 0x100)            # Sprites: place and picture
    a.copy(0x1900, 0x9400, 0x100)            # Sprites: colour and line
    a.poke(0xA187, 0 if flip else 1), a.poke(0xA182, 0)
    a.poke(0xA100, 93)                       # Sound command
    a.poke(0xA181, 0), a.poke(0xA181, 1)     # Interrupt the sound CPU
    a.poke(0xA180, 1)
    a.label("loop"), a.ld_mem_a(0xA000), a.jr("loop")   # watchdog
    code = a.done()
    rom[0][:len(code)] = code
    timeplt_sound(rom)


@board("mrdo", "mrdot")
def mrdo(rom, rng, flip):
    # Regions: 0 program, 3 front characters, 4 back characters, 5 sprites, 6 colour PROMs
    a = Asm()
    a.db(0xF3), a.ld_sp(0xF000), a.jp("start")
    a.at(0x38)
    handler(a, 0xE000, [(0xA000, 0x8D00), (0xA001, 0x8D40), (0xA002, 0x8D80), (0xA003, 0x8DC0)])
    a.at(0x200)
    a.label("start")
    a.clear(0xE000, 0x10)
    a.copy(0x1000, 0x8000, 0x1000)           # Back layer, then front layer: colours and characters of each
    a.copy(0x2000, 0x9000, 0x100)            # Sprites
    a.poke(0x9800, flip)
    a.poke(0xF000, rng.randrange(256)), a.poke(0xF800, rng.randrange(256))   # The back layer's place
    for chip in (0x9801, 0x9802):
        for v in (0x9F, 0xBF, 0xDF, 0xFF):   # all four voices off
            a.poke(chip, v)
    a.poke(0x9801, 0x80), a.poke(0x9801, 0x08), a.poke(0x9801, 0x90)   # 4.1 MHz / 32 / 128 = 1001 Hz
    a.db(0xED, 0x56, 0xFB)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[0][:len(code)] = code


@board("ladybug")
def ladybug(rom, rng, flip):
    # Regions: 0 program, 3 characters, 4 sprites, 5 colour PROMs. The board has no interrupt for each picture:
    # the program watches the blanking bit and calls the usual handler itself. A coin is an NMI.
    a = Asm()
    a.db(0xF3), a.ld_sp(0x7000), a.jp("start")
    a.at(0x66)
    a.db(0xED, 0x45)                         # retn
    a.at(0x100)
    a.label("tick")
    handler(a, 0x6000, [(0x9000, 0xD100), (0x9001, 0xD140), (0x9002, 0xD180), (0x9003, 0xD1C0)])
    a.at(0x200)
    a.label("start")
    a.clear(0x6000, 0x10)
    a.copy(0x1000, 0xD000, 0x800)            # Characters, then their colours
    a.copy(0x1800, 0x7000, 0x400)            # Sprites
    a.poke(0xA000, flip)
    for chip in (0xB000, 0xC000):
        for v in (0x9F, 0xBF, 0xDF, 0xFF):   # all four voices off
            a.poke(chip, v)
    a.poke(0xB000, 0x8D), a.poke(0xB000, 0x07), a.poke(0xB000, 0x90)   # 4 MHz / 32 / 125 = 1000 Hz
    a.label("loop"), a.ld_a_mem(0x9001), a.db(0xE6, 0x80), a.jr_z("loop")      # until the beam leaves the picture
    a._abs(0xCD, "tick"), a.db(0xF3)
    a.label("shown"), a.ld_a_mem(0x9001), a.db(0xE6, 0x80), a.jr_nz("shown")  # until it is back
    a.jr("loop")
    code = a.done()
    rom[0][:len(code)] = code


def cross01(data):
    """What a ROM has to hold when its socket has data lines 0 and 1 crossed."""
    return bytes((v & 0xFC) | (v & 1) << 1 | (v >> 1 & 1) for v in data)


@board("frogger", "froggers1", "froggers2")
def frogger(rom, rng, flip):
    # Regions: 0 program, 1 sound program, 3 graphics, 4 colour PROM
    a = Asm()
    a.db(0xF3), a.ld_sp(0x8800), a.jp("start")
    a.at(0x66)
    handler(a, 0x8000, [(0xE000, 0xA900), (0xE002, 0xA940), (0xE004, 0xA980)], [(0xB808, 0)], [(0xB808, 1)])
    a.at(0x200)
    a.label("start")
    a.clear(0x8000, 0x10)
    a.copy(0x1000, 0xA800, 0x400)
    a.copy(0x1400, 0xB000, 0x60)             # Scroll and colour of each column, then eight sprites
    a.poke(0xE006, 0x9B), a.poke(0xD006, 0x89)   # 8255s: all inputs; A and B outputs
    a.poke(0xD000, 93)                       # Sound command: the sound program below makes it the pitch
    a.poke(0xD002, 0x08), a.poke(0xD002, 0x00)   # Interrupt the sound CPU
    a.poke(0xB80C, flip), a.poke(0xB810, flip), a.poke(0xB808, 1)
    a.label("loop"), a.ld_a_mem(0x8800), a.jr("loop")   # watchdog
    code = a.done()
    rom[0][:len(code)] = code
    a = Asm()
    a.db(0xF3), a.ld_sp(0x4400), a.jp("start")
    a.at(0x38)
    a.db(0x3E, 14, 0xD3, 0x80, 0xDB, 0x40, 0x47)    # b = port A of the AY: the command
    a.db(0xAF, 0xD3, 0x80, 0x78, 0xD3, 0x40, 0xFB, 0xC9)   # register 0 = b; ei; ret
    a.at(0x100)
    a.label("start")
    for reg, v in ((7, 0x3E), (0, 200), (1, 0), (8, AY_VOLUME)):
        a.db(0x3E, reg, 0xD3, 0x80, 0x3E, v, 0xD3, 0x40)
    a.db(0xED, 0x56, 0xFB)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[1][:len(code)] = code
    rom[1][:0x800] = cross01(rom[1][:0x800])


KONAMI = {  # Where each layout keeps things: stack, memory, picture, objects, 8255s (a step apart), switches
    "theend": dict(sp=0x4800, ram=0x4000, vram=0x4800, obj=0x5000, ppi0=0x8100, ppi1=0x8200, step=1,
                   irq=0x6801, flip=(0x6806, 0x6807), on=(0x6803, 0x6804), dog=0x7000),
    "scobra": dict(sp=0x8800, ram=0x8000, vram=0x8800, obj=0x9000, ppi0=0x9800, ppi1=0xA000, step=1,
                   irq=0xA801, flip=(0xA806, 0xA807), on=(0xA803, 0xA804), dog=0xB000),
    "turtles": dict(sp=0x8800, ram=0x8000, vram=0x9000, obj=0x9800, ppi0=0xB000, ppi1=0xB800, step=0x10,
                    irq=0xA008, flip=(0xA018, 0xA010), on=(0xA000, 0xA028), dog=0xA800),
}
KONAMI_SETS = {"scramble": "theend", "theend": "theend", "scobra": "scobra", "armorcar": "scobra",
               "moonwar": "scobra", "rescue": "scobra", "minefld": "scobra", "superbon": "scobra",
               "tazmania": "scobra",
               "losttomb": "scobra", "anteater": "scobra", "turtles": "turtles", "amidar": "turtles"}


@board(*KONAMI_SETS)
def scramble(rom, rng, flip, name="scramble"):
    # Regions: 0 program, 1 sound program, 3 graphics, 4 colour PROM
    k = KONAMI[KONAMI_SETS[name]]
    p0, p1, st, v = k["ppi0"], k["ppi1"], k["step"], k["vram"]
    a = Asm()
    a.db(0xF3), a.ld_sp(k["sp"]), a.jp("start")
    a.at(0x66)
    handler(a, k["ram"], [(p0, v + 0x100), (p0 + st, v + 0x140), (p0 + 2 * st, v + 0x180), (p1 + 2 * st, v + 0x1C0)],
            [(k["irq"], 0)], [(k["irq"], 1)])
    a.at(0x200)
    a.label("start")
    a.clear(k["ram"], 0x10)
    a.copy(0x1000, v, 0x400)
    a.copy(0x1400, k["obj"], 0x80)           # Scroll and colour of each column, eight sprites, eight shots
    a.poke(p0 + 3 * st, 0x9B), a.poke(p1 + 3 * st, 0x88)   # 8255s: all inputs; A, B and low C outputs
    for nibble in (3, 9, 6):                 # The protection chip of Scramble and The End: answers 4, then flips a bit
        a.poke(p1 + 2 * st, nibble)
    a.poke(p1, 93)                           # Sound command: the sound program below makes it the pitch
    a.poke(p1 + st, 0x08), a.poke(p1 + st, 0x00)   # Interrupt the sound CPU
    a.poke(k["flip"][0], flip), a.poke(k["flip"][1], flip)
    a.poke(k["on"][0], 1)                    # Blue background (Turtles: its red part)
    a.poke(k["on"][1], 1)                    # Stars (Turtles: the background's blue part)
    a.poke(k["irq"], 1)
    a.label("loop"), a.ld_a_mem(k["dog"]), a.jr("loop")   # watchdog
    code = a.done()
    rom[0][:len(code)] = code
    a = Asm()
    a.db(0xF3), a.ld_sp(0x8400), a.jp("start")
    a.at(0x38)
    a.db(0x3E, 14, 0xD3, 0x40, 0xDB, 0x80, 0x47)    # b = port A of the first AY: the command
    a.db(0xAF, 0xD3, 0x40, 0x78, 0xD3, 0x80, 0xFB, 0xC9)   # register 0 = b; ei; ret
    a.at(0x100)
    a.label("start")
    for reg, v in ((7, 0x3E), (0, 200), (1, 0), (8, AY_VOLUME)):
        a.db(0x3E, reg, 0xD3, 0x40, 0x3E, v, 0xD3, 0x80)
    for reg, v in ((7, 0x3F), (8, 0)):       # Second AY: silent
        a.db(0x3E, reg, 0xD3, 0x10, 0x3E, v, 0xD3, 0x20)
    a.db(0xED, 0x56, 0xFB)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[1][:len(code)] = code
    if name == "superbon":                   # Its first ROM is XORed by two address lines: garble the program to match
        for i in range(0x1000):
            rom[0][i] ^= (0x10 if i & 0x80 else 0x12) if i & 0x200 else (0x82 if i & 0x80 else 0x92)
    if name in ("rescue", "minefld"):
        # MAME 0.264 gives these two the older blue gun weights (0x4F, 0xA8); the code follows MAME 0.283's
        # (0x52, 0xAD). The made-up colours keep the blue gun off so the rest of the picture compares exactly.
        rom[4][:] = bytes(v & 0x3F for v in rom[4])


@board("1942", "1942a", "1942b")
def capcom1942(rom, rng, flip):
    # Regions: 0 program, 1 sound program, 3 characters, 4 background, 5 sprites, 6 PROMs, 7 banked program ROMs
    # The interrupt PROM (at 600 in region 6): MAME 0.264 does not read it and interrupts at fixed lines, six lines
    # earlier than the real PROM says. A PROM with those lines makes this code do the same as that MAME.
    rom[6][0x600:0x700] = bytes(0x100)
    for line, v in ((38, 0x04), (103, 0x0D), (169, 0x04), (234, 0x0E)):
        rom[6][0x600 + line] = v
    a = Asm()
    a.db(0xF3), a.ld_sp(0xF000), a.jp("start")
    a.at(0x08), a.jp("mid")
    a.at(0x10), a.jp("irq")
    a.at(0x20)
    a.label("mid")                            # Mid-picture interrupt: count them where the picture shows it
    a.db(0xF5), a.ld_a_mem(0xE001), a.db(0x3C), a.ld_mem_a(0xE001), a.ld_mem_a(0xD080), a.db(0xF1, 0xFB, 0xC9)
    a.label("irq")
    handler(a, 0xE000, [(0xC000, 0xD100), (0xC001, 0xD140), (0xC002, 0xD180), (0xC003, 0xD1C0), (0xC004, 0xD200)])
    a.at(0x200)
    a.label("start")
    a.clear(0xE000, 0x10)
    a.copy(0x1000, 0xD000, 0x800)
    a.copy(0x1800, 0xD800, 0x400)
    a.copy(0x1C00, 0xCC00, 0x80)
    a.poke(0xC802, rng.randrange(256)), a.poke(0xC803, rng.randrange(2)), a.poke(0xC805, rng.randrange(4))
    a.poke(0xC806, 1 + flip), a.ld_a_mem(0x8000), a.ld_mem_a(0xD3A0)   # A byte of the banked ROM, on the screen
    a.poke(0xC800, 93)                        # Sound command: the sound program below makes it the pitch
    a.poke(0xC804, flip << 7)
    a.db(0xED, 0x46, 0xFB)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[0][:len(code)] = code
    a = Asm()
    a.db(0xF3), a.ld_sp(0x4800), a.jp("start")
    a.at(0x38)
    a.ld_a_mem(0x6000), a.db(0x47), a.poke(0x8000, 0), a.db(0x78), a.ld_mem_a(0x8001), a.db(0xFB, 0xC9)
    a.at(0x100)
    a.label("start")
    for reg, v in ((7, 0x3E), (0, 200), (1, 0), (8, AY_VOLUME)):
        a.poke(0x8000, reg), a.poke(0x8001, v)
    a.poke(0xC000, 7), a.poke(0xC001, 0x3F)
    a.db(0xED, 0x56, 0xFB)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[1][:len(code)] = code


@board("pbaction")
def pbaction(rom, rng, flip):
    # Regions: 0 program, 1 sound program, 3 characters, 4 background, 5 sprites
    a = Asm()
    a.db(0xF3), a.ld_sp(0xD000), a.jp("start")
    a.at(0x66)
    handler(a, 0xC000, [(0xE600, 0xD100), (0xE602, 0xD140), (0xE604, 0xD180), (0xE605, 0xD1C0)],
            [(0xE600, 0)], [(0xE600, 1)])
    a.at(0x200)
    a.label("start")
    a.clear(0xC000, 0x10)
    a.copy(0x1000, 0xD000, 0x1000)           # Both layers with their colours
    a.copy(0x2000, 0xE000, 0x80)             # Sprites, small and big
    a.copy(0x2100, 0xE400, 0x200)            # Palette
    a.poke(0xE604, flip), a.poke(0xE606, rng.randrange(256))
    a.poke(0xE800, 93)                       # Sound command
    a.poke(0xE600, 1)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[0][:len(code)] = code
    # Sound: the command arrives as a pulse on the CTC's first channel and sets the pitch. The second channel
    # is a timer whose 50th interrupt, 0.43 s in, lowers the pitch: 269 Hz in the end only if both worked.
    a = Asm()
    a.db(0xF3), a.ld_sp(0x4800), a.jp("start")
    a.at(0x100)
    a.label("start")
    a.clear(0x4000, 4)
    a.db(0x3E, 0x02, 0xED, 0x47)             # ld a,2; ld i,a: vectors at 0200
    for port, v in ((0, 0x00), (0, 0xD5), (0, 1), (1, 0xA5), (1, 100),
                    (0x10, 7), (0x11, 0x3E), (0x10, 0), (0x11, 200), (0x10, 1), (0x11, 0), (0x10, 8), (0x11, AY_VOLUME)):
        a.db(0x3E, v, 0xD3, port)
    a.db(0xED, 0x5E, 0xFB)
    a.label("loop"), a.jr("loop")
    a.label("command")
    a.ld_a_mem(0x8000), a.db(0x47, 0xAF, 0xD3, 0x10, 0x78, 0xD3, 0x11, 0xFB, 0xED, 0x4D)
    a.label("timer")
    a.db(0xF5), a.ld_a_mem(0x4000), a.db(0x3C), a.ld_mem_a(0x4000), a.db(0xFE, 50), a.jr_nz("early")
    a.db(0x3E, 1, 0xD3, 0x10, 0x3E, 1, 0xD3, 0x11)
    a.label("early")
    a.db(0xF1, 0xFB, 0xED, 0x4D)
    a.at(0x200)
    a._abs(0x00, "command")                  # nop + address: the table starts one byte on
    code = bytearray(a.done())
    table = code[0x201:0x203] + bytes((a.labels["timer"] & 0xFF, a.labels["timer"] >> 8))
    code[0x200:0x204] = table
    rom[1][:len(code)] = code


@board("rallyx", "nrallyx")
def rallyx(rom, rng, flip, name="rallyx"):
    # Regions: 0 program, 3 characters and sprites, 4 dot shapes, 5 colour PROMs, 6 waveforms (left random)
    a = Asm()
    a.db(0xF3), a.ld_sp(0xA000), a.jp("start")
    a.at(0x100)
    a.label("irq")
    handler(a, 0x9800, [(0xA000, 0x8540), (0xA080, 0x8580), (0xA100, 0x85C0)], [(0xA181, 0)], [(0xA181, 1)])
    a.at(0x200)
    a.label("start")
    a.clear(0x9800, 0x10)
    a.copy(0x1000, 0x8000, 0x1000)           # Radar, playfield, their colours, sprites and dots
    a.copy(0x2000, 0xA000, 0x10)             # Dot shapes and the ninth bit of where they are
    a.poke(0xA130, rng.randrange(256)), a.poke(0xA140, rng.randrange(256))
    for reg, v in ((0x05, 1), (0x11, 0), (0x12, 5), (0x13, 1), (0x14, 0), (0x15, 9)):  # one voice
        a.poke(0xA100 + reg, v)
    a.poke(0xA183, flip), a.poke(0xA186, 1)  # flip, coin slot open
    a.ld_a(0x0E), a.db(0xED, 0x47)           # ld i,a: vectors at 0e00
    a.ld_a(0x40), a.db(0xD3, 0)              # out (0),a
    a.db(0xED, 0x5E), a.poke(0xA181, 1), a.db(0xFB)  # im 2; ei
    a.label("loop"), a.ld_mem_a(0xA080), a.jr("loop")   # watchdog
    a.at(0xE40), a._abs(0x00, "irq")         # table entry, one byte early
    code = a.done()
    code = code[:0xE40] + bytes((0x00, 0x01))
    rom[0][:len(code)] = code
    # Sprites in the upper half and blips in the lower: where a blip lies on a sprite MAME shows the sprite's colour
    # dimmed, and the board (by MAME's own notes) the same colour number from the palette's second half
    for offs in range(0x14, 0x20, 2):
        rom[0][0x1800 + offs] = rng.randrange(125, 234)
    for offs in range(0x14, 0x20):
        rom[0][0x1820 + offs] = rng.randrange(17, 108)
    if name == "nrallyx":                    # Each program ROM holds two halves that sit 4 KB apart
        for file, halves in enumerate(((0x00, 0x10), (0x08, 0x18), (0x20, 0x30), (0x28, 0x38))):
            for n, at in enumerate(halves):
                start = 0x4000 + file * 0x1000 + n * 0x800
                rom[0][start:start + 0x800] = rom[0][at * 0x100:at * 0x100 + 0x800]


@board("jungler", "locomotn", "tactcian", "commsega")
def jungler(rom, rng, flip, name="jungler"):
    # Konami's games on the Rally-X video board. Regions: 0 program, 1 sound program (Time Pilot's sound board with
    # its memory at 2000), 3 characters and sprites, 4 dot shapes, 5 colour PROMs
    a = Asm()
    a.db(0xF3), a.ld_sp(0xA000), a.jp("start")
    a.at(0x66)                               # The picture interrupt is the NMI here
    handler(a, 0x9800, [(0xA000, 0x8540), (0xA080, 0x8580), (0xA100, 0x85C0), (0xA180, 0x8600)], [(0xA181, 0)], [(0xA181, 1)])
    a.at(0x200)
    a.label("start")
    a.clear(0x9800, 0x10)
    a.copy(0x1000, 0x8000, 0x1000)           # Radar, playfield, their colours, sprites and dots
    a.copy(0x2000, 0xA030, 0x10)             # Dot shapes and the ninth bit of where they are (any A0xx address)
    a.poke(0xA130, rng.randrange(256)), a.poke(0xA140, rng.randrange(256))
    a.poke(0xA100, 93)                       # Sound command: the sound program makes it the pitch
    a.poke(0xA180, 0), a.poke(0xA180, 1)     # Interrupt the sound CPU
    a.poke(0xA182, 0), a.poke(0xA183, flip), a.poke(0xA187, 1)  # not muted, flip, stars
    a.poke(0xA181, 1)
    a.label("loop"), a.ld_mem_a(0xA080), a.jr("loop")   # watchdog
    code = a.done()
    rom[0][:len(code)] = code
    first = 0 if name == "commsega" else 0x14
    for offs in range(first, 0x20, 2):       # As in the Rally-X test: sprites above, blips below
        rom[0][0x1800 + offs] = rng.randrange(125, 234)
    for offs in range(first, 0x20):
        rom[0][0x1820 + offs] = rng.randrange(17, 108)
    timeplt_sound(rom, 0x2400)


@board("higemaru")
def higemaru(rom, rng, flip):
    # Regions: 0 program, 3 characters, 4 sprites, 5 colour PROMs, 6 the PROM that times the interrupts
    a = Asm()
    a.db(0xF3), a.ld_sp(0xF000), a.jp("start")
    a.at(0x08), a.db(0xFB, 0xC9)             # The mid-picture interrupt (MAME 0.264 has the two the other way round:
    a.at(0x10), a.jp("tick")                 # its end-of-picture one comes here at line 0, which shows the same)
    a.at(0x100)
    a.label("tick")
    handler(a, 0xE000, [(0xC000, 0xD140), (0xC001, 0xD180), (0xC002, 0xD1C0), (0xC003, 0xD200), (0xC004, 0xD240)])
    a.at(0x200)
    a.label("start")
    a.clear(0xE000, 0x10)
    a.copy(0x1000, 0xD000, 0x800)            # Characters, then their colours
    a.copy(0x1800, 0xD880, 0x180)            # Sprites
    a.poke(0xC800, flip << 7)
    for chip in (0xC801, 0xC803):
        a.poke(chip, 7), a.poke(chip + 1, 0x3F)
    for reg, v in ((7, 0x3E), (0, 150), (1, 0), (8, AY_VOLUME)):
        a.poke(0xC801, reg), a.poke(0xC802, v)
    a.db(0xFB)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[0][:len(code)] = code
    rom[6][:] = bytes(0x0D if line == 109 else 0x0E if line == 240 else rng.choice((1, 2, 5, 6)) for line in range(256))


@board("vulgus")
def vulgus(rom, rng, flip):
    # Regions: 0 program, 1 sound program, 3 characters, 4 background, 5 sprites, 6 colour PROMs, 7 interrupt PROM.
    # MAME 0.264 does not read the interrupt PROM: it interrupts the main CPU where the picture ends and the sound
    # CPU eight times a picture, which is what this PROM says too.
    rom[6][:] = bytes(v & 15 for v in rom[6])     # The PROMs are four bits wide
    rom[7][:] = bytes(0x100)
    for line, v in ((44, 0x04), (109, 0x0D), (175, 0x04), (240, 0x0E)):
        rom[7][line] = v
    for line in (12, 77, 142, 208):
        rom[7][line] = 0x04
    a = Asm()
    a.db(0xF3), a.ld_sp(0xF000), a.jp("start")
    a.at(0x08), a.db(0xFB, 0xC9)              # Mid-picture interrupt (not in MAME 0.264)
    a.at(0x10), a.jp("irq")
    a.at(0x20)
    a.label("irq")
    handler(a, 0xE000, [(0xC000, 0xD100), (0xC001, 0xD140), (0xC002, 0xD180), (0xC003, 0xD1C0), (0xC004, 0xD200)])
    a.at(0x200)
    a.label("start")
    a.clear(0xE000, 0x10)
    a.copy(0x1000, 0xD000, 0x1000)            # Characters and background, each with its colours
    a.copy(0x2000, 0xCC00, 0x80)              # Sprites
    a.poke(0xC802, rng.randrange(256)), a.poke(0xC803, rng.randrange(256))
    a.poke(0xC902, rng.randrange(2)), a.poke(0xC903, rng.randrange(2)), a.poke(0xC805, rng.randrange(4))
    a.poke(0xC800, 93)                        # Sound command: the sound program below makes it the pitch
    a.poke(0xC804, flip << 7)
    a.db(0xED, 0x46, 0xFB)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[0][:len(code)] = code
    a = Asm()
    a.db(0xF3), a.ld_sp(0x4800), a.jp("start")
    a.at(0x38)
    a.ld_a_mem(0x6000), a.db(0x47), a.poke(0x8000, 0), a.db(0x78), a.ld_mem_a(0x8001), a.db(0xFB, 0xC9)
    a.at(0x100)
    a.label("start")
    for reg, v in ((7, 0x3E), (0, 200), (1, 0), (8, AY_VOLUME)):
        a.poke(0x8000, reg), a.poke(0x8001, v)
    a.poke(0xC000, 7), a.poke(0xC001, 0x3F)
    a.db(0xED, 0x56, 0xFB)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[1][:len(code)] = code


@board("exedexes", "savgbees")
def exedexes(rom, rng, flip):
    # Regions: 0 program, 1 sound program, 2 the two background maps, 3 characters, 4 back tiles, 5 front tiles,
    # 6 sprites, 7 PROMs (interrupt lines at 800). The board cannot turn its picture over: the second run shows
    # the layers without the characters over them instead.
    # MAME 0.264 does not read the interrupt PROM: main CPU at lines 240 and 0, sound CPU 240 times a second.
    rom[7][0x800:0x900] = bytes(0x100)
    for line, v in ((0, 0x0D), (65, 0x04), (131, 0x04), (196, 0x04), (240, 0x0A)):
        rom[7][0x800 + line] = v
    a = Asm()
    a.db(0xF3), a.ld_sp(0xF000), a.jp("start")
    a.at(0x08), a.db(0xFB, 0xC9)
    a.at(0x10), a.jp("irq")
    a.at(0x20)
    a.label("irq")
    handler(a, 0xE000, [(0xC000, 0xD100), (0xC001, 0xD140), (0xC002, 0xD180), (0xC003, 0xD1C0), (0xC004, 0xD200)])
    a.at(0x200)
    a.label("start")
    a.clear(0xE000, 0x10)
    a.copy(0x1000, 0xD000, 0x800)             # Characters and their colours
    a.copy(0x2000, 0xF000, 0x1000)            # Sprites
    for reg in range(6):
        a.poke(0xD800 + reg, rng.randrange(256))
    a.poke(0xD807, 0x70)
    a.poke(0xC800, 93)                        # Sound command: the sound program below makes it the pitch
    a.poke(0xC804, 0 if flip else 0x80)
    a.db(0xED, 0x46, 0xFB)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[0][:len(code)] = code
    a = Asm()
    a.db(0xF3), a.ld_sp(0x4800), a.jp("start")
    a.at(0x38)
    a.ld_a_mem(0x6000), a.db(0x47), a.poke(0x8000, 0), a.db(0x78), a.ld_mem_a(0x8001), a.db(0xFB, 0xC9)
    a.at(0x100)
    a.label("start")
    for reg, v in ((7, 0x3E), (0, 200), (1, 0), (8, AY_VOLUME)):
        a.poke(0x8000, reg), a.poke(0x8001, v)
    for v in (0x9F, 0xBF, 0xDF, 0xFF, 0x88, 0x0C, 0x90):
        a.poke(0x8002, v)
    for v in (0x9F, 0xBF, 0xDF, 0xFF, 0x8C, 0x12, 0x92):
        a.poke(0x8003, v)
    a.db(0xED, 0x56, 0xFB)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[1][:len(code)] = code


@board("ckong")
def ckong(rom, rng, flip):
    # Regions: 0 program, 3 characters and sprites, 4 big sprite characters, 5 colour PROMs, 6 voice ROM
    for i in range(0x2000):                   # Voice ROM: a square wave, 16 half bytes up and 16 down, no end mark
        rom[6][i] = 0xFF if i & 8 else 0x00
    a = Asm()
    a.db(0xF3), a.ld_sp(0x6C00), a.jp("start")
    a.at(0x66)
    handler(a, 0x6000, [(0xA000, 0x9100), (0xA800, 0x9140), (0xB000, 0x9180), (0xB800, 0x91C0)])
    a.at(0x200)
    a.label("start")
    a.clear(0x6000, 0x10)
    a.copy(0x1000, 0x9000, 0x400)             # Characters
    a.copy(0x1400, 0x9C00, 0x400)             # Their colours, flips and character banks
    a.copy(0x1800, 0x9800, 0x100)             # Column scroll, sprites, big sprite control
    a.copy(0x1900, 0x8800, 0x100)             # The big sprite's characters
    a.poke(0x98DC, rng.randrange(2)), a.poke(0x98DD, rng.randrange(64))
    a.poke(0x98DE, rng.randrange(256)), a.poke(0x98DF, rng.randrange(256))
    a.poke(0xA001, flip), a.poke(0xA002, flip ^ rng.randrange(2))
    for reg, v in ((7, 0x3E), (0, 96), (1, 0), (8, AY_VOLUME), (14, 0), (15, 0)):   # A tone; voice from the ROM's start
        a.ld_a(reg), a.db(0xD3, 0x08), a.ld_a(v), a.db(0xD3, 0x09)
    a.poke(0xA800, 0xF0), a.poke(0xB000, 0x14)                               # Voice: 48,000 half bytes a second
    a.poke(0xA004, 0), a.poke(0xA004, 1)
    a.poke(0xA000, 1)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[0][:len(code)] = code


def mcs48(lines):
    """A page-0 MCS-48 program from (label or None, bytes or (opcode, label)) pairs."""
    labels, pc = {}, 0
    for label, item in lines:
        if isinstance(item, int):          # Move on to this address
            pc = item
        if label:
            labels[label] = pc
        if not isinstance(item, int):
            pc += len(item)
    out, pc = bytearray(0x100), 0
    for _, item in lines:
        if isinstance(item, int):
            pc = item
            continue
        for v in item:
            out[pc] = labels[v] if isinstance(v, str) else v
            pc += 1
    return out


@board("dkong", "dkongo", "dkongj", "dkongjr")
def dkong(rom, rng, flip, name="dkong"):
    # Regions: 0 program, 1 sound program (8035) and tune ROM, 3 characters, 4 sprites, 5 PROMs
    jr = name == "dkongjr"
    bank = rng.randrange(2)
    a = Asm()
    a.db(0xF3), a.ld_sp(0x6C00), a.jp("start")
    a.at(0x66)
    # As the game does every frame: set the 8257 up and have it copy the sprite list
    for address, v in ((0x7808, 0x53), (0x7800, 0x00), (0x7800, 0x69), (0x7801, 0x80), (0x7801, 0x41),
                       (0x7802, 0x00), (0x7802, 0x70 + 2 * bank), (0x7803, 0x80), (0x7803, 0x81),
                       (0x7D85, 1), (0x7D85, 0)):
        a.poke(address, v)
    handler(a, 0x6000, [(0x7C00, 0x7500), (0x7D00, 0x7540), (0x7D80, 0x7580)], [(0x7D84, 0)], [(0x7D84, 1)])
    a.at(0x200)
    a.label("start")
    a.clear(0x6000, 0x10)
    a.copy(0x1000, 0x7400, 0x400)
    a.copy(0x1400, 0x6900, 0x180)
    a.poke(0x7D82, flip), a.poke(0x7D83, bank), a.poke(0x7D86, rng.randrange(2)), a.poke(0x7D87, rng.randrange(2))
    a.poke(0x7C00, rng.randrange(256))        # Sound command
    for bit in (3, 4, 5):                     # What the 8035 sees on P2.5, T1 and T0
        a.poke(0x7D00 + bit, rng.randrange(2))
    if jr:                                    # The character bank, and what the 8035 sees on P2.6 and P2.4
        a.poke(0x7C80, rng.randrange(2)), a.poke(0x7C81, rng.randrange(2)), a.poke(0x7D06, rng.randrange(2))
    a.poke(0x7D80, 1)                         # Its interrupt line
    a.poke(0x7D84, 1)
    a.label("loop"), a.jr("loop")
    code = a.done()
    rom[0][:len(code)] = code
    if jr:
        # The board's decoder scatters each program ROM's four quarters; the files hold them the other way round
        place = ((0x00, 0x08, 0x30, 0x38), (0x20, 0x48, 0x10, 0x58), (0x40, 0x28, 0x50, 0x18))
        for file, pieces in enumerate(place):
            for n, at in enumerate(pieces):
                start = 0x6000 + file * 0x2000 + n * 0x800
                rom[0][start:start + 0x800] = rom[0][at * 0x100:at * 0x100 + 0x800]
        # Its 8035 has nothing outside but the command: that, the two test pins and three bits of P2 set the pitch
        rom[1][:0x100] = mcs48([
            (None, (0x04, "start")),
            (None, 0x03), (None, (0xBE, 0x01, 0x15, 0x93)),
            (None, 0x07), (None, (0x04, "timer")),
            ("start", 0x10), (None, (0xBE, 0x00, 0xBF, 0x00, 0xBD, 40)),
            ("wait", (0xEF, "wait", 0xED, "wait")),
            (None, (0x23, 0xFF, 0x3A, 0x80, 0x53, 0x0F, 0xAA)),       # P2 all high; movx a,@r0; r2 = low half
            (None, (0x26, "t0_low", 0xFA, 0x03, 0x04, 0xAA)),
            ("t0_low", (0x56, "t1_high", 0xFA, 0x03, 0x02, 0xAA)),
            ("t1_high", (0x0A, 0x53, 0x70, 0x47, 0x6A, 0xAA)),        # in a,p2; bits 4 to 6; add
            (None, (0x05, 0x00, 0xFE, 0x6A, 0x03, 0x08, 0x37, 0x17, 0xAB, 0x62, 0x55, 0x25)),
            ("idle", (0x04, "idle")),
            ("timer", 0x60), (None, (0xFB, 0x62, 0xFC, 0x37, 0xAC, 0x39, 0x93)),
        ])
        return
    # The 8035 waits 50 ms, then adds up everything it can see: the command, a byte of the tune ROM, its two test
    # pins, P2.5, and whether the interrupt came. The sum sets the pitch of a square wave from its timer interrupt.
    program = mcs48([
        (None, (0x04, "start")),
        (None, 0x03), (None, (0xBE, 0x01, 0x15, 0x93)),           # mov r6,#1; dis i; retr
        (None, 0x07), (None, (0x04, "timer")),
        ("start", 0x10), (None, (0xBE, 0x00, 0xBF, 0x00, 0xBD, 40)),
        ("wait", (0xEF, "wait", 0xED, "wait")),
        (None, (0x23, 0xEF, 0x3A, 0x80, 0x53, 0x0F, 0xAA)),       # P2: command latch; movx a,@r0; r2 = low half
        (None, (0x23, 0xA3, 0x3A, 0xB8, 0x20, 0x80, 0x53, 0x07, 0x6A, 0xAA)),  # page 3 of the tune ROM, byte 20
        (None, (0x26, "t0_low", 0xFA, 0x03, 0x04, 0xAA)),
        ("t0_low", (0x56, "t1_high", 0xFA, 0x03, 0x02, 0xAA)),
        ("t1_high", (0x0A, 0x53, 0x20, 0xC6, "p25_low", 0xFA, 0x03, 0x08, 0xAA)),
        ("p25_low", (0x05, 0x00, 0xFE, 0x6A, 0x03, 0x08, 0x37, 0x17, 0xAB, 0x62, 0x55, 0x25)),
        ("idle", (0x04, "idle")),
        ("timer", 0x60), (None, (0xFB, 0x62, 0xFC, 0x37, 0xAC, 0x39, 0x93)),
    ])
    rom[1][:0x100] = program
    rom[1][0x800:0x1000] = rom[1][:0x800]


NAMCO_GALAXIAN = {  # The board the Konami ones come from: stack, memory, picture, objects, switches, latches
    "galaxian": dict(sp=0x4400, ram=0x4000, vram=0x5000, obj=0x5800, sw=(0x6000, 0x6800, 0x7000), irq=0x7001,
                     flip=(0x7006, 0x7007), stars=0x7004, dog=0x7800, bank=(), snd=0x6800, lfo=0x6004, pitch=0x7800),
    "mooncrst": dict(sp=0x8400, ram=0x8000, vram=0x9000, obj=0x9800, sw=(0xA000, 0xA800, 0xB000), irq=0xB000,
                     flip=(0xB006, 0xB007), stars=0xB004, dog=0xB800, bank=(0xA000, 0xA001, 0xA002), snd=0xA800,
                     lfo=0xA004, pitch=0xB800),
    "jumpbug": dict(sp=0x4800, ram=0x4000, vram=0x4800, obj=0x5000, sw=(0x6000, 0x6800, 0x7000, 0xB114), irq=0x7001,
                    flip=(0x7006, 0x7007), stars=0x7004, dog=0x6000, bank=(0x6002, 0x6003, 0x6004, 0x6006)),
}


@board(*NAMCO_GALAXIAN)
def galaxian(rom, rng, flip, name="galaxian"):
    # Regions: 0 program, 3 graphics, 4 colour PROM
    k = NAMCO_GALAXIAN[name]
    v = k["vram"]
    a = Asm()
    a.db(0xF3), a.ld_sp(k["sp"]), a.jp("start")
    a.at(0x66)
    handler(a, k["ram"], [(port, v + 0x100 + 0x40 * n) for n, port in enumerate(k["sw"])],
            [(k["irq"], 0)], [(k["irq"], 1)])
    a.at(0x200)
    a.label("start")
    a.clear(k["ram"], 0x10)
    a.copy(0x1000, v, 0x400)
    a.copy(0x1400, k["obj"], 0x80)           # Scroll and colour of each column, eight sprites, eight shots
    for address in k["bank"]:                # The banked quarter of the characters and sprites
        a.poke(address, 1)
    if name == "jumpbug":                    # One AY: a tone on channel A
        for reg, value in ((7, 0x3E), (0, 200), (1, 0), (8, AY_VOLUME)):
            a.poke(0x5900, reg), a.poke(0x5800, value)
    else:                                    # The note voice alone: 1.536 MHz / 100 / 16 through the counters
        a.poke(k["pitch"], 156)
        a.poke(k["snd"] + 6, 1)              # One of the two volume switches
    a.poke(k["flip"][0], flip), a.poke(k["flip"][1], flip)
    a.poke(k["stars"], 1)
    a.poke(k["irq"], 1)
    a.label("loop"), a.ld_a_mem(k["dog"]), a.jr("loop")   # watchdog
    code = a.done()
    rom[0][:len(code)] = code
    if name == "mooncrst":                   # Its program ROMs are scrambled: undo what the board will do
        for i in range(0x4000):
            d = rom[0][i]
            if not i & 1:
                d = (d & 0xBB) | (d & 0x04) << 4 | (d & 0x40) >> 4
            rom[0][i] = d ^ (0x40 if d & 0x02 else 0) ^ (0x04 if d & 0x20 else 0)
