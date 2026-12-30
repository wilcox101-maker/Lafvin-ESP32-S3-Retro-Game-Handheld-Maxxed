#!/usr/bin/env python3
"""Checks the folder of an extra app that someone sent (docs/lafvin/submit-an-app.md). MIT licence.

  check_submission.py extras/my-app             looks at the folder, before it is built
  check_submission.py --built extras/my-app     looks at build/my-app.bin the way the kit does
  check_submission.py --changed                 in a pull request on GitHub: prints the folders of the apps it changes, one a line

It runs nothing from the folder. That all is well here does not mean that an app does no harm: someone still has to read it.
"""
import os
import re
import subprocess
import sys

from make_store_entry import check_app
from store_list import FIELDS, OFFICIAL_VERSION, PATTERNS, SLOT, shown

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../.."))
SHARED = ("kit", "apps-common")
BUILT = (".bin", ".elf", ".a", ".o", ".so", ".exe", ".dll", ".lib", ".obj", ".uf2", ".img", ".zip", ".7z", ".rar", ".gz", ".xz", ".tar")
MAGIC = (b"\x7fELF", b"!<arch>\n", b"MZ", b"PK\3\4", b"7z\xbc\xaf", b"\x1f\x8b", b"\xfd7zXZ")


def git(*args):
    return subprocess.run(["git", "-c", "safe.directory=*", "-C", ROOT, *args], check=True, capture_output=True).stdout.decode("utf-8", "replace")


def version_of(folder):
    with open(os.path.join(folder, "version.txt"), "rb") as f:
        return f.read(100).decode("ascii", "replace").strip()


def check_folder(folder):
    """Everything that is wrong, one line each"""
    wrong, name = [], os.path.basename(os.path.abspath(folder))
    if not re.fullmatch(PATTERNS["id"], name) or len(name) > FIELDS["id"][0] or name == "list":
        wrong.append("the folder's name is the app's id: at most %d of a-z, 0-9 and -" % FIELDS["id"][0])
    here = os.listdir(folder)
    if not any(re.match("(LICEN[CS]E|COPYING)", f, re.I) for f in here):
        wrong.append("no licence text: a file LICENCE.txt in the folder")
    if not any(f.lower() == "readme.md" for f in here):
        wrong.append("no README.md that says what the app does and touches, and how it was tried")
    try:
        version = version_of(folder)
        if not re.fullmatch(OFFICIAL_VERSION, version) or len(version) > FIELDS["version"][0]:
            wrong.append("version.txt holds the version alone, such as 1.0: at most %d letters, digits, dots and -, not %s" % (FIELDS["version"][0], shown(version)))
    except OSError:
        wrong.append("no version.txt with the app's version, such as 1.0")
    for at, folders, files in os.walk(folder):
        if at == folder and "build" in folders:
            folders.remove("build")  # one's own, git leaves it out
        for entry in folders + files:
            path = os.path.join(at, entry)
            shorter = shown(os.path.relpath(path, folder))
            if os.path.islink(path):
                wrong.append("a link in place of a file: %s" % shorter)
            elif entry in files:
                with open(path, "rb") as f:
                    start = f.read(8)
                if entry.lower().endswith(BUILT) or start.startswith(MAGIC):
                    wrong.append("a built or packed file, we need its source: %s" % shorter)
    return wrong


def check_built(folder):
    name = os.path.basename(os.path.abspath(folder))
    try:
        with open(os.path.join(folder, "build", name + ".bin"), "rb") as f:
            data = f.read(SLOT + 1)
        app_id, version = check_app(data)
    except (OSError, ValueError) as e:
        return ["build/%s.bin: %s" % (name, shown(str(e)))]
    if (app_id, version) != (name, version_of(folder)):
        return ["the built app calls itself %s %s: project() in CMakeLists.txt has to be the folder's name" % (shown(app_id), shown(version))]
    print("%s %s: %d bytes of %d" % (app_id, version, len(data), SLOT))
    return []


def changed():
    """The apps that a pull request changes. HEAD is GitHub's merge of it, HEAD^1 what it goes into."""
    paths = git("diff", "--name-only", "--no-renames", "-z", "HEAD^1", "HEAD").split("\0")
    known = set(git("ls-tree", "--name-only", "HEAD^1", "extras/").split())
    apps = sorted({p.split("/")[1] for p in paths if p.startswith("extras/") and p.count("/") > 1} - set(SHARED))
    apps = [a for a in apps if os.path.isdir(os.path.join(ROOT, "extras", a))]
    for app in apps:  # they go into a shell script
        if not re.fullmatch(PATTERNS["id"], app):
            sys.exit("extras/%s: at most 15 of a-z, 0-9 and -" % shown(app))
    if any("extras/" + a not in known for a in apps) and any(p.startswith("store/") for p in paths):
        sys.exit("A new app comes without changes to store/: the list and the files in it are ours to write.")
    print("".join("extras/%s\n" % a for a in apps), end="")


def main():
    args = sys.argv[1:]
    if args == ["--changed"]:
        return changed()
    check = check_built if args[:1] == ["--built"] else check_folder
    folders = args[1:] if check is check_built else args
    if not folders or folders[0].startswith("-"):
        sys.exit(__doc__)
    bad = False
    for folder in folders:
        for line in check(folder):
            bad = True
            print("%s: %s" % (shown(folder)[1:-1], line))
    if bad:
        sys.exit("Please see docs/lafvin/submit-an-app.md")
    print("All good so far.")


if __name__ == "__main__":
    main()
