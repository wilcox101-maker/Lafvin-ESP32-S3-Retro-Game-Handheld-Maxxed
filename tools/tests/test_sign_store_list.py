#!/usr/bin/env python3
"""Tests for tools/lafvin/sign_store_list.py, with keys made for this run and thrown away. Linux: it types the
passphrases through a terminal of its own.

  test_sign_store_list.py [--vectors FOLDER]     also leaves lists, signatures and public keys for the kit's own test
"""
import base64
import json
import os
import pty
import shutil
import subprocess
import sys
import tempfile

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
                           "bad-long-sig.json.sig": b"A" * 5000, "store_keys.h": tool.read(h)}.items():
            tool.write(os.path.join(out, name), data)

print("%d failed" % failures)
sys.exit(failures > 0)
