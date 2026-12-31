#!/usr/bin/env python3
"""Draws the launcher's own system icons and banners (GBA, Arcade, Pinball, Quake, Tyrian, MSX banner).

Everything here is drawn by this script: no maker's logo or artwork is used. Run from the repository root,
then run tools/gen_images.py to rebuild launcher/main/images.c:

    python3 tools/lafvin/make_icons.py && python3 tools/gen_images.py

Needs Pillow. Logos are 46x50 like the other tabs' logos, banners 272x24 with magenta as the see-through colour.
"""
import os
from PIL import Image, ImageDraw

OUT = "themes/default"
KEY = (255, 0, 255)

FONT57 = {  # 5 wide, 7 high
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "B": ["11110", "10001", "10001", "11110", "10001", "10001", "11110"],
    "C": ["01111", "10000", "10000", "10000", "10000", "10000", "01111"],
    "D": ["11110", "10001", "10001", "10001", "10001", "10001", "11110"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "G": ["01111", "10000", "10000", "10011", "10001", "10001", "01111"],
    "I": ["11111", "00100", "00100", "00100", "00100", "00100", "11111"],
    "K": ["10001", "10010", "10100", "11000", "10100", "10010", "10001"],
    "L": ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    "M": ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
    "N": ["10001", "11001", "10101", "10101", "10011", "10001", "10001"],
    "O": ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    "J": ["00111", "00010", "00010", "00010", "00010", "10010", "01100"],
    "P": ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    "Q": ["01110", "10001", "10001", "10001", "10101", "10010", "01101"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "S": ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    "T": ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    "U": ["10001", "10001", "10001", "10001", "10001", "10001", "01110"],
    "V": ["10001", "10001", "10001", "10001", "01010", "01010", "00100"],
    "X": ["10001", "10001", "01010", "00100", "01010", "10001", "10001"],
    "Y": ["10001", "10001", "01010", "00100", "00100", "00100", "00100"],
    "Z": ["11111", "00001", "00010", "00100", "01000", "10000", "11111"],
    "0": ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
    "2": ["01110", "10001", "00001", "00110", "01000", "10000", "11111"],
    "4": ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
    "6": ["01110", "10000", "10000", "11110", "10001", "10001", "01110"],
    "8": ["01110", "10001", "10001", "01110", "10001", "10001", "01110"],
    "-": ["00000", "00000", "00000", "11111", "00000", "00000", "00000"],
    " ": ["00000"] * 7,
}
FONT35 = {  # 3 wide, 5 high
    "0": ["111", "101", "101", "101", "111"], "1": ["010", "110", "010", "010", "111"],
    "2": ["111", "001", "111", "100", "111"], "3": ["111", "001", "111", "001", "111"], "5": ["111", "100", "111", "001", "111"], "7": ["111", "001", "010", "010", "010"],
    "6": ["111", "100", "111", "101", "111"],
    "8": ["111", "101", "111", "101", "111"], "9": ["111", "101", "111", "001", "111"],
    "A": ["111", "101", "111", "101", "101"], "B": ["110", "101", "110", "101", "110"],
    "C": ["111", "100", "100", "100", "111"], "E": ["111", "100", "110", "100", "111"], "F": ["111", "100", "110", "100", "100"],
    "G": ["111", "100", "101", "101", "111"], "I": ["111", "010", "010", "010", "111"], "J": ["001", "001", "001", "101", "111"],
    "L": ["100", "100", "100", "100", "111"], "M": ["101", "111", "111", "101", "101"], "N": ["111", "101", "101", "101", "101"],
    "O": ["111", "101", "101", "101", "111"], "P": ["111", "101", "111", "100", "100"],
    "R": ["110", "101", "110", "101", "101"],
    "S": ["111", "100", "111", "001", "111"], "H": ["101", "101", "111", "101", "101"],
    "T": ["111", "010", "010", "010", "010"], "V": ["101", "101", "101", "101", "010"], "-": ["000", "000", "111", "000", "000"],
    " ": ["000"] * 5,
}


def text(d, x, y, s, font, color, scale=1, gap=1):
    for ch in s:
        rows = font[ch]
        for j, row in enumerate(rows):
            for i, bit in enumerate(row):
                if bit == "1":
                    d.rectangle([x + i * scale, y + j * scale, x + i * scale + scale - 1, y + j * scale + scale - 1], fill=color)
        x += (len(rows[0]) + gap) * scale
    return x


def width(s, font, scale=1, gap=1):
    return sum((len(font[c][0]) + gap) * scale for c in s) - gap * scale


def card(title, title_color, maker, year):
    """The white card the other tabs' logos use: name on top, picture, maker and year at the foot."""
    im = Image.new("RGB", (46, 50), (255, 255, 255))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 45, 49], outline=(214, 214, 214))
    w = width(title, FONT57)
    text(d, (46 - w) // 2, 3, title, FONT57, title_color)
    d.rectangle([1, 41, 44, 48], fill=(238, 238, 238))
    text(d, 3, 43, maker, FONT35, (150, 150, 150))
    d.rectangle([27, 42, 43, 48], fill=(40, 120, 230))
    text(d, 28, 43, year, FONT35, (255, 255, 255))
    return im, d


def logo_gba():
    im, d = card("ADVANCE", (60, 50, 170), "GBA", "2001")
    body, edge, dark = (92, 80, 190), (58, 48, 140), (30, 28, 60)
    d.rectangle([6, 15, 11, 17], fill=edge)    # shoulder buttons
    d.rectangle([34, 15, 39, 17], fill=edge)
    d.rounded_rectangle([3, 16, 42, 36], radius=5, fill=body, outline=edge)
    d.rectangle([13, 18, 32, 33], fill=dark)   # screen frame
    d.rectangle([15, 20, 30, 31], fill=(120, 200, 250))
    d.rectangle([15, 28, 30, 31], fill=(90, 190, 90))
    d.rectangle([19, 24, 21, 27], fill=(240, 80, 60))
    d.rectangle([25, 22, 28, 23], fill=(255, 255, 255))
    d.rectangle([6, 24, 10, 25], fill=dark)    # direction pad
    d.rectangle([7, 22, 8, 27], fill=dark)
    d.ellipse([35, 25, 37, 27], fill=(200, 200, 215))
    d.ellipse([38, 22, 40, 24], fill=(200, 200, 215))
    d.point([(6, 31), (8, 31), (36, 31), (38, 31), (37, 32)], fill=edge)
    return im


def logo_arc():
    im, d = card("ARCADE", (220, 40, 40), "COIN", "1980")
    side, front, dark = (30, 50, 120), (50, 80, 170), (18, 22, 44)
    d.polygon([(12, 14), (33, 14), (35, 18), (35, 39), (10, 39), (10, 18)], fill=side)
    d.rectangle([12, 14, 33, 18], fill=(250, 205, 50))                 # lit name board
    text(d, 16, 14, "GO", FONT35, (200, 40, 40))
    d.rectangle([12, 19, 33, 29], fill=dark)                            # screen
    d.rectangle([14, 20, 31, 28], fill=(10, 10, 30))
    for x, y, c in [(16, 21, (90, 250, 120)), (21, 21, (90, 250, 120)), (26, 21, (90, 250, 120)),
                    (18, 24, (250, 90, 200)), (24, 24, (250, 90, 200))]:
        d.rectangle([x, y, x + 2, y + 1], fill=c)
    d.rectangle([22, 27, 24, 27], fill=(255, 255, 255))
    d.polygon([(10, 30), (35, 30), (37, 33), (8, 33)], fill=front)      # control panel
    d.rectangle([15, 28, 15, 30], fill=(210, 210, 210))
    d.ellipse([14, 27, 16, 29], fill=(230, 50, 50))
    d.point([(24, 31), (27, 31)], fill=(250, 220, 60))
    d.point([(30, 31)], fill=(230, 50, 50))
    d.rectangle([10, 34, 35, 39], fill=side)
    d.rectangle([19, 35, 26, 38], fill=dark)                            # coin door
    d.point([(21, 36), (24, 36)], fill=(250, 205, 50))
    return im


def logo_pin():
    im, d = card("PINBALL", (20, 130, 110), "TABLE", "1995")
    wood, field, rail = (150, 90, 40), (20, 40, 90), (200, 200, 210)
    d.polygon([(13, 13), (32, 13), (38, 39), (7, 39)], fill=wood)        # cabinet seen from the player's end
    d.polygon([(15, 15), (30, 15), (35, 37), (10, 37)], fill=field)
    d.line([(31, 17), (35, 36)], fill=rail)                              # plunger lane
    for (x, y), c in [((19, 19), (240, 70, 70)), ((25, 18), (250, 210, 60)), ((22, 23), (90, 220, 250))]:
        d.ellipse([x - 2, y - 2, x + 2, y + 2], fill=c, outline=(255, 255, 255))
    d.line([(12, 27), (15, 31)], fill=(250, 150, 40))                    # slingshots
    d.line([(30, 27), (28, 31)], fill=(250, 150, 40))
    d.line([(14, 33), (20, 35)], fill=(255, 255, 255), width=2)          # flippers
    d.line([(30, 33), (24, 35)], fill=(255, 255, 255), width=2)
    d.ellipse([21, 29, 23, 31], fill=(225, 225, 235), outline=(120, 120, 130))
    return im


def logo_quake():
    im, d = card("QUAKE", (130, 70, 30), "PC", "1996")
    stone, joint, dark = (120, 96, 70), (84, 64, 46), (30, 22, 18)
    d.rectangle([4, 13, 41, 39], fill=stone)                             # a castle wall with a gate
    for row, y in enumerate(range(13, 40, 5)):
        d.line([(4, y), (41, y)], fill=joint)
        for x in range(8 + (row % 2) * 5, 42, 10):
            d.line([(x, y), (x, min(y + 5, 39))], fill=joint)
    d.pieslice([14, 15, 31, 33], 180, 360, fill=dark)
    d.rectangle([14, 24, 31, 39], fill=dark)
    d.polygon([(19, 39), (26, 39), (24, 30), (21, 30)], fill=(70, 52, 40))  # the way in
    d.ellipse([20, 21, 25, 26], fill=(110, 60, 160))
    for x in (8, 37):                                                    # torches
        d.line([(x, 27), (x, 32)], fill=(60, 40, 20), width=2)
        d.ellipse([x - 2, 21, x + 2, 27], fill=(250, 130, 30))
        d.rectangle([x, 23, x, 25], fill=(255, 230, 120))
    return im


def logo_zx():
    im, d = card("ZX", (40, 40, 48), "8 BIT", "1982")
    d.rectangle([12, 11, 33, 25], fill=(70, 70, 76))                     # a television with blocks of colour
    for i, c in enumerate([(0, 0, 215), (215, 0, 0), (215, 0, 215), (0, 215, 0), (0, 215, 215), (215, 215, 0)]):
        d.rectangle([14 + i * 3, 13, 16 + i * 3, 23], fill=c)
    d.rectangle([4, 28, 41, 38], fill=(24, 24, 28), outline=(90, 90, 98))  # the black case and its grey keys
    for row in range(3):
        for x in range(7 + row % 2, 38, 3):
            d.rectangle([x, 30 + row * 3, x + 1, 31 + row * 3], fill=(150, 156, 166))
    return im


def logo_vic20():
    im, d = card("VIC-20", (40, 110, 190), "8 BIT", "1981")
    d.rectangle([12, 11, 33, 25], fill=(70, 70, 76))                     # a television with the start screen
    d.rectangle([14, 13, 31, 23], fill=(77, 240, 255))
    d.rectangle([16, 14, 29, 22], fill=(255, 255, 255))
    d.line([(17, 16), (27, 16)], fill=(26, 52, 255))
    d.line([(17, 18), (21, 18)], fill=(26, 52, 255))
    d.polygon([(6, 28), (39, 28), (42, 38), (3, 38)], fill=(226, 218, 196), outline=(150, 140, 118))
    for row in range(3):
        for x in range(8, 32, 3):
            d.rectangle([x, 30 + row * 2, x + 1, 30 + row * 2], fill=(74, 52, 40))
        d.rectangle([35, 30 + row * 2, 37, 30 + row * 2], fill=(222, 150, 60))  # the orange function keys
    d.line([(13, 36), (29, 36)], fill=(74, 52, 40))
    return im


def logo_c64():
    im, d = card("C64", (60, 60, 170), "8 BIT", "1982")
    case, edge, keys = (178, 160, 130), (120, 104, 80), (84, 62, 46)
    d.rectangle([13, 12, 32, 25], fill=(70, 70, 76))                     # monitor with the blue start screen
    d.rectangle([15, 14, 30, 23], fill=(112, 109, 235))
    d.rectangle([17, 15, 28, 22], fill=(46, 44, 155))
    d.line([(18, 17), (26, 17)], fill=(112, 109, 235))
    d.line([(18, 19), (21, 19)], fill=(112, 109, 235))
    d.point([(18, 21)], fill=(200, 200, 255))
    d.polygon([(6, 28), (39, 28), (42, 38), (3, 38)], fill=case, outline=edge)
    for row, (x0, x1) in enumerate([(9, 33), (8, 33), (8, 33)]):
        for x in range(x0, x1, 3):
            d.rectangle([x, 30 + row * 2, x + 1, 30 + row * 2], fill=keys)
    d.line([(13, 36), (29, 36)], fill=keys)                              # space bar
    d.line([(36, 30), (36, 30)], fill=(220, 50, 40))                     # power light
    d.line([(36, 32), (37, 35)], fill=keys)
    return im


def logo_music():
    im, d = card("MUSIC", (200, 60, 120), "MP3", "1995")
    d.ellipse([7, 13, 33, 39], fill=(34, 34, 42), outline=(90, 90, 104))  # record
    d.ellipse([11, 17, 29, 35], outline=(66, 66, 78))
    d.ellipse([16, 22, 24, 30], fill=(220, 70, 120))
    d.point([(20, 26)], fill=(255, 255, 255))
    note = (30, 90, 200)
    d.rectangle([29, 16, 30, 33], fill=note)
    d.rectangle([38, 14, 39, 31], fill=note)
    d.polygon([(29, 16), (39, 14), (39, 18), (29, 20)], fill=note)
    d.ellipse([24, 31, 30, 36], fill=note)
    d.ellipse([33, 29, 39, 34], fill=note)
    return im


def logo_video():
    im, d = card("VIDEO", (40, 110, 60), "AVI", "1992")
    d.rectangle([5, 15, 40, 38], fill=(30, 30, 38))                       # a piece of film
    for x in range(7, 40, 5):
        d.rectangle([x, 16, x + 2, 18], fill=(235, 235, 235))
        d.rectangle([x, 35, x + 2, 37], fill=(235, 235, 235))
    d.rectangle([9, 20, 36, 33], fill=(120, 200, 250))
    d.rectangle([9, 29, 36, 33], fill=(90, 190, 90))
    d.ellipse([30, 21, 34, 25], fill=(250, 210, 60))
    d.polygon([(19, 21), (19, 32), (28, 26)], fill=(255, 255, 255))
    return im


def logo_pictures():
    im, d = card("PICS", (60, 80, 170), "JPG", "1999")
    d.rectangle([12, 13, 40, 33], fill=(150, 150, 160))                    # two prints, one on the other
    d.rectangle([5, 17, 35, 39], fill=(245, 245, 240))
    d.rectangle([7, 19, 33, 35], fill=(130, 205, 250))
    d.ellipse([26, 20, 31, 25], fill=(250, 210, 60))
    d.polygon([(7, 35), (15, 24), (23, 35)], fill=(90, 120, 90))
    d.polygon([(17, 35), (25, 27), (33, 35)], fill=(60, 160, 80))
    return im


def logo_apps():
    """Four tiles, one of them being added."""
    im, d = card("APPS", (30, 120, 130), "MORE", "2026")
    for x, y, c in [(8, 13, (240, 90, 80)), (24, 13, (250, 190, 50)), (8, 28, (60, 170, 90))]:
        d.rounded_rectangle([x, y, x + 12, y + 11], radius=2, fill=c)
    d.rounded_rectangle([24, 28, 36, 39], radius=2, outline=(90, 110, 130))
    d.rectangle([29, 31, 31, 36], fill=(30, 120, 220))
    d.rectangle([27, 33, 33, 34], fill=(30, 120, 220))
    return im


def logo_radio():
    im, d = card("RADIO", (190, 90, 20), "FM", "1978")
    d.line([(34, 21), (40, 12)], fill=(120, 120, 130))                     # aerial
    d.rectangle([5, 21, 40, 39], fill=(150, 92, 50))                       # a set in a wooden case
    d.rectangle([7, 23, 38, 37], fill=(236, 220, 186))
    d.ellipse([8, 24, 20, 36], fill=(70, 60, 60))
    d.ellipse([11, 27, 17, 33], fill=(120, 110, 105))
    d.rectangle([23, 25, 36, 29], fill=(255, 250, 220))
    d.line([(30, 25), (30, 29)], fill=(210, 40, 40))
    d.ellipse([23, 32, 27, 36], fill=(110, 70, 40))
    d.ellipse([32, 32, 36, 36], fill=(110, 70, 40))
    return im


def logo_tyrian():
    """A small fighter of our own over a planet's edge: not the game's artwork."""
    im, d = card("TYRIAN", (200, 90, 30), "SHIP", "1995")
    hull, dark, glass = (205, 205, 220), (110, 110, 135), (70, 190, 250)
    d.rectangle([3, 13, 42, 39], fill=(12, 12, 34))
    for x, y in [(6, 16), (12, 22), (37, 15), (33, 21), (40, 27), (8, 30), (30, 17)]:
        d.point([(x, y)], fill=(230, 230, 255))
    for y, x in ((36, 15), (37, 10), (38, 6), (39, 3)):                 # planet
        d.rectangle([x, y, 45 - x, y], fill=(190, 80, 40))
    d.polygon([(22, 18), (23, 18), (26, 27), (26, 34), (19, 34), (19, 27)], fill=hull)
    d.polygon([(18, 26), (18, 34), (10, 35), (10, 32)], fill=dark)      # wings
    d.polygon([(27, 26), (27, 34), (35, 35), (35, 32)], fill=dark)
    d.rectangle([22, 23, 23, 27], fill=glass)
    d.rectangle([20, 35, 21, 37], fill=(255, 170, 40))                  # engines
    d.rectangle([24, 35, 25, 37], fill=(255, 170, 40))
    for x in (12, 33):                                                  # shots
        d.rectangle([x, 26, x, 29], fill=(255, 230, 90))
        d.rectangle([x, 18, x, 21], fill=(255, 230, 90))
    return im


def logo_pico8():
    """A cartridge with a picture of our own in PICO-8's 16 colours (CC0): not Lexaloffle's logo."""
    im, d = card("PICO-8", (255, 0, 77), "CARTS", "2015")
    d.polygon([(9, 13), (36, 13), (36, 36), (33, 39), (12, 39), (9, 36)], fill=(95, 87, 79))    # cartridge
    d.rectangle([12, 16, 33, 33], fill=(29, 43, 83))                                           # label
    for x, y, c in [(14, 18, (255, 241, 232)), (30, 20, (255, 241, 232)), (18, 22, (194, 195, 199)), (27, 17, (194, 195, 199))]:
        d.point([(x, y)], fill=c)
    d.rectangle([12, 30, 33, 33], fill=(0, 135, 81))                                           # hills
    d.rectangle([15, 28, 21, 29], fill=(0, 228, 54))
    d.rectangle([26, 28, 31, 29], fill=(0, 228, 54))
    d.rectangle([20, 21, 25, 26], fill=(255, 236, 39))                                         # a coin
    d.rectangle([21, 20, 24, 27], fill=(255, 236, 39))
    d.rectangle([22, 22, 23, 25], fill=(255, 163, 0))
    for x in range(14, 32, 4):                                                                 # contacts
        d.rectangle([x, 36, x + 1, 38], fill=(255, 163, 0))
    return im


def banner(name):
    im = Image.new("RGB", (272, 24), KEY)
    d = ImageDraw.Draw(im)
    white = (255, 255, 255)
    d.line([(0, 12), (8, 12)], fill=white)
    end = text(d, 12, 5, name, FONT57, white, scale=2)
    d.line([(end + 2, 12), (271, 12)], fill=white)
    return im


def background(kind):
    """320x240 in two tones like the other tabs' backgrounds: a large tilted outline of the machine."""
    base, shade = {"arc": ((142, 68, 173), (120, 52, 150)), "pin": ((22, 160, 133), (17, 135, 112)),
                   "quake": ((121, 85, 61), (98, 67, 47)),
                   "pico8": ((126, 37, 83), (104, 28, 68)),
                   "music": ((176, 58, 106), (150, 44, 88)),
                   "video": ((60, 110, 150), (46, 90, 126)),
                   "pictures": ((70, 90, 170), (54, 70, 142)),
                   "apps": ((38, 120, 130), (28, 98, 108)),
                   "radio": ((180, 100, 50), (152, 82, 40)),
                   "tyrian": ((176, 84, 40), (152, 68, 30))}[kind]
    big = Image.new("RGB", (480, 480), base)
    d = ImageDraw.Draw(big)
    if kind == "arc":
        d.polygon([(150, 60), (330, 60), (350, 110), (350, 420), (130, 420), (130, 110)], fill=shade)
        d.rectangle([160, 75, 320, 105], fill=base)
        d.rectangle([160, 120, 320, 230], fill=base)
        d.polygon([(120, 250), (360, 250), (380, 285), (100, 285)], fill=shade)
        d.ellipse([170, 232, 196, 258], fill=base)
        d.ellipse([260, 256, 278, 274], fill=base)
        d.ellipse([296, 256, 314, 274], fill=base)
        d.rectangle([205, 320, 275, 390], fill=base)
    elif kind == "pico8":
        d.polygon([(110, 70), (370, 70), (370, 370), (330, 410), (150, 410), (110, 370)], fill=shade)
        d.rectangle([145, 105, 335, 295], fill=base)
        for x in range(160, 330, 40):
            d.rectangle([x, 340, x + 18, 385], fill=base)
    elif kind == "quake":
        d.pieslice([110, 50, 370, 310], 180, 360, fill=shade)
        d.rectangle([110, 180, 370, 430], fill=shade)
        d.pieslice([170, 110, 310, 250], 180, 360, fill=base)
        d.rectangle([170, 180, 310, 430], fill=base)
        d.polygon([(200, 430), (280, 430), (255, 300), (225, 300)], fill=shade)
    elif kind == "music":
        d.rectangle([190, 110, 214, 350], fill=shade)
        d.rectangle([336, 80, 360, 320], fill=shade)
        d.polygon([(190, 110), (360, 80), (360, 135), (190, 165)], fill=shade)
        d.ellipse([120, 310, 214, 390], fill=shade)
        d.ellipse([266, 280, 360, 360], fill=shade)
    elif kind == "video":
        d.rectangle([90, 110, 390, 370], fill=shade)
        for x in range(104, 380, 42):
            d.rectangle([x, 122, x + 22, 144], fill=base)
            d.rectangle([x, 336, x + 22, 358], fill=base)
        d.polygon([(200, 175), (200, 305), (310, 240)], fill=base)
    elif kind == "pictures":
        d.rectangle([90, 110, 390, 340], fill=shade)
        d.rectangle([106, 126, 374, 324], fill=base)
        d.ellipse([300, 146, 344, 190], fill=shade)
        d.polygon([(106, 324), (190, 200), (274, 324)], fill=shade)
        d.polygon([(230, 324), (302, 236), (374, 324)], fill=shade)
    elif kind == "apps":
        for x, y in [(110, 110), (260, 110), (110, 260)]:
            d.rounded_rectangle([x, y, x + 120, y + 120], radius=18, fill=shade)
        d.rounded_rectangle([260, 260, 380, 380], radius=18, outline=shade, width=14)
        d.rectangle([310, 285, 330, 355], fill=shade)
        d.rectangle([285, 310, 355, 330], fill=shade)
    elif kind == "radio":
        d.ellipse([222, 270, 258, 306], fill=shade)
        for r in (70, 120, 170):
            d.arc([240 - r, 288 - r, 240 + r, 288 + r], 215, 325, fill=shade, width=22)
        d.polygon([(232, 300), (248, 300), (262, 390), (218, 390)], fill=shade)
    elif kind == "tyrian":
        d.polygon([(232, 60), (248, 60), (290, 210), (290, 360), (190, 360), (190, 210)], fill=shade)
        d.polygon([(175, 220), (175, 360), (70, 390), (70, 340)], fill=shade)
        d.polygon([(305, 220), (305, 360), (410, 390), (410, 340)], fill=shade)
        d.ellipse([222, 150, 258, 240], fill=base)
        d.rectangle([205, 372, 230, 420], fill=shade)
        d.rectangle([250, 372, 275, 420], fill=shade)
    else:
        d.polygon([(170, 40), (310, 40), (370, 440), (110, 440)], fill=shade)
        for x, y in [(215, 120), (270, 105), (245, 170)]:
            d.ellipse([x - 24, y - 24, x + 24, y + 24], fill=base)
        d.line([(150, 360), (215, 395)], fill=base, width=16)
        d.line([(330, 360), (265, 395)], fill=base, width=16)
        d.ellipse([228, 300, 252, 324], fill=base)
        d.line([(140, 270), (165, 320)], fill=base, width=8)
        d.line([(340, 270), (315, 320)], fill=base, width=8)
    big = big.rotate(-18, resample=Image.Resampling.NEAREST, fillcolor=base)
    return big.crop((80, 120, 400, 360))


def save(im, name):
    im.quantize(colors=64, dither=Image.Dither.NONE).save(os.path.join(OUT, name), optimize=True)
    print(name, os.path.getsize(os.path.join(OUT, name)), "bytes")


if __name__ == "__main__":
    save(logo_gba(), "logo_gba.png")
    save(logo_arc(), "logo_arc.png")
    save(logo_pin(), "logo_pin.png")
    save(logo_quake(), "logo_quake.png")
    save(banner("QUAKE"), "banner_quake.png")
    save(background("quake"), "background_quake.png")
    save(logo_tyrian(), "logo_tyrian.png")
    save(banner("GAME BOY ADVANCE"), "banner_gba.png")
    save(banner("ARCADE"), "banner_arc.png")
    save(banner("PINBALL"), "banner_pin.png")
    save(banner("TYRIAN"), "banner_tyrian.png")
    save(banner("MSX"), "banner_msx.png")
    save(logo_zx(), "logo_zx.png")
    save(banner("ZX SPECTRUM"), "banner_zx.png")
    save(logo_vic20(), "logo_vic20.png")
    save(banner("VIC-20"), "banner_vic20.png")
    save(logo_c64(), "logo_c64.png")
    save(banner("COMMODORE 64"), "banner_c64.png")
    save(background("arc"), "background_arc.png")
    save(background("pin"), "background_pin.png")
    save(logo_music(), "logo_music.png")
    save(banner("MUSIC"), "banner_music.png")
    save(background("music"), "background_music.png")
    save(logo_video(), "logo_video.png")
    save(banner("VIDEO"), "banner_video.png")
    save(background("video"), "background_video.png")
    save(logo_pictures(), "logo_pictures.png")
    save(banner("PICTURES"), "banner_pictures.png")
    save(background("pictures"), "background_pictures.png")
    save(logo_apps(), "logo_apps.png")
    save(banner("APPS"), "banner_apps.png")
    save(background("apps"), "background_apps.png")
    save(logo_radio(), "logo_radio.png")
    save(banner("RADIO"), "banner_radio.png")
    save(background("radio"), "background_radio.png")
    save(background("tyrian"), "background_tyrian.png")
    save(logo_pico8(), "logo_pico8.png")
    save(banner("PICO-8"), "banner_pico8.png")
    save(background("pico8"), "background_pico8.png")
