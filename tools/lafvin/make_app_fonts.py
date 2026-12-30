#!/usr/bin/env python3
"""Draws the fonts of the extra apps (extras/apps-common/fonts/*.fnt) from Google's Noto fonts. MIT licence.

  make_app_fonts.py /usr/share/fonts/truetype/noto [outdir]        (Debian: fonts-noto-core, fonts-noto-mono; Pillow)

The Noto fonts are under the SIL Open Font License 1.1, see extras/apps-common/fonts/OFL.txt.
File: "KFN1", line height, ascent, number of glyphs (16 bits); then 12 bytes for each glyph in the order of their codes:
code (16), left (signed 8), top (8), width (8), height (8), advance (8), 0, offset (32) into the pictures behind the
table. Pictures are 4 bits a pixel, high half first, every row starts at a byte.
"""
import os
import struct
import sys

from PIL import Image, ImageDraw, ImageFont

LATIN = list(range(0x20, 0x7F)) + list(range(0xA0, 0x180)) + [0x218, 0x219, 0x21A, 0x21B]
SIGNS = [0x2010, 0x2011, 0x2012, 0x2013, 0x2014, 0x2015, 0x2018, 0x2019, 0x201A, 0x201C, 0x201D, 0x201E, 0x2020, 0x2021, 0x2022,
         0x2026, 0x2030, 0x2032, 0x2033, 0x2039, 0x203A, 0x2044, 0x20AC, 0x2116, 0x2122, 0x2212]
OTHERS = list(range(0x384, 0x3CF)) + list(range(0x400, 0x460)) + [0x490, 0x491]
DIGITS = [ord(c) for c in " 0123456789:.-"]
FONTS = [  # file, font, size, codes
    ("text", "NotoSans-Regular", 14, LATIN + SIGNS + OTHERS),
    ("title", "NotoSans-Bold", 17, LATIN + SIGNS + OTHERS),
    ("mono", "NotoSansMono-Regular", 13, LATIN + SIGNS + OTHERS),
    ("digits", "NotoSans-Bold", 98, DIGITS),
    ("numbers", "NotoSans-Bold", 52, DIGITS),
] + [("book%s%d" % (style[0].lower() if style != "Regular" else "", number), "NotoSerif-" + style, size, LATIN + SIGNS + OTHERS)
     for number, size in enumerate((14, 17, 21)) for style in ("Regular", "Bold", "Italic")]


def make(path, size, codes):
    font = ImageFont.truetype(path, size)
    missing = bytes(font.getmask("\uFFFE"))
    ascent, descent = font.getmetrics()
    if codes is DIGITS:  # no room for letters below the line
        ascent, descent = -font.getbbox("0", anchor="ls")[1], 0
    table, pictures = b"", b""
    count = 0
    for code in sorted(codes):
        char = chr(code)
        left, top, right, bottom = font.getbbox(char, anchor="ls")
        if code not in (0x20, 0xA0, 0xAD) and bytes(font.getmask(char)) == missing:
            continue
        width, height = max(right - left, 0), max(bottom - top, 0)
        offset = len(pictures)
        if width and height:
            image = Image.new("L", (width, height))
            ImageDraw.Draw(image).text((-left, -top), char, font=font, fill=255, anchor="ls")
            for y in range(height):
                row = [(image.getpixel((x, y)) + 8) // 17 for x in range(width)] + [0]
                pictures += bytes(row[x] << 4 | row[x + 1] for x in range(0, width, 2))
        assert 0 <= ascent + top < 256 or not height or code in (0x1FA,), (path, hex(code), ascent, top)
        table += struct.pack("<HbBBBBBI", code, left, max(ascent + top, 0), width, height, round(font.getlength(char)), 0, offset)
        count += 1
    line = ascent + descent
    return b"KFN1" + struct.pack("<BBH", line, ascent, count) + table + pictures


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    out = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(__file__), "../../extras/apps-common/fonts")
    for name, font, size, codes in FONTS:
        data = make(os.path.join(sys.argv[1], font + ".ttf"), size, codes)
        open(os.path.join(out, name + ".fnt"), "wb").write(data)
        print("%-8s %3d px  %3d glyphs  line %d  %d bytes" % (name, size, struct.unpack("<H", data[6:8])[0], data[4], len(data)))
