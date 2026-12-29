#!/usr/bin/env python3
"""Writes small test files of our own for c64_run: make_media.py <folder>

hello.prg / hello.t64   green border, then "OK" at the top left of the screen
hello.crt               the same as an 8 KB cartridge
ultimax.crt             the same as an Ultimax cartridge: runs without a KERNAL, letters from its own ROM
saver.d64               a program that saves the 16 bytes at $C000 to its own disk as "OUT",
                        then turns the border green (KERNAL said yes) or red (error)
"""
import struct
import sys

# lda #5 / sta $d020 / lda #15 / sta $0400 / lda #11 / sta $0401 / lda #1 / sta $d800 / sta $d801 / jmp *
def hello(org):
    code = bytes([0xA9, 5, 0x8D, 0x20, 0xD0, 0xA9, 15, 0x8D, 0, 4, 0xA9, 11, 0x8D, 1, 4, 0xA9, 1, 0x8D, 0, 0xD8, 0x8D, 1, 0xD8])
    return code + b"\x4c" + struct.pack("<H", org + len(code))

BASIC = bytes([0x0B, 0x08, 10, 0, 0x9E]) + b"2061" + bytes(3)  # 10 SYS2061

def saver(org):
    name = b"OUT"
    c = bytearray([0xA2, 15, 0x8A, 0x9D, 0, 0xC0, 0xCA, 0x10, 0xF9])      # $C000..: 0 1 2 ... 15
    c += bytes([0xA9, 1, 0xA2, 8, 0xA0, 1, 0x20, 0xBA, 0xFF])             # SETLFS 1,8,1
    at = len(c)
    c += bytes([0xA9, len(name), 0xA2, 0, 0xA0, 0, 0x20, 0xBD, 0xFF])     # SETNAM
    c += bytes([0xA9, 0, 0x85, 0xFB, 0xA9, 0xC0, 0x85, 0xFC, 0xA9, 0xFB, 0xA2, 0x10, 0xA0, 0xC0, 0x20, 0xD8, 0xFF])  # SAVE
    c += bytes([0xA9, 5, 0x90, 2, 0xA9, 2, 0x8D, 0x20, 0xD0])             # lda #5 / bcc +2 / lda #2 / sta $d020
    c += b"\x4c" + struct.pack("<H", org + len(c))
    n = org + len(c)
    c[at + 3], c[at + 5] = n & 255, n >> 8
    return bytes(c) + name

def d64(name, prg):
    per_track = [21] * 17 + [19] * 7 + [18] * 6 + [17] * 5
    start = [sum(per_track[:t]) for t in range(35)]
    image = bytearray(174848)
    used = {(18, 0), (18, 1)}
    blocks = [prg[i:i + 254] for i in range(0, len(prg), 254)]
    for i, b in enumerate(blocks):
        used.add((17, i))
        link = bytes([17, i + 1]) if i + 1 < len(blocks) else bytes([0, len(b) + 1])
        o = (start[16] + i) * 256
        image[o:o + 2 + len(b)] = link + b
    bam = bytearray(256)
    bam[0:4] = bytes([18, 1, 0x41, 0])
    for t in range(1, 36):
        free = [s for s in range(per_track[t - 1]) if (t, s) not in used]
        bam[4 * t:4 * t + 4] = bytes([len(free)]) + sum(1 << s for s in free).to_bytes(3, "little")
    bam[0x90:0xAB] = b"TEST".ljust(18, b"\xa0") + b"01\xa02A" + b"\xa0" * 4
    image[start[17] * 256:start[17] * 256 + 256] = bam
    entry = bytes([0, 255, 0x82, 17, 0]) + name.ljust(16, b"\xa0") + bytes(9) + struct.pack("<H", len(blocks))
    o = (start[17] + 1) * 256
    image[o:o + len(entry)] = entry
    return bytes(image)

out = sys.argv[1] + "/"
prg = b"\x01\x08" + BASIC + hello(0x080D)
open(out + "hello.prg", "wb").write(prg)
body = prg[2:]
t64 = b"C64S tape image file".ljust(32, b"\0") + struct.pack("<HHHH", 0x101, 1, 1, 0) + b"TEST".ljust(24)
t64 += struct.pack("<BBHHHII", 1, 0x82, 0x801, 0x801 + len(body), 0, 96, 0) + b"HELLO".ljust(16)
open(out + "hello.t64", "wb").write(t64 + body)
# Cartridge: cold and warm start at $8009, "CBM80"; the start code sets up the I/O with the KERNAL
rom = struct.pack("<HH", 0x8009, 0x8009) + b"\xc3\xc2\xcd80"
rom += bytes([0x78, 0xA2, 0xFF, 0x9A, 0xD8, 0x20, 0x84, 0xFF, 0x20, 0x87, 0xFF, 0x20, 0x8A, 0xFF, 0x20, 0x81, 0xFF])
rom += hello(0x8000 + len(rom))
crt = b"C64 CARTRIDGE   " + struct.pack(">IHHBB", 64, 0x100, 0, 0, 1) + bytes(6) + b"HELLO".ljust(32, b"\0")
crt += b"CHIP" + struct.pack(">IHHHH", 0x2010, 0, 0, 0x8000, 0x2000) + rom.ljust(0x2000, b"\xff")
open(out + "hello.crt", "wb").write(crt)
# Ultimax: 4 KB at $F000, seen by the CPU at $E000 too and by the VIC at $3000 (letters 11 and 15 only, the rest empty)
boot = bytes([0x78, 0xA2, 0xFF, 0x9A, 0xD8])                              # sei / ldx #$ff / txs / cld
boot += bytes([0xA9, 0x7F, 0x8D, 0x0D, 0xDC, 0xA9, 3, 0x8D, 2, 0xDD, 0x8D, 0, 0xDD])  # no CIA interrupts, VIC bank 0
boot += bytes([0xA9, 0x1B, 0x8D, 0x11, 0xD0, 0xA9, 8, 0x8D, 0x16, 0xD0, 0xA9, 0x1C, 0x8D, 0x18, 0xD0])  # screen $0400, letters $3000
boot += bytes([0xA9, 6, 0x8D, 0x21, 0xD0, 0xA9, 0, 0xAA, 0x9D, 0, 4, 0x9D, 0, 5, 0x9D, 0, 6, 0x9D, 0, 7, 0xE8, 0xD0, 0xF1])
at = 0xE800 + len(boot)
upper = bytearray(0x1000)
upper[11 * 8:12 * 8] = bytes([0x66, 0x6C, 0x78, 0x70, 0x78, 0x6C, 0x66, 0])
upper[15 * 8:16 * 8] = bytes([0x3C, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0])
code = boot + hello(at)
upper[0x800:0x800 + len(code)] = code
upper[0xFFA:0x1000] = struct.pack("<HHH", 0xE800, 0xE800, 0xE800)
crt = b"C64 CARTRIDGE   " + struct.pack(">IHHBB", 64, 0x100, 0, 1, 0) + bytes(6) + b"ULTIMAX".ljust(32, b"\0")
crt += b"CHIP" + struct.pack(">IHHHH", 0x1010, 0, 0, 0xF000, 0x1000) + upper
open(out + "ultimax.crt", "wb").write(crt)
open(out + "saver.d64", "wb").write(d64(b"SAVER", b"\x01\x08" + BASIC + saver(0x080D)))
