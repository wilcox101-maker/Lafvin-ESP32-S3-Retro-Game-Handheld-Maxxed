#!/usr/bin/env python3
"""Entries for the store list of extra apps (store/apps.json), see docs/lafvin/apps.md. MIT licence.

  make_store_entry.py kit-test.bin --name "Kit test" --about "..." --licence MIT --source URL --download URL
      checks a built app the way the kit does and prints its entry; --list prints a whole list with it
  make_store_entry.py --check store/apps.json [--fetch]
      checks a list; --fetch also downloads every app and checks its size, checksum and contents
"""
import argparse
import hashlib
import json
import re
import sys
import urllib.request

KIT = "lafvin-retro-game"
SLOT = 1920 * 1024
LIST_MAX = 64 * 1024
APPS_MAX = 32
# Field: longest text the kit keeps (launcher/main/extras.h), and whether it may be missing
FIELDS = {"id": (15, False), "name": (31, False), "version": (15, False), "about": (199, True), "licence": (63, False),
          "source": (159, False), "download": (255, False), "sha256": (64, False), "folder": (15, True), "extensions": (31, True)}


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


def check_entry(entry):
    for field, (longest, optional) in FIELDS.items():
        value = entry.get(field, "" if optional else None)
        if not isinstance(value, str) or (not value and not optional):
            raise ValueError("%s is missing" % field)
        if len(value.encode()) > longest:
            raise ValueError("%s is longer than %d bytes" % (field, longest))
        if re.search(r"[\x00-\x1f]", value):
            raise ValueError("%s has a line break or control character" % field)
    if set(entry) - set(FIELDS) - {"size"}:
        raise ValueError("unknown fields: %s" % ", ".join(set(entry) - set(FIELDS) - {"size"}))
    for field, pattern in {"id": "[a-z0-9-]+", "folder": "[a-z0-9-]*", "sha256": "[0-9a-f]{64}",
                           "source": r"https://\S+", "download": r"https://\S+", "extensions": "[a-z0-9 ]*"}.items():
        if not re.fullmatch(pattern, entry.get(field, "")):
            raise ValueError("%s: %r is not allowed" % (field, entry.get(field)))
    if entry["id"] == "list":
        raise ValueError("this id is taken")
    if not isinstance(entry.get("size"), int) or not 0 < entry["size"] <= SLOT:
        raise ValueError("size is missing or too large")
    if bool(entry.get("folder")) != bool(entry.get("extensions")):
        raise ValueError("folder and extensions go together")


def check_list(path, fetch):
    raw = open(path, "rb").read()
    data = json.loads(raw)
    if len(raw) > LIST_MAX or data.get("format") != 1 or data.get("kit") != KIT or not isinstance(data.get("apps"), list):
        raise ValueError("not a list for this kit, or too long")
    if len(data["apps"]) > APPS_MAX:
        raise ValueError("more than %d apps" % APPS_MAX)
    seen = set()
    for entry in data["apps"]:
        try:
            check_entry(entry)
            if entry["id"] in seen:
                raise ValueError("listed twice")
            seen.add(entry["id"])
            if fetch:
                app = urllib.request.urlopen(entry["download"], timeout=60).read(SLOT + 1)
                if len(app) != entry["size"] or hashlib.sha256(app).hexdigest() != entry["sha256"]:
                    raise ValueError("the download is not the file in the entry")
                if check_app(app)[0] != entry["id"]:
                    raise ValueError("the download holds a different app")
        except ValueError as e:
            raise ValueError("%s: %s" % (entry.get("id", "?"), e))
    return len(data["apps"])


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("app", nargs="?")
    parser.add_argument("--check", metavar="LIST")
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--list", action="store_true")
    for name in ("name", "about", "licence", "source", "download", "folder", "extensions"):
        parser.add_argument("--" + name, default="")
    args = parser.parse_args()
    try:
        if args.check:
            print("%s: %d apps, all good" % (args.check, check_list(args.check, args.fetch)))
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
    except (ValueError, OSError) as e:
        sys.exit("%s: %s" % (args.check or args.app, e))


if __name__ == "__main__":
    main()
