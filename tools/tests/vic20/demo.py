#!/usr/bin/env python3
"""Writes a small VIC-20 cartridge and three stand-ins for Commodore's ROM files, so that the emulator can be tried
without any of them:  python tools/tests/vic20/demo.py <new folder>

  roms/basic.rom, roms/kernal.rom, roms/chars.rom   a KERNAL that only starts a cartridge, our own letters
  demo.prg                                          the cartridge: a ball follows the joystick, fire plays a tone and
                                                    colours the border, the space bar colours the paper

With the real ROM files the cartridge works too. Free to use: written for this project, GPL-2.0.
"""
import os, re, struct, sys


def assemble(text, start):
    """The little of a 6502 assembler that is needed here: one instruction a line, labels with a colon."""
    ops = {"lda#": 0xA9, "ldx#": 0xA2, "ldy#": 0xA0, "sta": 0x8D, "lda": 0xAD, "ldx": 0xAE, "sta,x": 0x9D, "lda,x": 0xBD, "and#": 0x29,
           "cmp#": 0xC9, "inc": 0xEE, "dec": 0xCE, "jmp": 0x4C, "jmp()": 0x6C, "jsr": 0x20, "rts": 0x60, "rti": 0x40,
           "sei": 0x78, "cld": 0xD8, "txs": 0x9A, "inx": 0xE8, "dex": 0xCA, "bne": 0xD0, "beq": 0xF0, "bpl": 0x10,
           "sta(),y": 0x91}
    labels = {}
    for final in (False, True):
        out, at = bytearray(), start
        for line in text.splitlines():
            line = line.split("//")[0].strip()
            if line.endswith(":"):
                labels[line[:-1]] = start + len(out)
            elif line.startswith("byte"):
                out += bytes(int(v, 0) for v in line[4:].split(","))
            elif line:
                op, _, arg = line.partition(" ")
                value = eval(arg, {}, labels) if arg and (final or not re.search("[a-z]{2}", arg)) else 0
                out.append(ops[op])
                if op[0] == "b":
                    out.append((value - (start + len(out) + 1)) & 0xFF if final else 0)
                elif op.endswith("#") or op == "sta(),y":
                    out.append(value & 0xFF)
                elif arg:
                    out += struct.pack("<H", value)
    return bytes(out)


CART = """
byte 9, 0xA0, 9, 0xA0, 0x41, 0x30, 0xC3, 0xC2, 0xCD
sei
cld
ldx# 0xFF
txs
ldx# 15
regs:
lda,x table
sta,x 0x9000
dex
bpl regs
ldx# 0
clear:
lda# 32
sta,x 0x1E00
sta,x 0x1F00
lda# 6
sta,x 0x9600
sta,x 0x9700
inx
bne clear
ldx# 0
title:
lda,x words
beq ports
sta,x 0x1E17
inx
bne title
ports:
lda# 0
sta 0x9113
lda# 10
sta 0x0210     // x of the ball
sta 0x0211     // y
loop:
lda 0x9004     // Below the picture
cmp# 130
bne loop
later:
lda 0x9004
cmp# 130
beq later
lda# 32
jsr ball
lda# 0x7F
sta 0x9122
lda 0x9120     // right
and# 0x80
bne notright
lda 0x0210
cmp# 21
beq notright
inc 0x0210
notright:
lda# 0xFF
sta 0x9122
lda 0x9111
and# 16
bne notleft
lda 0x0210
beq notleft
dec 0x0210
notleft:
lda 0x9111
and# 4
bne notup
lda 0x0211
cmp# 3
beq notup
dec 0x0211
notup:
lda 0x9111
and# 8
bne notdown
lda 0x0211
cmp# 22
beq notdown
inc 0x0211
notdown:
ldx# 0x1B
lda# 0
sta 0x900C
lda 0x9111
and# 32
bne notfire
ldx# 0x1A
lda# 200
sta 0x900C
notfire:
lda# 0xEF      // the column of the space bar
sta 0x9120
lda 0x9121
and# 1
bne notspace
ldx# 0x7D
notspace:
lda# 0xFF
sta 0x9120
byte 0x8E, 0x0F, 0x90  // stx 900Fh
lda# 81
jsr ball
jmp loop
ball:          // Puts A at the ball's place
sta 0x0212
ldx 0x0211
lda,x low
byte 0x85, 0x20  // sta 20h
lda,x high
byte 0x85, 0x21
byte 0xAC, 0x10, 0x02  // ldy 0210h
lda 0x0212
sta(),y 0x20
rts
table:
byte 12, 38, 150, 46, 0, 240, 0, 0, 0, 0, 0, 0, 0, 0, 15, 0x1B
words:
byte 22, 9, 3, 45, 50, 48, 32, 20, 5, 19, 20, 0
"""


def main(folder):
    here = os.path.dirname(os.path.abspath(__file__))
    source = open(os.path.join(here, "../../lafvin/make_icons.py"), encoding="utf-8").read()
    font = eval(re.search(r"FONT57 = (\{.*?\n\})", source, re.S).group(1))  # A table of our own, in Python
    chars = bytearray(4096)
    for c, rows in font.items():
        code = ord(c) & 63
        for y, row in enumerate(rows):
            chars[code * 8 + y] = int(row.ljust(7, "0"), 2)
    chars[81 * 8:82 * 8] = bytes([0x3C, 0x7E, 0xFF, 0xFF, 0xFF, 0xFF, 0x7E, 0x3C])
    for i in range(1024):
        chars[1024 + i] = chars[i] ^ 0xFF
    kernal = bytearray(b"\xEA" * 8192)
    code = assemble("sei\ncld\nldx# 0xFF\ntxs\njmp() 0xA000", 0xE000)
    kernal[:len(code)] = code
    kernal[0x100] = 0x40
    kernal[0x1FFA:] = struct.pack("<3H", 0xE100, 0xE000, 0xE100)
    rows = "low:\nbyte " + ",".join(str((0x1E00 + y * 22) & 255) for y in range(23)) + "\nhigh:\nbyte " + ",".join(str((0x1E00 + y * 22) >> 8) for y in range(23))
    text = CART + rows
    cart = assemble(text, 0xA000)
    os.makedirs(os.path.join(folder, "roms"))
    for name, data in (("roms/basic.rom", bytes(8192)), ("roms/kernal.rom", kernal), ("roms/chars.rom", chars),
                       ("demo.prg", b"\x00\xA0" + cart.ljust(8192, b"\xFF"))):
        with open(os.path.join(folder, name), "wb") as f:
            f.write(data)


if __name__ == "__main__":
    main(sys.argv[1])
