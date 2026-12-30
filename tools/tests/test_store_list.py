#!/usr/bin/env python3
"""Hostile store lists against tools/lafvin/store_list.py, and the same lists against the kit's own code.

  test_store_list.py [store_list_kit]     the second is tools/tests/store_list_kit.c, built as store.yml does
"""
import copy
import json
import os
import random
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../lafvin"))
from store_list import BadList, FIELDS, KIT, LIST_MAX, OFFICIAL_DOWNLOAD, read_list  # noqa: E402

ENTRY = {"id": "test", "name": "Test", "version": "1.0", "about": "A test.", "licence": "MIT",
         "source": "https://github.com/a/b/tree/main/c", "download": OFFICIAL_DOWNLOAD % ("test", "1.0"), "size": 100000,
         "sha256": "0123456789abcdef" * 4}
KIT_TOOL = sys.argv[1] if len(sys.argv) > 1 else None
failures = 0


def make(*entries, **root):
    return json.dumps({"format": 1, "kit": KIT, "apps": list(entries), **root}).encode()


def but(**changes):
    entry = {**ENTRY, **changes}
    return make({k: v for k, v in entry.items() if v is not None})


def swap(old, new):
    raw = make(ENTRY)
    assert raw.count(old) == 1, old
    return raw.replace(old, new)


def verdict(raw, official=True):
    try:
        return read_list(raw, official), ""
    except BadList as e:
        return None, str(e)


def kit_reads(raws):
    """What the kit's code makes of each list"""
    names = ("id", "name", "version", "about", "licence", "source", "download", "sha256", "folder", "extensions")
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
                apps = [app.decode("utf-8", "replace").split("\x1f") for app in answer.split(b"\x1e")[1:]]
                out.append([{**dict(zip(names, app)), "size": int(app[10])} for app in apps])
    return out


def check(ok, what):
    global failures
    print("%s  %s" % ("ok  " if ok else "FAIL", what))
    failures += not ok


def full(entry):
    return {**{f: "" for f in FIELDS}, **entry}


GOOD = {
    "a good list": make(ENTRY),
    "an empty list": make(),
    "a numbered list": make(ENTRY, number=7),
    "an app with games": but(folder="snes", extensions="smc sfc"),
    "letters with accents": but(name="Caf\u00e9 \u00fcber"),
    "text that looks like code, but can do nothing": but(about="'; DROP TABLE x -- %s%n ${x} {{7*7}} & \" onload=1"),
}
BAD = {
    "HTML in the name": but(name="<script>alert(1)</script>"),
    "HTML in the text": but(about="<img src=x onerror=alert(1)>"),
    "HTML in the licence": but(licence="MIT<b>"),
    "HTML written with escapes": swap(b'"A test."', b'"\\u003cscript\\u003e"'),
    "a javascript: link": but(source="javascript:alert(1)"),
    "a data: link": but(source="data:text/html,x"),
    "a link that leaves its quotes": but(source='https://github.com/a/b" onmouseover="x'),
    "a link without TLS": but(source="http://github.com/a/b"),
    "a link to a stranger": but(source="https://github.com.evil.example/a/b"),
    "a link with a name in front of the host": but(source="https://github.com@evil.example/a/b"),
    "a link with a query": but(source="https://github.com/a/b?x=1"),
    "a link that climbs": but(source="https://github.com/a/b/../../evil"),
    "a download from a stranger": but(download="https://evil.example/test-1.0.bin"),
    "a download from another repository": but(download="https://raw.githubusercontent.com/evil/x/main/store/test-1.0.bin"),
    "a download of another app": but(download=OFFICIAL_DOWNLOAD % ("other", "1.0")),
    "a download of another version": but(download=OFFICIAL_DOWNLOAD % ("test", "0.9")),
    "a path as the id": but(id="../../x"),
    "the list's own id": but(id="list", download=OFFICIAL_DOWNLOAD % ("list", "1.0")),
    "an id in capitals": but(id="Test"),
    "an id with a line end": but(id="test\n"),
    "a path in the version": but(version="../1", download=OFFICIAL_DOWNLOAD % ("test", "../1")),
    "a path as the folder": but(folder="../x", extensions="a"),
    "a folder without extensions": but(folder="x"),
    "a line break in the text": but(about="one\ntwo"),
    "a GitHub log command": but(name="x\n::set-output name=a::b"),
    "a zero byte": but(name="a\0b"),
    "a delete character": but(name="a\x7fb"),
    "text turned right to left": but(name="abc\u202excod"),
    "an invisible space": but(name="a\u200bb"),
    "half a letter": swap(b'"Test"', b'"\\ud800"'),
    "a name of blanks": but(name="   "),
    "a name that is too long": but(name="x" * 32),
    "a name too long in bytes": but(name="\u00fc" * 16),
    "no licence": but(licence=None),
    "no source": but(source=None),
    "no checksum": but(sha256=None),
    "a short checksum": but(sha256="00"),
    "a checksum in capitals": but(sha256="0123456789ABCDEF" * 4),
    "a number as the name": but(name=7),
    "a list as the name": but(name=["x"]),
    "true as the size": but(size=True),
    "a size in quotes": but(size="100000"),
    "half a byte": but(size=100000.5),
    "a size below nought": but(size=-1),
    "a size past the slot": but(size=1920 * 1024 + 1),
    "an endless size": swap(b"100000", b"1e999"),
    "NaN as the size": swap(b"100000", b"NaN"),
    "a size with 5,000 digits": swap(b"100000", b"9" * 5000),
    "an unknown field": but(run="rm -rf /"),
    "a field for JavaScript's prototype": swap(b'"id"', b'"__proto__": {"x": 1}, "id"'),
    "two downloads": swap(b'"download"', b'"download": "https://evil.example/x.bin", "download"'),
    "two downloads, one in capitals": swap(b'"download"', b'"Download": "https://evil.example/x.bin", "download"'),
    "two downloads, one with escapes": swap(b'"download"', b'"\\u0064ownload": "https://evil.example/x.bin", "download"'),
    "two lists of apps": swap(b'"apps"', b'"apps": [], "apps"'),
    "the same app twice": make(ENTRY, ENTRY),
    "two apps with one name": make(ENTRY, {**ENTRY, "id": "b", "name": "T\u00e9 st.", "download": OFFICIAL_DOWNLOAD % ("b", "1.0")}),
    "a name with a letter that looks like ours": but(name="T\u0435st"),
    "a name without letters": but(name="..."),
    "33 apps": make(*[{**ENTRY, "id": "a%d" % i, "download": OFFICIAL_DOWNLOAD % ("a%d" % i, "1.0")} for i in range(33)]),
    "something after the list": make(ENTRY) + b"x",
    "a list cut short": make(ENTRY)[:-5],
    "an unknown field beside the apps": make(ENTRY, note="x"),
    "nought as the number": make(ENTRY, number=0),
    "true as the number": make(ENTRY, number=True),
    "a number past 31 bits": make(ENTRY, number=2**31),
    "a list for another kit": make(ENTRY, kit="other"),
    "true as the format": make(ENTRY, format=True),
    "null for the apps": make(apps=None),
    "an app that is no object": make(ENTRY, [1]),
    "deep brackets": b"[" * 60000,
    "deep objects": b'{"a":' * 12000,
    "too long": make(ENTRY) + b" " * LIST_MAX,
    "bytes that are not UTF-8": swap(b"Test", b"T\xffst"),
    "a byte order mark": b"\xef\xbb\xbf" + make(ENTRY),
    "nothing": b"",
    "a web page": b"<!DOCTYPE html><title>404</title>",
}


def mutate(rng):
    """A good list with a few random changes, both to the values and to the bytes"""
    entry = copy.deepcopy(ENTRY)
    spice = ["<", "\"", "\\", "\n", "\u202e", "\u00fc", "/", "..", "%s", "\0", "A", " ", "x" * 40, "\U0001f600"]
    for _ in range(rng.randrange(3)):
        field = rng.choice(list(entry))
        value = entry[field]
        if isinstance(value, str):
            at = rng.randrange(len(value) + 1)
            entry[field] = value[:at] + rng.choice(spice) + value[at:]
        else:
            entry[field] = rng.choice([0, -1, 4095, 4096, 1e9, None, "1", [], 1966080, 1966081])
    raw = bytearray(json.dumps({"format": 1, "kit": KIT, "apps": [entry]}, ensure_ascii=rng.random() < 0.5).encode())
    for _ in range(rng.choice([0, 0, 0, 1, 3])):
        at = rng.randrange(len(raw))
        raw[at:at + rng.randrange(3)] = bytes(rng.choice(b'{}[]",:\\0e-u\xff aA') for _ in range(rng.randrange(3)))
    return bytes(raw)


for what, raw in GOOD.items():
    apps, why = verdict(raw)
    check(apps is not None, "allowed: %s %s" % (what, why))
for what, raw in BAD.items():
    apps, why = verdict(raw)
    check(apps is None and why.isprintable() and why.isascii(), "refused: %s (%s)" % (what, why))
check(verdict(but(download="https://10.0.2.2:8443/a.bin"), False)[0] is not None, "allowed in a list of one's own: another server")

if KIT_TOOL:
    # Whatever passes here must mean the same to the kit; the sanitizers speak up if a list harms the kit's code
    for what, kit in zip(GOOD, kit_reads(list(GOOD.values()))):
        check(kit == [full(a) for a in verdict(GOOD[what])[0]], "the kit reads the same: %s" % what)
    print("the kit's own rules are looser, so these stop only here: %s" % "; ".join(
        what for what, kit in zip(BAD, kit_reads([raw[:LIST_MAX] for raw in BAD.values()])) if kit))
    rng = random.Random(1)
    lists = [mutate(rng) for _ in range(6000)]
    passed = differ = 0
    for raw, kit in zip(lists, kit_reads(lists)):
        for official in (True, False):
            apps = verdict(raw, official)[0]
            if apps is not None:
                passed += 1
                if kit != [full(a) for a in apps]:
                    differ += 1
                    print("DIFFERS %r" % raw)
    check(differ == 0 and passed > 500, "%d changed lists that pass mean the same to the kit" % passed)

print("%d failed" % failures)
sys.exit(failures > 0)
