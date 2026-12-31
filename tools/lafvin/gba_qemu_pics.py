#!/usr/bin/env python3
"""Turns the GBAPIC lines of a self-test log (GBA, Spectrum, VIC-20) into PNG files (standard library only)."""
import struct, sys, zlib


def png(path, width, height, rgb):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    raw = b"".join(b"\0" + rgb[y * width * 3:(y + 1) * width * 3] for y in range(height))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


frames = {}
for line in open(sys.argv[1], errors="replace"):
    part = line[line.find("GBAPIC"):].split()  # a colour code from a log line can sit in front
    if len(part) == 4 and part[0] == "GBAPIC" and len(part[3]) in (1280, 848):  # 320 or 212 points
        frames.setdefault(int(part[1]), {})[int(part[2])] = part[3]
for number, rows in sorted(frames.items()):
    if len(rows) != 240:
        continue
    width = len(rows[0]) // 4
    if any(len(row) != width * 4 for row in rows.values()):
        continue
    rgb = bytearray()
    for y in range(240):
        for x in range(width):
            p = int(rows[y][x * 4:x * 4 + 4], 16)
            rgb += bytes(((p >> 11) * 255 // 31, ((p >> 5) & 63) * 255 // 63, (p & 31) * 255 // 31))
    name = "%s/frame-%05d.png" % (sys.argv[2], number)
    png(name, width, 240, bytes(rgb))
    print(name)
