#!/usr/bin/env python3
"""Writes a small Spectrum program as a tape: it shows the joystick and the keys, beeps and draws dots.

  python tools/tests/zx/demo_tape.py <new file.tap>

For tools/lafvin/zx_qemu.py and for a first try on a kit. Free to use: written for this project, GPL-2.0.
"""
import sys

WORDS = {"BORDER": 0xE7, "PAPER": 0xDA, "INK": 0xD9, "CLS": 0xFB, "PRINT": 0xF5, "LET": 0xF1, "IN": 0xBF, "AT": 0xAC,
         "INKEY$": 0xA6, "BEEP": 0xD7, "PLOT": 0xF6, "RND": 0xA5, "GOTO": 0xEC}
LINES = (
    (10, 'BORDER 1 : PAPER 1 : INK 7 : CLS'),
    (20, 'PRINT "SPECTRUM_TEST"'),
    (30, 'LET s = IN 31 : PRINT AT 5 , 0 ; "JOYSTICK_" ; s ; "__" ; AT 7 , 0 ; "KEY_" ; INKEY$ ; "_"'),
    (40, 'BEEP 1 / 50 , s : PLOT RND * 255 , RND * 100'),
    (50, 'GOTO 30'),
)


def tokens(text):
    out = b""
    for word in text.split():
        if word in WORDS:
            out += bytes([WORDS[word]])
        elif word.isdigit():  # The digits, then the number itself in BASIC's short form
            out += word.encode() + bytes([14, 0, 0, int(word) & 255, int(word) >> 8, 0])
        else:
            out += word.replace("_", " ").encode()
    return out + b"\r"


def block(flag, data):
    data = bytes([flag]) + data
    parity = 0
    for b in data:
        parity ^= b
    data += bytes([parity])
    return len(data).to_bytes(2, "little") + data


program = b"".join(n.to_bytes(2, "big") + len(tokens(t)).to_bytes(2, "little") + tokens(t) for n, t in LINES)
size = len(program).to_bytes(2, "little")
header = b"\0" + b"zxtest".ljust(10) + size + (10).to_bytes(2, "little") + size
with open(sys.argv[1], "wb") as f:
    f.write(block(0, header) + block(255, program))
