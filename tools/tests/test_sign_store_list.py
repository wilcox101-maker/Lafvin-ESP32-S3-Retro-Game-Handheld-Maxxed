#!/usr/bin/env python3
"""Tests for tools/lafvin/sign_store_list.py, with keys made for this run and thrown away. Linux: it types the
passphrases through a terminal of its own.

  test_sign_store_list.py [--vectors FOLDER]     also leaves lists, signatures and public keys for the kit's own test
"""
import base64
import hashlib
import json
import os
import pty
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib

TOOLS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "../lafvin")
STORE = os.path.join(TOOLS, "../../store")
sys.path.insert(0, TOOLS)
import sign_store_list as tool  # noqa: E402

failures = 0


def check(ok, what):
    global failures
    print("%s  %s" % ("ok  " if ok else "FAIL", what))
    failures += not ok


def typed(*args, word="correct horse", answer="yes"):
    """Runs the tool as a person would, and returns its exit code and everything on the screen"""
    pid, fd = pty.fork()
    if pid == 0:
        os.execv(sys.executable, [sys.executable, os.path.join(TOOLS, "sign_store_list.py"), *args])
    screen, seen = "", 0
    while True:
        try:
            data = os.read(fd, 4096)
        except OSError:
            break
        if not data:
            break
        screen += data.decode("utf-8", "replace")
        new = screen[seen:]
        if new.rstrip().endswith(":") and ("pass phrase" in new or "password" in new.lower()):
            os.write(fd, word.encode() + b"\n")
            seen = len(screen)
        elif new.endswith("Type yes to sign: "):
            os.write(fd, answer.encode() + b"\n")
            seen = len(screen)
    return os.waitstatus_to_exitcode(os.waitpid(pid, 0)[1]), screen


def signed_with(key, raw, context=tool.CONTEXT):
    done = subprocess.run(["openssl", "dgst", "-sha256", "-sign", key, "-passin", "pass:correct horse"], input=context + raw,
                          stdout=subprocess.PIPE, check=True)
    return base64.b64encode(done.stdout) + b"\n"


with tempfile.TemporaryDirectory() as work:
    keys, secret, store = (os.path.join(work, n) for n in ("keys", "secret", "store"))
    shutil.copytree(STORE, store, ignore=shutil.ignore_patterns("keys", "*.sig", "*.signed"))
    path = os.path.join(store, "apps.json")
    raw = json.loads(tool.read(path))
    raw.pop("number", None)
    unsigned = (json.dumps(raw, indent=2, ensure_ascii=False) + "\n").encode()
    tool.write(path, unsigned)

    code, screen = typed("--keys", keys, "new-key", os.path.join(TOOLS, "my-keys"))
    check(code and "outside this repository" in screen and not os.path.exists(os.path.join(TOOLS, "my-keys")), "no private key into the repository")
    code, screen = typed("--keys", keys, "new-key", secret)
    main_key, spare_key = (os.path.join(secret, "lafvin-store-%s-PRIVATE.pem" % n) for n in tool.NAMES)
    check(code == 0 and sorted(os.listdir(keys)) == ["main.pem", "spare.pem"], "two keys are made")
    check(all(b"ENCRYPTED" in tool.read(k) and os.stat(k).st_mode & 0o77 == 0 for k in (main_key, spare_key)), "each has a passphrase and is private")
    check(all(b"PRIVATE" not in tool.read(p) for p in tool.key_files(keys)), "the public files hold no private key")
    before = tool.read(main_key)
    check(typed("--keys", keys, "new-key", secret)[0] and tool.read(main_key) == before, "existing keys are never overwritten")

    args = ("--keys", keys, "sign", "--list", path, "--key")
    code, screen = typed(*args, main_key, answer="no")
    check(code and tool.read(path) == unsigned and not os.path.exists(path + ".sig"), "without a yes nothing is signed")
    code, screen = typed(*args, main_key, word="wrong")
    check(code and tool.read(path) == unsigned and not os.path.exists(path + ".sig"), "with a wrong passphrase nothing is signed")
    code, screen = typed(*args, main_key)
    first, first_sig = tool.read(path), tool.read(path + ".sig")
    check(code == 0 and screen.count("NEW ") == len(raw["apps"]) and json.loads(first)["number"] == 1, "the first list is signed, every app shown as new")
    pems = tool.key_files(keys)
    check(tool.signature_ok(first, first_sig, pems) and typed("--keys", keys, "verify", "--list", path)[0] == 0, "and verifies")

    changed = json.loads(first)
    changed["apps"][0]["about"] = "Another text."
    del changed["apps"][-1]
    tool.write(path, (json.dumps(changed, indent=2, ensure_ascii=False) + "\n").encode())
    check(typed("--keys", keys, "verify", "--list", path)[0] != 0, "a changed list no longer verifies")
    code, screen = typed(*args, spare_key)
    second, second_sig = tool.read(path), tool.read(path + ".sig")
    check(code == 0 and "TEXT " in screen and "about" in screen and "REMOVED " in screen and "NEW " not in screen, "only what changed is shown")
    check(json.loads(second)["number"] == 2 and tool.signature_ok(second, second_sig, pems), "the spare key signs too, and the number goes up")

    app = os.path.join(store, "%s-%s.bin" % (changed["apps"][0]["id"], changed["apps"][0]["version"]))
    good = tool.read(app)
    tool.write(app, good[:-1] + b"\0")
    check(typed(*args, main_key)[0] and tool.read(path + ".sig") == second_sig, "an app file that doesn't fit the list: not signed")
    tool.write(app, good)

    now = json.loads(second)
    other = bytearray(good[:-32])
    other[5000] ^= 1  # a build of its own, complete and with the right checksums
    tool.write(app, bytes(other) + hashlib.sha256(other).digest())
    now["apps"][0]["sha256"] = hashlib.sha256(tool.read(app)).hexdigest()
    tool.write(path, json.dumps(now).encode())
    code, screen = typed(*args, main_key)
    check(code and "new version" in screen and tool.read(path + ".sig") == second_sig, "a new file under the old version: not signed")
    tool.write(app, good)
    tool.write(path, second)

    tool.write(path + ".signed", second.replace(b"Another", b"Forged!"))
    check("NOTE" in typed(*args, main_key, answer="no")[1], "a forged record of the last list is noticed")

    other_keys, other = os.path.join(work, "other-keys"), os.path.join(work, "other")
    typed("--keys", other_keys, "new-key", other)
    stranger = os.path.join(other, "lafvin-store-main-PRIVATE.pem")
    check(typed(*args, stranger)[0] and tool.read(path + ".sig") == second_sig, "a stranger's key: refused")
    forged = signed_with(stranger, second)
    bare = signed_with(main_key, second, b"")
    check(not tool.signature_ok(second, forged, pems), "a stranger's signature is no good")
    check(not tool.signature_ok(second, bare, pems), "a signature made for something else is no good")
    check(not tool.signature_ok(second, first_sig, pems), "the signature of another list is no good")
    check(not any(tool.signature_ok(second, bad, pems) for bad in (b"", b"\n", b"x", b"AAAA", second_sig * 2, second_sig[:-6], b"A" * 5000)), "a damaged signature is no good")

    # Firmware images, laid out as tools/mkfw.py does: a partition table with one app, and that app
    table = struct.pack("<2sBBII16sI", b"\xaa\x50", 0, 0x10, 0x10000, 0x10000, b"launcher", 0).ljust(0xC00, b"\xff")
    flash = b"\xff" * 0x8000 + table + b"\xff" * 0x7400 + bytes(range(256)) * 256
    def image(version=b"1.0.20", target=tool.KIT.encode(), body=None):
        body = body or flash
        footer = struct.pack("<8s28s28s28sII", b"RG_IMG_0", b"ReMaxxed", version, target, 1798700000, zlib.crc32(body))
        return body + footer.ljust(256, b"\xff")

    def refused(data):
        tool.write(img, data)
        return typed("--keys", keys, "verify-image", img)[0] != 0

    img = os.path.join(work, "test.img")
    plain = image()
    args = ("--keys", keys, "sign-image", img, "--key")
    check(refused(plain), "an unsigned image doesn't verify")
    check(typed(*args, main_key, answer="no")[0] and tool.read(img) == plain, "without a yes the image stays as it was")
    check(typed(*args, stranger)[0] and tool.read(img) == plain, "nor is it signed with a stranger's key")
    code, screen = typed(*args, main_key)
    good_image = tool.read(img)
    check(code == 0 and "1.0.20" in screen and len(good_image) == len(plain) and good_image[:-156] == plain[:-156], "an image is signed, and only its empty end is used")
    check(typed("--keys", keys, "verify-image", img)[0] == 0, "and verifies")
    check(typed(*args, main_key)[0] and tool.read(img) == good_image, "it isn't signed twice")
    tool.write(img, plain)
    typed(*args, spare_key)
    spare_image = tool.read(img)
    check(not refused(spare_image), "the spare key signs images too")
    end = good_image[-156:]
    body_changed = image(body=flash[:-1] + b"\0")[:-156] + end
    version_changed = image(version=b"9.9.99")[:-156] + end
    foreign = bytearray(plain)
    raw_sig = base64.b64decode(signed_with(stranger, plain[:-156], tool.IMAGE_CONTEXT))
    foreign[-156:] = (b"SIG1" + bytes([len(raw_sig)]) + raw_sig).ljust(156, b"\xff")
    raw_sig = base64.b64decode(signed_with(main_key, plain[:-156]))
    as_list = plain[:-156] + (b"SIG1" + bytes([len(raw_sig)]) + raw_sig).ljust(156, b"\xff")
    bad_images = {"changed": body_changed, "version": version_changed, "stranger": bytes(foreign), "list-context": as_list, "unsigned": plain,
                  "length-0": good_image[:-152] + b"\0" + good_image[-151:], "length-255": good_image[:-152] + b"\xff" + good_image[-151:],
                  "after-signature": good_image[:-1] + b"x", "zeros-for-end": plain[:-156] + bytes(156), "other-kit": image(target=b"other")[:-156] + end}
    for name, data in bad_images.items():
        check(refused(data), "image refused: %s" % name)

    h = os.path.join(work, "store_keys.h")
    check(typed("--keys", keys, "header", h)[0] == 0 and tool.read(h).count(b"0x") == 182, "the keys as C")

    if "--vectors" in sys.argv:
        out = sys.argv[sys.argv.index("--vectors") + 1]
        os.makedirs(out, exist_ok=True)
        padded = second.replace(b"\n", b"\r\n")
        for name, data in {"1-good.json": first, "1-good.json.sig": first_sig, "2-good-spare.json": second, "2-good-spare.json.sig": second_sig,
                           "bad-changed.json": second.replace(b"Another", b"Changed"), "bad-changed.json.sig": second_sig,
                           "bad-stranger.json": second, "bad-stranger.json.sig": forged, "bad-context.json": second, "bad-context.json.sig": bare,
                           "bad-line-ends.json": padded, "bad-line-ends.json.sig": second_sig, "bad-empty-sig.json": second, "bad-empty-sig.json.sig": b"",
                           "bad-cut-sig.json": second, "bad-cut-sig.json.sig": second_sig[:40], "bad-long-sig.json": second,
                           "bad-long-sig.json.sig": b"A" * 5000, "good-main.img": good_image, "good-spare.img": spare_image,
                           **{"bad-%s.img" % n: d for n, d in bad_images.items()}, "store_keys.h": tool.read(h)}.items():
            tool.write(os.path.join(out, name), data)

print("%d failed" % failures)
sys.exit(failures > 0)
