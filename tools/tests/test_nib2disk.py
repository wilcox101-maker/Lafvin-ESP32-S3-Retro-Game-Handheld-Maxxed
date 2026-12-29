#!/usr/bin/env python3
"""nib2disk.py against disks this script records itself: python3 tools/tests/test_nib2disk.py [a.d64 ...]"""
import os
import random
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "lafvin"))
import nib2disk as n

TURN = {3: 7692, 2: 7142, 1: 6666, 0: 6250}


def encode(data):
    v = 0
    for b in data:
        v = v << 10 | n.GCR[b >> 4] << 5 | n.GCR[b & 15]
    return v.to_bytes(len(data) * 10 // 8, "big")


def record(d64, rng, bad=None, extra=False):
    """A .nib as a drive would read it: each track from a random place on, for 8 KB."""
    head, body, pos = bytearray(b"MNIB-1541-RAW\x03\0\0".ljust(256, b"\0")), b"", 0
    for i, track in enumerate(range(1, 42 if extra else 36)):
        count, density = n.sectors_on(track), n.usual_density(track)
        turn = b""
        for s in range(count):
            data = d64[pos:pos + 256] if track < 36 else bytes(256)
            pos += 256 if track < 36 else 0
            check = 0
            for b in data:
                check ^= b
            if (track, s) == bad:
                check ^= 1
            turn += b"\xff" * 5 + encode(bytes([8, s ^ track ^ 0x41 ^ 0x42, s, track, 0x42, 0x41, 15, 15])) + b"\x55" * 9
            turn += b"\xff" * 5 + encode(bytes([7]) + data + bytes([check, 0, 0])) + b"\x55" * 8
        turn = turn.ljust(TURN[density] + rng.randrange(-40, 40), b"\x55")
        at = rng.randrange(len(turn))
        body += (turn * 3)[at:at + n.TRACK]
        head[16 + 2 * i:18 + 2 * i] = bytes([2 * track, density])
    return bytes(head) + body


def g64_track(g64, track):
    at = int.from_bytes(g64[12 + 8 * (track - 1):][:4], "little")
    return g64[at + 2:at + 2 + int.from_bytes(g64[at:at + 2], "little")]


rng = random.Random(1541)
disks = [rng.randbytes(174848)] + [open(p, "rb").read()[:174848] for p in sys.argv[1:]]
for d64 in disks:
    kind, out = n.convert(record(d64, rng))
    assert kind == "d64" and out == d64, "plain disk"
kind, out = n.convert(record(disks[0], rng, bad=(20, 7)))
assert kind == "g64", "a bad sector must be kept as it is"
for track in range(1, 36):
    turn = g64_track(out, track)
    assert abs(len(turn) - TURN[n.usual_density(track)]) <= 40, "length of track %d" % track
    good = n.read_sectors(turn * 2, track)
    assert len(good) == n.sectors_on(track) - (track == 20), "track %d" % track
assert n.convert(record(disks[0], rng, extra=True))[0] == "g64", "data beyond track 35"
assert n.convert(b"x" * 500)[0] is None and n.convert(record(disks[0], rng)[:-5])[0] is None
if len(sys.argv) > 1 and os.environ.get("NIB_G64_OUT"):  # for a run in the emulator: a disk forced to .g64
    d64 = disks[1]
    open(os.environ["NIB_G64_OUT"], "wb").write(n.convert(record(d64, rng, extra=True))[1])
print("nib2disk: ok, %d disks" % len(disks))
