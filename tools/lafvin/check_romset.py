#!/usr/bin/env python3
"""Check a card's game files against the No-Intro lists: finds cut-short, altered and unlisted copies.

    python check_romset.py <card "roms" folder> <folder with the .dat lists> [report.txt] [--source <folder>]...

Lists: the "metadat/no-intro" .dat files of the libretro-database project, under their own names
(for example "Nintendo - Game Boy Advance.dat"). A system whose list is missing is skipped and named.
--source: other folders of games (searched with sub-folders); for each cut-short game the report says
whether a copy that matches the list is in one of them.
Standard library only, runs on Windows, reads the games and changes nothing.

Four groups per system: "ok" (same checksum as a listed game, with or without a copier header),
"CUT SHORT" (the file itself shows it is incomplete: a GBA game code or a Mega Drive header that
asks for more than the file holds), "smaller" (smaller than every listed version, matched by title
only or complete by its own header: check by hand) and "differs" (not in the list: hacks,
translations, homebrew, or a copy that is the right size and wrong inside).
The Mega Drive test uses the ROM end address at 0x1A4 of the Sega cartridge header.
Why it exists: a 4 MB copy of an 8 MB GBA game played until it asked for the missing half, then hung
with looping sound (docs/lafvin/gba.md).
"""
import os, re, sys, zipfile, zlib

# card folder: (lists, file endings, header test). A header test returns the number of bytes to skip.
def _nes(d): return 16 if d[:4] == b"NES\x1a" else 0
def _snes(d): return 512 if len(d) % 1024 == 512 else 0
def _lynx(d): return 64 if d[:4] == b"LYNX" else 0
def _none(d): return 0

SYSTEMS = {
    "nes": (("Nintendo - Nintendo Entertainment System",), ("nes",), _nes),
    "snes": (("Nintendo - Super Nintendo Entertainment System",), ("smc", "sfc"), _snes),
    "gb": (("Nintendo - Game Boy",), ("gb",), _none),
    "gbc": (("Nintendo - Game Boy Color", "Nintendo - Game Boy"), ("gbc", "gb"), _none),
    "gba": (("Nintendo - Game Boy Advance",), ("gba",), _none),
    "sms": (("Sega - Master System - Mark III", "Sega - SG-1000"), ("sms", "sg"), _snes),
    "gg": (("Sega - Game Gear",), ("gg",), _none),
    "md": (("Sega - Mega Drive - Genesis",), ("md", "gen", "bin"), _none),
    "col": (("Coleco - ColecoVision",), ("col", "rom"), _none),
    "pce": (("NEC - PC Engine - TurboGrafx 16",), ("pce",), _snes),
    "lnx": (("Atari - Lynx",), ("lnx",), _lynx),
    "msx": (("Microsoft - MSX", "Microsoft - MSX2"), ("rom", "mx1", "mx2"), _none),
}
ROM = re.compile(r'rom \( name "(.*)" size (\d+) crc ([0-9A-Fa-f]{8})(?:.*?serial "(.*?)")?')


def title(name):
    """'Game Name, The (Europe) (Rev 1).gba' -> 'game name, the': what two versions of a game share."""
    stem = name.rsplit(".", 1)[0] if "." in name[-5:] else name
    return re.sub(r"\s+", " ", re.split(r" [(\[]", stem, maxsplit=1)[0]).strip().lower()


class Lists:
    def __init__(self, folder, names):
        self.crc, self.title, self.serial, self.missing = {}, {}, {}, []
        for n in names:
            p = os.path.join(folder, n + ".dat")
            if not os.path.isfile(p):
                self.missing.append(n + ".dat")
                continue
            with open(p, encoding="utf-8", errors="replace") as f:
                for line in f:
                    m = ROM.search(line)
                    if not m:
                        continue
                    name, size, crc, serial = m.group(1), int(m.group(2)), m.group(3).upper(), m.group(4)
                    self.crc[crc] = name
                    self.title.setdefault(title(name), []).append((name, size, crc))
                    if serial:
                        self.serial.setdefault(serial, []).append((name, size, crc))


def crc_of(data):
    return "%08X" % (zlib.crc32(data) & 0xFFFFFFFF)


def read_games(folder, endings):
    """Yields (path shown, file name, bytes) for each game file, looking inside zips."""
    for root, _, files in os.walk(folder):
        for fn in sorted(files):
            p, ext = os.path.join(root, fn), fn.rsplit(".", 1)[-1].lower()
            try:
                if ext in endings:
                    with open(p, "rb") as f:
                        yield p, fn, f.read()
                elif ext == "zip":
                    with zipfile.ZipFile(p) as z:
                        for n in z.namelist():
                            if n.rsplit(".", 1)[-1].lower() in endings:
                                yield p, os.path.basename(n), z.read(n)
            except (OSError, zipfile.BadZipFile, zlib.error) as e:
                yield p, fn, None


def judge(fn, data, lists, header, system):
    """Returns (group, text, listed versions of this game)."""
    if data is None:
        return "differs", "could not be read", []
    skip = header(data)
    body = data[skip:] if skip else data
    for d in (data, body):
        name = lists.crc.get(crc_of(d))
        if name:
            return "ok", name, []
    known = []
    if system == "gba" and len(data) >= 0xC0:   # the game code in the cartridge header names the game
        known = lists.serial.get(data[0xAC:0xB0].decode("ascii", "replace"), [])
    if not known:
        known = lists.title.get(title(fn), [])
    if not known:
        return "differs", "not in the list (hack, translation, homebrew or renamed)", []
    sizes = sorted({s for _, s, _ in known})
    if len(body) < min(sizes) and len(data) < min(sizes):
        # Lists record the whole chip; older dumps of some games stop where the game's data ends.
        # Such a file, filled up to the listed size, has the listed checksum: that proves it complete.
        for name, size, crc in known:
            for fill in (b"\xff", b"\x00"):
                if crc_of(body + fill * (size - len(body))) == crc:
                    return "ok", "%s (the list fills it up to %d bytes)" % (name, size), []
        text = "%d bytes, the list has %s" % (len(data), " or ".join(map(str, sizes)))
        if system == "gba" and lists.serial.get(data[0xAC:0xB0].decode("ascii", "replace")):
            return "CUT SHORT", text, known       # matched by the game code inside the file
        if system == "md" and len(data) >= 0x1A8 and data[0x100:0x104] == b"SEGA":
            end = int.from_bytes(data[0x1A4:0x1A8], "big") + 1   # ROM end address in the Sega header
            if len(data) < end:
                return "CUT SHORT", text + "; its own header says %d" % end, known
            return "smaller", text + "; holds all its header declares (%d), filling differs" % end, known
        return "smaller", text + "; matched by title only", known
    return "differs", "listed game, different content (%d bytes; another version, patched, or a bad copy)" % len(data), known


def main():
    args, sources = [], []
    it = iter(sys.argv[1:])
    for a in it:
        if a == "--source":
            sources.append(next(it))
        else:
            args.append(a)
    if len(args) < 2:
        sys.exit(__doc__)
    roms, dats = args[0], args[1]
    out, total, short_all = [], {"ok": 0, "CUT SHORT": 0, "smaller": 0, "differs": 0}, []
    for entry in sorted(os.listdir(roms)):
        folder = os.path.join(roms, entry)
        if not os.path.isdir(folder):
            continue
        if entry.lower() not in SYSTEMS:
            out.append("== %s: not checked (no list for this kind of game)" % entry)
            continue
        names, endings, header = SYSTEMS[entry.lower()]
        lists = Lists(dats, names)
        if not lists.crc:
            out.append("== %s: SKIPPED, list missing: %s" % (entry, ", ".join(lists.missing)))
            continue
        count, rows = {"ok": 0, "CUT SHORT": 0, "smaller": 0, "differs": 0}, []
        for path, fn, data in read_games(folder, endings):
            group, text, known = judge(fn, data, lists, header, entry.lower())
            count[group] += 1
            total[group] += 1
            if group != "ok":
                rows.append("  %-9s %s: %s" % (group, os.path.relpath(path, roms), text))
            if group in ("CUT SHORT", "smaller"):
                short_all.append((os.path.relpath(path, roms), fn, known, endings, header))
        out.append("== %s: %d ok, %d cut short, %d smaller than the list, %d differ" % (
            entry, count["ok"], count["CUT SHORT"], count["smaller"], count["differs"]))
        out.extend(sorted(rows))
    out.append("TOTAL: %d ok, %d cut short, %d smaller than the list (check), %d differ or are not listed" % (
        total["ok"], total["CUT SHORT"], total["smaller"], total["differs"]))
    if sources and short_all:
        out.append("== copies that match the list, for the cut-short and smaller games, in: " + ", ".join(sources))
        for shown, fn, known, endings, header in short_all:
            want, keys, found = {c for _, _, c in known}, {title(n) for n, _, _ in known} | {title(fn)}, []
            for src in sources:
                for root, _, files in os.walk(src):
                    if not any(title(f) in keys for f in files):
                        continue
                    for path, name, data in read_games(root, endings):
                        if os.path.dirname(path) != root or data is None or title(os.path.basename(path)) not in keys:
                            continue
                        skip = header(data)
                        if crc_of(data) in want or crc_of(data[skip:]) in want:
                            found.append(path)
            out.append("  %s: %s" % (shown, "; ".join(found) if found else "none found"))
    text = "\n".join(out)
    print(text)
    if len(args) > 2:
        with open(args[2], "w", encoding="utf-8") as f:
            f.write(text + "\n")


if __name__ == "__main__":
    main()
