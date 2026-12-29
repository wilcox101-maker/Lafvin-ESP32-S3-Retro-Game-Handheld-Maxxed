#!/usr/bin/env python3
"""Turns .nib copies of C64 disks into files the C64 tab can use: .d64 where nothing is lost by it, else .g64.

    python nib2disk.py <file.nib or folder> <output folder>

A .nib holds what a drive's head read: 8 KB for each track, a little more than one turn, still in the disk's own
5-for-4 bit code (GCR). A .d64 holds only the sectors' contents. It is written when all 683 sectors of the 35 normal
tracks are there with right checksums and nothing is recorded beyond track 35; it works with the fast drive.
Otherwise the disk is most likely copy-protected and becomes a .g64, one turn of every track, for Exact drive.

Python 3.8+, standard library only. Reads only, writes new files. File format and the idea of finding one turn by
looking for the sector headers' return: nibtools (fileio.c, gcr.c), by Markus Brenner and Pete Rittwage; no code
taken. G64 layout: the VICE manual, "The G64 GCR-encoded disk image format".
"""
import os
import struct
import sys

TRACK = 8192
GCR = [0x0A, 0x0B, 0x12, 0x13, 0x0E, 0x0F, 0x16, 0x17, 0x09, 0x19, 0x1A, 0x1B, 0x0D, 0x1D, 0x1E, 0x15]
NIBBLE = {g: n for n, g in enumerate(GCR)}
PAIR = [NIBBLE[i >> 5] << 4 | NIBBLE[i & 31] if i >> 5 in NIBBLE and i & 31 in NIBBLE else -1 for i in range(1024)]
SHORTEST = {0: 6100, 1: 6500, 2: 6980, 3: 7500}   # bytes in one turn for each bit rate, with room for drive speed
LONGEST = {0: 6400, 1: 6820, 2: 7300, 3: 7930}


def sectors_on(track):
    return 21 if track < 18 else 19 if track < 25 else 18 if track < 31 else 17


def usual_density(track):
    return 3 if track < 18 else 2 if track < 25 else 1 if track < 31 else 0


def decode(data):
    """GCR bytes (a multiple of 5) to plain bytes, or None if a code is not a legal one."""
    out = bytearray()
    for i in range(0, len(data), 5):
        v = int.from_bytes(data[i:i + 5], "big")
        for shift in (30, 20, 10, 0):
            b = PAIR[v >> shift & 1023]
            if b < 0:
                return None
            out.append(b)
    return bytes(out)


def after_syncs(data):
    """Positions of the first byte after each sync mark (ten or more 1 bits: here at least one whole FF byte)."""
    out, i = [], data.find(0xFF)
    while i >= 0:
        while i < len(data) and data[i] == 0xFF:
            i += 1
        if i < len(data):
            out.append(i)
        i = data.find(0xFF, i)
    return out


def one_turn(data, density):
    """(start, length) of one turn of the disk, length 0 if no repeat was found."""
    low, high = SHORTEST[density], LONGEST[density]
    marks = after_syncs(data)
    headers = [m for m in marks if data[m] == 0x52]
    for places in (headers, marks):
        for start in places:
            piece = data[start:start + 10]
            for again in places:
                length = again - start
                if not low <= length <= high or data[again:again + 10] != piece:
                    continue
                # All other marks that come round twice must agree
                rest = [m for m in places if m > start and m + length + 10 <= len(data)]
                if all(data[m:m + 10] == data[m + length:m + length + 10] for m in rest):
                    return start, length
    return 0, 0


def read_sectors(data, track):
    """{sector: 256 bytes} of the sectors with right checksums."""
    found = {}
    marks = after_syncs(data)
    for n, m in enumerate(marks[:-1]):
        if data[m] != 0x52:
            continue
        head = decode(data[m:m + 10]) if m + 10 <= len(data) else None
        if not head or head[0] != 8 or head[3] != track or head[1] ^ head[2] ^ head[3] ^ head[4] ^ head[5]:
            continue
        d = marks[n + 1]
        if data[d] != 0x55 or d - m > 100 or d + 325 > len(data):
            continue
        body = decode(data[d:d + 325])
        if not body or body[0] != 7:
            continue
        check = 0
        for b in body[1:258]:
            check ^= b
        if check == 0:
            found.setdefault(head[2], body[1:257])
    return found


def convert(nib):
    """Returns ("d64" or "g64", bytes), or (None, reason)."""
    if nib[:13] != b"MNIB-1541-RAW":
        return None, "not a .nib file"
    tracks = {}
    for i in range(120):
        half, density = nib[16 + 2 * i], nib[17 + 2 * i] & 3
        if half == 0:
            break
        data = nib[256 + i * TRACK:256 + (i + 1) * TRACK]
        if len(data) < TRACK:
            return None, "the file is cut short"
        if half in tracks:
            return None, "holds several copies of each track (.nb2)"
        tracks[half] = data, density
    if 36 not in tracks:
        return None, "no directory track"

    image, turns = bytearray(), {}
    complete = True
    for half, (data, density) in sorted(tracks.items()):
        start, length = one_turn(data, density)
        turns[half] = start, length
    for track in range(1, 36):
        if 2 * track not in tracks:
            complete = False
            break
        data = tracks[2 * track][0]
        start, length = turns[2 * track]
        if length:  # so that a sector across the end of the buffer is whole
            data = data[start:start + length] * 2
        got = read_sectors(data, track)
        if any(s not in got for s in range(sectors_on(track))) or any(s >= sectors_on(track) for s in got):
            complete = False
            break
        image += b"".join(got[s] for s in range(sectors_on(track)))
    beyond = any(half > 71 and length and len(read_sectors(tracks[half][0], half // 2)) for half, (_, length) in turns.items())
    if complete and not beyond:
        return "d64", bytes(image)

    parts = []
    for half, (data, density) in sorted(tracks.items()):
        if not 2 <= half <= 85:
            continue
        start, length = turns[half]
        if not length:
            if data.count(data[0]) == TRACK or not after_syncs(data):
                if half & 1 or half > 70:
                    continue  # nothing recorded there
            start, length = 0, (SHORTEST[density] + LONGEST[density]) // 2
        parts.append((half - 2, density, data[start:start + length]))
    biggest = max(len(p[2]) for p in parts)
    offsets, speeds, body = [0] * 84, [0] * 84, bytearray()
    for half, density, data in parts:
        offsets[half], speeds[half] = 12 + 84 * 8 + len(body), density
        body += struct.pack("<H", len(data)) + data.ljust(biggest, b"\0")
    return "g64", b"GCR-1541" + struct.pack("<BBH84I84I", 0, 84, biggest, *offsets, *speeds) + bytes(body)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    source, out = sys.argv[1:]
    files = [source] if os.path.isfile(source) else [os.path.join(r, n) for r, _, names in os.walk(source) for n in sorted(names)]
    os.makedirs(out, exist_ok=True)
    for path in files:
        if not path.lower().endswith(".nib"):
            continue
        with open(path, "rb") as f:
            kind, data = convert(f.read())
        name = os.path.splitext(os.path.basename(path))[0]
        if kind:
            with open(os.path.join(out, name + "." + kind), "xb") as f:
                f.write(data)
        print("%s: %s" % (name, kind or data))


if __name__ == "__main__":
    main()
