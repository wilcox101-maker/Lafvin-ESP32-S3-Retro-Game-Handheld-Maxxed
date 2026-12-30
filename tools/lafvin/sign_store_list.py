#!/usr/bin/env python3
"""Signs the store list of extra apps, so that kits can tell it from a forged one. Guide: docs/lafvin/signing.md. MIT licence.

  sign_store_list.py new-key FOLDER          makes your two keys (main and spare), each with a passphrase
  sign_store_list.py sign --key FILE         shows what changed, asks, then signs store/apps.json
  sign_store_list.py verify [--list FILE]    checks a signed list with the public keys in store/keys
  sign_store_list.py header FILE.h           writes the public keys as C, for the firmware

Only new-key and sign need a private key, and both run on the owner's own computer. A private key never goes into the
repository: this script refuses to put one there. Needs Python 3 and OpenSSL (on Windows the one in Git for Windows).
"""
import argparse
import base64
import hashlib
import json
import os
import re
import sys
import tempfile

from make_store_entry import check_list
from store_list import BadList, read_list
from store_signature import CONTEXT, NAMES, SIG_MAX, Trouble, key_files, public_der, run, signature_ok

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../.."))
LIST = os.path.join(ROOT, "store", "apps.json")
KEYS = os.path.join(ROOT, "store", "keys")


def write(path, data):
    with open(path + ".tmp", "wb") as f:
        f.write(data)
    os.replace(path + ".tmp", path)


def read(path, most=1 << 20):
    with open(path, "rb") as f:
        return f.read(most)


def inside(path, folder):
    path, folder = os.path.realpath(path), os.path.realpath(folder)
    try:
        return os.path.commonpath([os.path.normcase(path), os.path.normcase(folder)]) == os.path.normcase(folder)
    except ValueError:  # another drive
        return False


def new_key(folder, keys):
    if inside(folder, ROOT):
        raise Trouble("Choose a folder outside this repository. A private key must never get into it.")
    os.makedirs(folder, exist_ok=True)
    os.makedirs(keys, exist_ok=True)
    private = [os.path.join(folder, "lafvin-store-%s-PRIVATE.pem" % name) for name in NAMES]
    public = [os.path.join(keys, name + ".pem") for name in NAMES]
    there = [p for p in private + public if os.path.exists(p)]
    if there:
        raise Trouble("Already there, nothing was changed: %s" % ", ".join(there))
    made = []
    try:
        for name, secret, open_part in zip(NAMES, private, public):
            print("\nThe %s key. Choose a passphrase for it; you type it twice, and once more to read the public part." % name)
            made.append(secret)
            run("genpkey", "-algorithm", "EC", "-pkeyopt", "ec_paramgen_curve:P-256", "-pkeyopt", "ec_param_enc:named_curve",
                "-aes-256-cbc", "-out", secret, ask=True)
            if b"ENCRYPTED" not in read(secret):
                raise Trouble("OpenSSL made a key without a passphrase.")
            if os.name == "posix":
                os.chmod(secret, 0o600)
            made.append(open_part)
            write(open_part, run("pkey", "-in", secret, "-pubout", ask=True))
            public_der(open_part)
    except BaseException:
        for path in made:  # made by this run a moment ago, and useless on their own
            if os.path.exists(path):
                os.remove(path)
        raise
    print("\nDone. PRIVATE, keep for yourself:\n  %s\n  %s" % tuple(private))
    print("Move the spare one to a USB stick that you keep somewhere else, and write both passphrases down on paper.")
    print("Public, belongs in the repository:\n  %s\n  %s" % tuple(public))


def changes(old, new):
    """What signing this would mean, one line each"""
    was, now = {a["id"]: a for a in old}, {a["id"]: a for a in new}
    lines = []
    for id_, app in now.items():
        before = was.get(id_)
        if not before:
            lines.append("NEW      %s %s" % (app["name"], app["version"]))
        elif before["sha256"] != app["sha256"]:
            lines.append("CHANGED  %s %s -> %s" % (app["name"], before["version"], app["version"]))
        elif before != app:
            lines.append("TEXT     %s: %s" % (app["name"], ", ".join(sorted(k for k in set(app) | set(before) if app.get(k) != before.get(k)))))
        else:
            continue
        lines.append("         source   %s" % app["source"])
        lines.append("         SHA-256  %s" % app["sha256"])
    lines += ["REMOVED  %s" % a["name"] for id_, a in was.items() if id_ not in now]
    return lines


def set_number(raw, number):
    """Puts the number in without touching anything else, so that a change of the list stays easy to read"""
    text = raw.decode("utf-8").replace("\r\n", "\n")
    text, there = re.subn(r'(?m)^(  "number": )\d+(,)$', r"\g<1>%d\2" % number, text)
    if not there:
        text, there = re.subn(r'(?m)^(  "kit": "[^"]*",)$', r'\1\n  "number": %d,' % number, text)
    if there != 1 or json.loads(text).get("number") != number:
        raise Trouble("The list is not laid out as expected (two spaces, one field a line).")
    return text.encode("utf-8")


def sign(key, path, keys, answer=None):
    pems = key_files(keys)
    if inside(key, ROOT):
        raise Trouble("This private key lies in the repository. Move it out before anything else.")
    if b"ENCRYPTED" not in read(key):
        raise Trouble("This key has no passphrase. Make keys with new-key.")
    count = check_list(path, False, True)
    raw = read(path)
    apps, number = read_list(raw, True), json.loads(raw).get("number", 0)
    last = path + ".signed"  # what was signed last time, to compare with
    old, old_number = [], 0
    if os.path.exists(last):
        old_raw = read(last)
        old, old_number = read_list(old_raw, True), json.loads(old_raw).get("number", 0)
        if not os.path.exists(path + ".sig") or not signature_ok(old_raw, read(path + ".sig", SIG_MAX + 1), pems):
            print("NOTE: the list signed last time can't be confirmed, so every app is shown as new.")
            old = []
    number = max(number, old_number) + 1
    lines = changes(old, apps)
    print("List number %d, %d apps. Since the last signed list:\n" % (number, count))
    print("\n".join("  " + line for line in lines) or "  no change to the apps")
    print("\nSigning tells every kit that you stand behind these apps.")
    if (answer or input)("Type yes to sign: ").strip().lower() != "yes":
        raise Trouble("Nothing was signed.")
    raw = set_number(raw, number)
    read_list(raw, True)
    with tempfile.TemporaryDirectory() as folder:
        message = os.path.join(folder, "message")
        write(message, CONTEXT + raw)
        signature = run("dgst", "-sha256", "-sign", key, message, ask=True)
    text = base64.b64encode(signature) + b"\n"
    if not signature_ok(raw, text, pems):
        raise Trouble("This key doesn't belong to the public keys in %s. Nothing was changed." % keys)
    write(path, raw)
    write(path + ".sig", text)
    write(last, raw)
    print("Signed: list number %d. Commit apps.json, apps.json.sig and apps.json.signed together." % number)


def verify(path, keys):
    raw = read(path)
    if not signature_ok(raw, read(path + ".sig", SIG_MAX + 1), key_files(keys)):
        raise Trouble("The signature does NOT fit this list.")
    apps = read_list(raw, True)
    number = json.loads(raw).get("number")
    if not number:
        raise Trouble("The list has no number.")
    print("Good signature: list number %d, %d apps." % (number, len(apps)))


def header(out, keys):
    lines = ["// Public keys for the store list, made by tools/lafvin/sign_store_list.py header. Do not edit.", "#pragma once", "",
             "#include <stdint.h>", "", "#define STORE_KEYS_COUNT %d" % len(NAMES), "",
             "static const uint8_t store_keys[STORE_KEYS_COUNT][91] = { // DER, SubjectPublicKeyInfo, P-256"]
    for name, pem in zip(NAMES, key_files(keys)):
        der = public_der(pem)
        lines.append("    { // %s, SHA-256 %s" % (name, hashlib.sha256(der).hexdigest()))
        lines += ["        " + " ".join("0x%02x," % b for b in der[i:i + 16]) for i in range(0, len(der), 16)]
        lines.append("    },")
    write(out, ("\n".join(lines) + "\n};\n").encode())


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--keys", default=KEYS, help="folder of the public keys")
    sub = parser.add_subparsers(dest="what", required=True)
    sub.add_parser("new-key").add_argument("folder")
    p = sub.add_parser("sign")
    p.add_argument("--key", required=True)
    p.add_argument("--list", default=LIST)
    sub.add_parser("verify").add_argument("--list", default=LIST)
    sub.add_parser("header").add_argument("file")
    args = parser.parse_args()
    try:
        if args.what == "new-key":
            new_key(args.folder, args.keys)
        elif args.what == "sign":
            sign(args.key, args.list, args.keys)
        elif args.what == "verify":
            verify(args.list, args.keys)
        else:
            header(args.file, args.keys)
    except (Trouble, BadList, ValueError, OSError) as e:
        sys.exit("\n%s" % e)
    except (KeyboardInterrupt, EOFError):
        sys.exit("\nStopped.")


if __name__ == "__main__":
    main()
