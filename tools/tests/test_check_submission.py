#!/usr/bin/env python3
"""Folders of apps, good and bad, against tools/lafvin/check_submission.py"""
import hashlib
import os
import sys
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../lafvin"))
from check_submission import check_built, check_folder  # noqa: E402

failures = 0


def check(ok, what):
    global failures
    print("%s  %s" % ("ok  " if ok else "FAIL", what))
    failures += not ok


def folder(work, name="my-app", **files):
    path = os.path.join(work, name)
    os.makedirs(os.path.join(path, "main"))
    for file, data in {"LICENCE.txt": b"MIT", "README.md": b"# My app", "version.txt": b"1.0\n", "main/main.c": b"int x;", **files}.items():
        if data is not None:
            os.makedirs(os.path.dirname(os.path.join(path, file)), exist_ok=True)
            with open(os.path.join(path, file), "wb") as f:
                f.write(data)
    return path


def app(name, version=b"1.0"):
    data = bytearray(8192 - 32)
    data[0], data[12], data[23] = 0xE9, 9, 1
    data[32:36], data[48:48 + len(version)] = b"\x32\x54\xCD\xAB", version
    data[288:300], data[300:317], data[324:324 + len(name)] = b"LAFVINAP\1\0\0\0", b"lafvin-retro-game", name
    return bytes(data) + hashlib.sha256(data).digest()


def wrong(text, name="my-app", **files):
    with tempfile.TemporaryDirectory() as work:
        found = check_folder(folder(work, name, **files))
        check(len(found) == 1 and text in found[0] and found[0].isascii() and found[0].isprintable(), "refused: %s %s" % (text, found))


with tempfile.TemporaryDirectory() as work:
    good = folder(work, **{"build/my-app.bin": app(b"my-app")})
    check(check_folder(good) == [] and check_built(good) == [], "a good app, built")
    check(check_built(folder(work, "other", **{"build/other.bin": app(b"my-app")})) != [], "built with another app's id")
    check(check_built(folder(work, "older", **{"build/older.bin": app(b"older", b"0.9")})) != [], "built with another version")
    check(check_built(folder(work, "broken", **{"build/broken.bin": app(b"broken")[:-1] + b"x"})) != [], "a damaged build")
    check(check_built(folder(work, "none")) != [], "nothing built")
    link = folder(work, "link")
    os.symlink("/etc/passwd", os.path.join(link, "main/data.c"))
    check(any("link" in w for w in check_folder(link)), "refused: a link out of the folder")
wrong("licence", **{"LICENCE.txt": None})
wrong("README", **{"README.md": None})
wrong("version.txt", **{"version.txt": None})
wrong("version.txt", **{"version.txt": b"1.0 beta\n::error::x"})
wrong("version.txt", **{"version.txt": b"1.2.3.4.5.6.7.8.9"})
wrong("app's id", "My_App")
wrong("app's id", "an-id-that-is-too-long")
wrong("built", **{"main/lib.a": b"x"})
wrong("built", **{"main/picture.c": b"\x7fELF\x01\x01"})
wrong("built", **{"sub/build/x.bin": b"x"})

print("%d failed" % failures)
sys.exit(failures > 0)
