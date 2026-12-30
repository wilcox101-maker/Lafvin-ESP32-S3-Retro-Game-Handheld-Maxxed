#!/usr/bin/env python3
"""Entries for the store list of extra apps (store/apps.json), see docs/lafvin/apps.md. MIT licence.

  make_store_entry.py kit-test.bin --name "Kit test" --about "..." --licence MIT --source URL --download URL
      checks a built app the way the kit does and prints its entry; --list prints a whole list with it
  make_store_entry.py --check store/apps.json [--official] [--fetch]
      checks a list by the rules in store_list.py. --official: our own list, so stricter, and every app's file must lie
      beside it and match, and so must the signature once store/keys has the public keys; --fetch: download the apps and check those instead
"""
import argparse
import hashlib
import json
import os
import sys
import urllib.request

from store_list import KIT, LIST_MAX, SLOT, check_entry, read_list
from store_signature import SIG_MAX, Trouble, key_files, signature_ok


def text(data):
    return data.split(b"\0")[0].decode("utf-8", "replace")


def check_app(data):
    """Returns the id and version of a built app, or raises ValueError"""
    if len(data) > SLOT:
        raise ValueError("%d bytes, the slot has %d" % (len(data), SLOT))
    if len(data) < 1024 or data[0] != 0xE9 or data[32:36] != b"\x32\x54\xCD\xAB":
        raise ValueError("not an ESP-IDF app")
    if data[12:14] != b"\x09\x00":
        raise ValueError("not for the ESP32-S3")
    if data[23] != 1 or hashlib.sha256(data[:-32]).digest() != data[-32:]:
        raise ValueError("its own checksum is missing or wrong")
    if data[288:296] != b"LAFVINAP" or data[296:300] != b"\1\0\0\0" or text(data[300:324]) != KIT:
        raise ValueError("not built with extras/kit")
    return text(data[324:340]), text(data[48:80])


def check_list(path, fetch, official, signed=False):
    with open(path, "rb") as f:
        apps = read_list(f.read(LIST_MAX + 1), official)
    keys = os.path.join(os.path.dirname(path), "keys")
    if signed and os.path.isdir(keys):
        with open(path, "rb") as f, open(path + ".sig", "rb") as g:
            if not signature_ok(f.read(LIST_MAX), g.read(SIG_MAX + 1), key_files(keys)):
                raise ValueError("the signature doesn't fit the list; the owner has to sign it again (docs/lafvin/signing.md)")
    for entry in apps:
        try:
            if fetch:
                app = urllib.request.urlopen(entry["download"], timeout=60).read(SLOT + 1)
            elif official:  # the file that is about to be published, beside the list
                with open(os.path.join(os.path.dirname(path), "%s-%s.bin" % (entry["id"], entry["version"])), "rb") as f:
                    app = f.read(SLOT + 1)
            else:
                continue
            if len(app) != entry["size"] or hashlib.sha256(app).hexdigest() != entry["sha256"]:
                raise ValueError("the app is not the file in the entry")
            if check_app(app) != (entry["id"], entry["version"]):
                raise ValueError("the file holds a different app or version")
        except (ValueError, OSError) as e:
            raise ValueError("%s: %s" % (entry["id"], e))
    return len(apps)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("app", nargs="?")
    parser.add_argument("--check", metavar="LIST")
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--official", action="store_true")
    parser.add_argument("--list", action="store_true")
    for name in ("name", "about", "licence", "source", "download", "folder", "extensions"):
        parser.add_argument("--" + name, default="")
    args = parser.parse_args()
    try:
        if args.check:
            print("%s: %d apps, all good" % (args.check, check_list(args.check, args.fetch, args.official, args.official)))
            return
        if not args.app:
            parser.error("an app or --check is needed")
        data = open(args.app, "rb").read()
        app_id, version = check_app(data)
        entry = {"id": app_id, "name": args.name or app_id, "version": version, "about": args.about, "licence": args.licence,
                 "source": args.source, "download": args.download, "size": len(data), "sha256": hashlib.sha256(data).hexdigest()}
        if args.folder or args.extensions:
            entry.update(folder=args.folder, extensions=args.extensions)
        check_entry(entry)
        print(json.dumps({"format": 1, "kit": KIT, "apps": [entry]} if args.list else entry, indent=2, ensure_ascii=False))
    except (ValueError, OSError, Trouble) as e:
        sys.exit("%s: %s" % (args.check or args.app, e))


if __name__ == "__main__":
    main()
