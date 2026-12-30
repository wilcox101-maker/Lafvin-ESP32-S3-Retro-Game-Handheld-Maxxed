#!/usr/bin/env python3
"""Hostile station lists against tools/lafvin/station_list.py, and the same lists against the kit's own code.

  test_station_list.py [station_list_kit]     the second is tools/tests/station_list_kit.c
"""
import os
import random
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../lafvin"))
from station_list import BadStations, LIST_MAX, read_stations  # noqa: E402

KIT_TOOL = sys.argv[1] if len(sys.argv) > 1 else None
A = "http://radio.example.org/a.mp3"
failures = 0


def make(*stations, genre="Jazz"):
    return ("#EXTM3U\n#EXTGRP:%s\n" % genre + "".join("#EXTINF:-1,%s\n%s\n" % s for s in stations)).encode("utf-8")


def at(address):
    return make(("One", address))


def many(count, genres=1):
    text = "#EXTM3U\n"
    for i in range(count):
        if i % (count // genres) == 0:
            text += "#EXTGRP:G%d\n" % i
        text += "#EXTINF:-1,S%d\nhttp://a.org/%d\n" % (i, i)
    return text.encode()


def verdict(raw):
    try:
        return read_stations(raw), ""
    except BadStations as e:
        return None, str(e)


def kit_reads(raws):
    """What the kit's code makes of each list"""
    out = []
    with tempfile.TemporaryDirectory() as folder:
        for start in range(0, len(raws), 200):
            paths = []
            for i, raw in enumerate(raws[start:start + 200]):
                paths.append(os.path.join(folder, str(i)))
                with open(paths[-1], "wb") as f:
                    f.write(raw)
            run = subprocess.run([KIT_TOOL] + paths, capture_output=True, timeout=60)
            if run.returncode:
                raise SystemExit("the kit's code failed on one of the lists from %d\n%s" % (start, run.stderr.decode()))
            for answer in run.stdout.split(b"\x1d")[1:]:
                out.append([tuple(s.decode("latin-1").split("\x1f")) for s in answer.split(b"\x1e")[1:]])
    return out


def check(ok, what):
    global failures
    print("%s  %s" % ("ok  " if ok else "FAIL", what))
    failures += not ok


GOOD = {
    "one station": at(A),
    "no line feed at the end": at(A)[:-1],
    "a comma in the name": make(("One, two", A)),
    "a port and a query": at("https://radio.example.org:8443/a?b=c&d=e;f"),
    "a server without a path": at("https://radio.example.org"),
    "the longest texts": make(("n" * 63, "http://a.org/" + "x" * 242), genre="g" * 31),
    "250 stations in 25 genres": many(250, 25),
    "64 in one genre": many(64),
}
BAD = {
    "nothing": b"",
    "only the first line": b"#EXTM3U\n",
    "a web page": b"<!DOCTYPE html><title>404</title>",
    "a byte order mark": b"\xef\xbb\xbf" + at(A),
    "Windows line ends": at(A).replace(b"\n", b"\r\n"),
    "a line end only the kit sees": make(("One\r#EXTGRP:Other", A)),
    "a zero byte": at(A + "\0x"),
    "a tab": make(("One\ttwo", A)),
    "a terminal command": make(("\x1b[2J", A)),
    "letters outside ASCII": make(("Caf\u00e9", A)),
    "text turned right to left": make(("a\u202eb", A)),
    "an empty line": at(A) + b"\n",
    "a comment": at(A) + b"# hello\n",
    "a GitHub log command": at(A) + b"::set-output name=a::b\n",
    "no genre": b"#EXTM3U\n#EXTINF:-1,One\n" + A.encode(),
    "an empty genre": make(("One", A), genre=""),
    "a genre without stations": at(A) + b"#EXTGRP:Rock\n",
    "a genre twice": make(("One", A)) + b"#EXTGRP:jazz\n#EXTINF:-1,Two\nhttp://a.org/2\n",
    "a genre that is too long": make(("One", A), genre="g" * 32),
    "a name that is too long": make(("n" * 64, A)),
    "an empty name": make(("", A)),
    "a name of blanks": make(("   ", A)),
    "HTML in the name": make(("<script>alert(1)</script>", A)),
    "HTML in the genre": make(("One", A), genre="<b>"),
    "a name without an address": at(A) + b"#EXTINF:-1,Two\n",
    "an address without a name": at(A) + b"http://a.org/2\n",
    "two names": b"#EXTM3U\n#EXTGRP:Jazz\n#EXTINF:-1,One\n#EXTINF:-1,Two\n" + A.encode(),
    "another length": at(A).replace(b":-1,", b":180,"),
    "an address twice": make(("One", A), ("Two", A)),
    "a name twice": make(("One", A), ("ONE", A + "2")),
    "an address that is too long": at("http://a.org/" + "x" * 243),
    "65 in one genre": many(65),
    "251 stations": many(251, 25),
    "31 genres": many(31, 31),
    "too long": at(A) + b" " * LIST_MAX,
    "a file on the card": at("file:///sd/retro-go/config"),
    "another protocol": at("ftp://a.org/x"),
    "a javascript: link": at("javascript:alert(1)"),
    "capitals in http": at("HTTP://a.org/x"),
    "no server": at("http:///x"),
    "a blank in the address": at("http://a.org/a b"),
    "a quote in the address": at('http://a.org/"x'),
    "an angle bracket in the address": at("http://a.org/<x>"),
    "a backslash": at("http://a.org\\@evil.org/"),
    "a backtick": at("http://a.org/`x`"),
    "a user name": at("http://a.org@evil.org/"),
    "a user name and password": at("http://a:b@evil.org/"),
    "a query straight after the server": at("http://a.org?@evil.org/"),
    "localhost": at("http://localhost/x"),
    "a name under localhost": at("http://a.localhost/x"),
    "this machine": at("http://127.0.0.1/x"),
    "a router": at("http://192.168.1.1/reboot"),
    "a router with a dot at the end": at("http://192.168.1.1./"),
    "a router as one number": at("http://3232235777/"),
    "a router in hex": at("http://0xc0a80101/"),
    "a router in hex parts": at("http://0xc0.0xa8.0x01.0x01/"),
    "a router in octal": at("http://0300.0250.1.1/"),
    "a link-local address": at("http://169.254.169.254/latest"),
    "IPv6": at("http://[::1]/"),
    "a public number": at("http://8.8.8.8/x"),
    "a name without a dot": at("http://router/x"),
    "a name of the home network": at("http://fritz.local/x"),
    "a dot at the end": at("http://a.org./x"),
    "two dots": at("http://a..org/x"),
    "port 0": at("http://a.org:0/x"),
    "port 70000": at("http://a.org:70000/x"),
    "an empty port": at("http://a.org:/x"),
}


def mutate(rng):
    """A good list with a few random changes"""
    raw = bytearray(make(("One", A), ("Two, too", "https://b.org:81/x?y=z")) + b"#EXTGRP:Rock\n#EXTINF:-1,Three\nhttp://c.org/\n")
    spice = [b"\n", b"\r", b"\0", b"#", b",", b":", b"@", b" ", b"/", b"\xff", b"#EXTGRP:X\n", b"#EXTINF:-1,Y\n", b"http://d.org/\n",
             b"x" * 60, b"A", b"9", b"."]
    for _ in range(rng.randrange(1, 4)):
        spot = rng.randrange(len(raw) + 1)
        raw[spot:spot + rng.choice([0, 0, 1, 2, 12])] = rng.choice(spice)
    return bytes(raw)


for what, raw in GOOD.items():
    stations, why = verdict(raw)
    check(stations is not None, "allowed: %s %s" % (what, why))
for what, raw in BAD.items():
    stations, why = verdict(raw)
    check(stations is None and why.isprintable() and why.isascii(), "refused: %s (%s)" % (what, why))

if KIT_TOOL:
    # Whatever passes here must mean the same to the kit; the sanitizers speak up if a list harms the kit's code
    for what, kit in zip(GOOD, kit_reads(list(GOOD.values()))):
        check(kit == verdict(GOOD[what])[0], "the kit reads the same: %s" % what)
    kit_reads([raw[:LIST_MAX] for raw in BAD.values()])
    rng = random.Random(1)
    lists = [mutate(rng) for _ in range(20000)]
    passed = differ = 0
    for raw, kit in zip(lists, kit_reads(lists)):
        stations = verdict(raw)[0]
        if stations is not None:
            passed += 1
            if kit != stations:
                differ += 1
                print("DIFFERS %r" % raw)
    check(differ == 0 and passed > 500, "%d changed lists that pass mean the same to the kit" % passed)

print("%d failed" % failures)
sys.exit(failures > 0)
