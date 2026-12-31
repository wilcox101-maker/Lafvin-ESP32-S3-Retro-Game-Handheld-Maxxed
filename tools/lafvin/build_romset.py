#!/usr/bin/env python3
"""Build a card-ready ROM set for the LAFVIN Retro-Go build from a larger ROM collection.

Reads the collection, never changes it. Every game is checked against what the emulators in this
firmware can run; the rules and the source file each one comes from are in RULES below. Zip files
are unpacked, because the firmware only looks at the first entry of a zip. Box pictures found next to
a game are shrunk and stored where the launcher looks for covers (romart/<system>/<game>.png).

    python build_romset.py --src <collection>/Roms --dst <output folder> [--covers] [--dry-run]

Python 3.8+, standard library only. --covers needs Pillow and is skipped with a note without it.
You must own the games you copy. No game files are part of this repository.
"""
import argparse, csv, os, shutil, sys, zipfile, zlib

import nib2disk  # next to this file

# Collection folder name (any letter case) -> (Retro-Go folder, file endings the launcher lists)
# From launcher/main/applications.c, applications_init(). GBA needs the image with the gbsp partition
# (docs/lafvin/gba.md). Famicom Disk System is left out: it needs a BIOS file.
SYSTEMS = {
    "fc": ("nes", ("nes",)), "nes": ("nes", ("nes",)),
    "sfc": ("snes", ("smc", "sfc")), "snes": ("snes", ("smc", "sfc")),
    "gb": ("gb", ("gb",)), "gbc": ("gbc", ("gbc", "gb")),
    "gba": ("gba", ("gba",)),
    "gw": ("gw", ("gw",)),
    "sms": ("sms", ("sms", "sg")), "gg": ("gg", ("gg",)),
    "md": ("md", ("md", "gen", "bin")),
    "coleco": ("col", ("col", "rom")), "col": ("col", ("col", "rom")),
    "pce": ("pce", ("pce",)),
    "lynx": ("lnx", ("lnx",)), "lnx": ("lnx", ("lnx",)),
    "msx": ("msx", ("rom", "mx1", "mx2", "dsk")),
    "commodore - vic-20": ("vic20", ("prg", "d64", "tap", "t64", "a0", "b0", "20", "40", "60", "70")),
    "vic20": ("vic20", ("prg", "d64", "tap", "t64", "a0", "b0", "20", "40", "60", "70")),
    "zxspectrum": ("zx", ("z80", "sna", "tap", "tzx")), "zx": ("zx", ("z80", "sna", "tap", "tzx")),
    "doom": ("doom", ("wad",)),
    "commodore - 64": ("c64", ("d64", "prg", "t64", "tap", "crt", "g64", "x64", "nib")),
    "c64": ("c64", ("d64", "prg", "t64", "tap", "crt", "g64", "x64", "nib")),
}

RULES = """\
nes   iNES header; mapper must be one of retro-core/components/nofrendo/mappers/map*.c
gb    cartridge type byte 0x147 must be one handled in retro-core/components/gnuboy/hw.c
      (none, MBC1, MBC2, MBC3, MBC5, HuC1, HuC3) and the size byte 0x148 valid (gnuboy.c)
snes  no Super FX, OBC1 or ST01x chip: retro-core/components/free-snes has DSP-1, Cx4, SA-1, S-DD1
      and SPC7110 (the last never tried). DSP-2, 3 and 4 are missing too, but their header looks like
      DSP-1's, so those few games are copied. Speed on this board is not measured.
md    at most 4 MB. gwenesis allows 8 MB (gwenesis_bus.h MAX_ROM_SIZE) but the board has 8 MB of
      PSRAM in all, so larger games are left out until one is proven on the bench.
gba   byte 0xB2 of the header must be 0x96 (GBATEK, "GBA Cartridge Header") and the size at most
      32 MB. Zipped games are unpacked: gbsp reads plain .gba files. Games over about 3 MB do not
      fit the memory cache whole and read from the card as they play (docs/lafvin/gba.md).
c64   needs your own ROM files in retro-go/bios/c64 (docs/lafvin/c64.md); not copied by this tool.
      Cartridges (.crt): only the kinds in prboom-go/components/frodo-lite/Cartridge.cpp.
      .nib disks are turned into .d64 or .g64 (nib2disk.py)
msx   needs MSX.ROM, MSX2.ROM, MSX2EXT.ROM in retro-go/bios/msx (fmsx/main/main.c); copied if found
zx    needs 48.rom, and 128.rom for 128K games, in retro-go/bios/zx (docs/lafvin/zx.md); not copied by this tool
vic20 needs basic.rom, kernal.rom, chars.rom in retro-go/bios/vic20 (docs/lafvin/vic20.md); not copied by this tool
col   needs coleco.rom (8192 bytes) in retro-go/bios (retro-core/main/main_sms.c); copied if found
other size above zero and below 4 MB
"""

NES_MAPPERS = {0, 1, 2, 3, 4, 5, 7, 9, 10, 11, 15, 16, 18, 19, 20, 21, 22, 23, 24, 30, 31, 32, 33, 34, 40, 41, 42,
               46, 50, 64, 65, 66, 70, 71, 73, 74, 75, 76, 78, 79, 85, 87, 93, 94, 119, 160, 162, 176, 185, 191,
               192, 193, 194, 195, 206, 228, 229, 231}
GB_TYPES = {0, 8, 9, 1, 2, 3, 5, 6, 15, 16, 17, 18, 19, 25, 26, 27, 28, 29, 30, 254, 255}
MSX_BIOS = ("MSX.ROM", "MSX2.ROM", "MSX2EXT.ROM")
COLECO_BIOS = ("coleco.rom", "colecovision.rom", "coleco_bios.bin")
MAX_OTHER = 4 * 1024 * 1024


def check_nes(data):
    if data[:4] != b"NES\x1a":
        return "no iNES header"
    mapper = data[6] >> 4
    nes2 = (data[7] & 0x0C) == 0x08
    if nes2:
        mapper |= (data[7] & 0xF0) | ((data[8] & 0x0F) << 8)
    elif not any(data[12:16]):  # old dumps keep text in bytes 7-15; then only the low half is real
        mapper |= data[7] & 0xF0
    return None if mapper in NES_MAPPERS else "mapper %d is not in this emulator" % mapper


def check_gb(data):
    if len(data) < 0x150:
        return "too short"
    kind, size = data[0x147], data[0x148]
    if kind not in GB_TYPES:
        return "cartridge type 0x%02X is not in this emulator" % kind
    if not (size < 9 or 0x51 < size < 0x55):
        return "bad size byte 0x%02X" % size
    return None


def check_snes(data):
    if len(data) % 1024 == 512:
        data = data[512:]  # copier header
    best = None
    for base in (0x7FC0, 0xFFC0, 0x40FFC0):
        if len(data) < base + 0x40:
            continue
        h = data[base:base + 0x40]
        check, comp = h[0x1E] | (h[0x1F] << 8), h[0x1C] | (h[0x1D] << 8)
        score = (2 if (check ^ comp) == 0xFFFF else 0) + (1 if all(32 <= c < 127 for c in h[:21]) else 0)
        if best is None or score > best[0]:
            best = (score, h)
    if best is None:
        return "too short"
    chip = best[1][0x16]
    high, low = chip >> 4, chip & 0x0F
    if low >= 3 and high == 1:
        return "Super FX chip"
    if low >= 3 and high == 2:
        return "OBC1 chip"
    if chip == 0xF6:
        return "ST01x chip"
    if high == 0xE:
        return "add-on hardware (0x%02X)" % chip
    return None


def check_md(data):
    if len(data) > 4 * 1024 * 1024:
        return "over 4 MB, memory not proven on this board"
    if len(data) > 0x2280 and data[8:10] == b"\xaa\xbb" and data[0x100:0x104] not in (b"SEGA", b" SEG"):
        return "interleaved (SMD) dump"
    return None


def check_gba(data):
    if len(data) > 32 * 1024 * 1024:
        return "over 32 MB"
    if len(data) < 0xC0 or data[0xB2] != 0x96:
        return "not a GBA cartridge header"
    return None


def check_other(data):
    if not data:
        return "empty file"
    if len(data) > MAX_OTHER:
        return "over 4 MB"
    return None


def check_c64(data):
    if not data:
        return "empty file"
    if data[:16] != b"C64 CARTRIDGE   ":
        return check_other(data)
    kind, exrom = data[0x16] << 8 | data[0x17], data[0x18]
    if kind not in (0, 4, 5, 7, 8, 15, 17, 18, 19, 21):
        return "cartridge type %d is not in this emulator" % kind
    if kind == 0 and exrom and data[0x19]:
        return "cartridge switches no ROM in"
    return None


CHECKS = {"c64": check_c64, "nes": check_nes, "gb": check_gb, "gbc": check_gb, "snes": check_snes, "md": check_md, "gba": check_gba}


def read_game(path, endings):
    """Returns (file name to store, bytes) or (None, reason)."""
    ext = path.rsplit(".", 1)[-1].lower() if "." in path else ""
    if ext in endings:
        with open(path, "rb") as f:
            return os.path.basename(path), f.read()
    if ext == "zip":
        try:
            with zipfile.ZipFile(path) as z:
                for info in z.infolist():
                    inner = info.filename.rsplit(".", 1)[-1].lower()
                    if inner in endings and not info.is_dir():
                        if info.file_size > 32 * 1024 * 1024:
                            return None, "over 32 MB inside the zip"
                        name = os.path.splitext(os.path.basename(path))[0] + "." + inner
                        return name, z.read(info)
        except (zipfile.BadZipFile, zlib.error, OSError, NotImplementedError) as e:
            return None, "zip cannot be read (%s)" % type(e).__name__
        return None, "no game file inside the zip"
    return None, None  # not a game file (picture, text, save): ignored without a report line


def read_games(path, system, endings):
    """read_game() for every game file to store: C64 zips hold the sides and parts of one game."""
    if system == "c64" and path.lower().endswith(".zip"):
        try:
            with zipfile.ZipFile(path) as z:
                inner = [i for i in z.infolist() if not i.is_dir() and i.filename.rsplit(".", 1)[-1].lower() in endings]
                if len(inner) > 1:
                    zip_name = os.path.splitext(os.path.basename(path))[0]
                    out = []
                    for i in inner:
                        name = os.path.basename(i.filename)
                        # Keep the parts next to each other in the list, under the game's name
                        name = name if name.lower().startswith(zip_name.lower()) else zip_name + " - " + name
                        out.append((name, z.read(i)) if i.file_size <= 32 * 1024 * 1024 else (None, "over 32 MB inside the zip"))
                    return out
        except (zipfile.BadZipFile, zlib.error, OSError, NotImplementedError):
            pass  # read_game() words the reason
    return [read_game(path, endings)]


def from_nib(stored, data):
    """A .nib disk becomes the .d64 or .g64 the C64 tab reads; everything else stays as it is."""
    if stored is None or not stored.lower().endswith(".nib"):
        return stored, data
    kind, result = nib2disk.convert(data)
    return (stored[:-3] + kind, result) if kind else (None, ".nib disk: " + result)


def find_cover(folder, stem):
    for sub in ("", "Imgs", "imgs", "images", "covers"):
        for ext in (".png", ".PNG", ".jpg", ".JPG"):
            p = os.path.join(folder, sub, stem + ext)
            if os.path.isfile(p):
                return p
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--src", required=True)
    ap.add_argument("--dst", required=True)
    ap.add_argument("--covers", action="store_true")
    ap.add_argument("--dry-run", action="store_true", help="check and report only, copy nothing")
    ap.add_argument("--only", metavar="FOLDER", help="look in this one folder of the collection only")
    args = ap.parse_args()

    if os.path.abspath(args.dst).lower().startswith(os.path.abspath(args.src).lower() + os.sep):
        sys.exit("The output folder must not be inside the collection.")
    Image = None
    if args.covers:
        try:
            from PIL import Image
        except ImportError:
            print("Pillow is not installed: covers are skipped.")

    rows, totals = [], {}
    for entry in sorted(os.listdir(args.src)):
        folder = os.path.join(args.src, entry)
        if not os.path.isdir(folder) or entry.lower() not in SYSTEMS or (args.only and entry.lower() != args.only.lower()):
            continue
        system, endings = SYSTEMS[entry.lower()]
        t = totals.setdefault(system, {"ok": 0, "no": 0, "bytes": 0, "covers": 0})
        seen = set()
        for root, _dirs, files in os.walk(folder):
            for name in sorted(files):
                path = os.path.join(root, name)
                for stored, data in (from_nib(*g) for g in read_games(path, system, endings)):
                    if stored is None:
                        if data:
                            rows.append((system, name, "left out", data))
                            t["no"] += 1
                        continue
                    reason = CHECKS.get(system, check_other)(data)
                    if reason is None and stored.lower() in seen:
                        reason = "same file name twice"
                    if reason:
                        rows.append((system, name, "left out", reason))
                        t["no"] += 1
                        continue
                    seen.add(stored.lower())
                    t["ok"] += 1
                    t["bytes"] += len(data)
                    rows.append((system, name, "copied" if not args.dry_run else "would copy", ""))
                    if args.dry_run:
                        continue
                    out_dir = os.path.join(args.dst, "roms", system)
                    os.makedirs(out_dir, exist_ok=True)
                    with open(os.path.join(out_dir, stored), "wb") as f:
                        f.write(data)
                    cover = find_cover(root, os.path.splitext(name)[0]) if Image else None
                    if cover:
                        try:
                            art_dir = os.path.join(args.dst, "romart", system)
                            os.makedirs(art_dir, exist_ok=True)
                            with Image.open(cover) as img:
                                img = img.convert("RGB")
                                img.thumbnail((160, 168))  # the launcher's picture box
                                img.save(os.path.join(art_dir, os.path.splitext(stored)[0] + ".png"), optimize=True)
                            t["covers"] += 1
                        except Exception as e:  # a broken picture must not stop the run
                            rows.append((system, name, "cover skipped", type(e).__name__))

    # MSX BIOS files, wherever the collection keeps them
    bios_found = []
    if "msx" in totals and not args.dry_run:
        wanted = {b.lower(): b for b in MSX_BIOS}
        for root, _dirs, files in os.walk(os.path.dirname(os.path.abspath(args.src))):
            if os.path.abspath(root).lower().startswith(os.path.abspath(args.dst).lower()):
                continue
            for name in files:
                if name.lower() in wanted and wanted[name.lower()] not in bios_found:
                    out_dir = os.path.join(args.dst, "retro-go", "bios", "msx")
                    os.makedirs(out_dir, exist_ok=True)
                    shutil.copyfile(os.path.join(root, name), os.path.join(out_dir, wanted[name.lower()]))
                    bios_found.append(wanted[name.lower()])

    # The ColecoVision BIOS, the same way
    coleco_found = ""
    if "col" in totals and not args.dry_run:
        for root, _dirs, files in os.walk(os.path.dirname(os.path.abspath(args.src))):
            if os.path.abspath(root).lower().startswith(os.path.abspath(args.dst).lower()):
                continue
            for name in files:
                path = os.path.join(root, name)
                if not coleco_found and name.lower() in COLECO_BIOS and os.path.getsize(path) == 8192:
                    out_dir = os.path.join(args.dst, "retro-go", "bios")
                    os.makedirs(out_dir, exist_ok=True)
                    shutil.copyfile(path, os.path.join(out_dir, "coleco.rom"))
                    coleco_found = name

    os.makedirs(args.dst, exist_ok=True)
    with open(os.path.join(args.dst, "romset-report.csv"), "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(("system", "file", "result", "reason"))
        w.writerows(rows)
    lines = ["ROM set for the LAFVIN Retro-Go build", "", "system  copied  left out  size MB  covers"]
    for system in sorted(totals):
        t = totals[system]
        lines.append("%-6s %7d %9d %8.1f %7d" % (system, t["ok"], t["no"], t["bytes"] / 1048576, t["covers"]))
    lines.append("total  %7d %9d %8.1f" % (sum(t["ok"] for t in totals.values()), sum(t["no"] for t in totals.values()),
                                          sum(t["bytes"] for t in totals.values()) / 1048576))
    reasons = {}
    for system, _n, result, reason in rows:
        if result == "left out":
            reasons[(system, reason)] = reasons.get((system, reason), 0) + 1
    lines += ["", "Why games were left out:"]
    lines += ["%-6s %5d  %s" % (s, n, r) for (s, r), n in sorted(reasons.items(), key=lambda kv: (kv[0][0], -kv[1]))]
    if "msx" in totals:
        missing = [b for b in MSX_BIOS if b not in bios_found]
        lines += ["", "MSX BIOS files copied: %s" % (", ".join(bios_found) or "none"),
                  "MSX BIOS files still needed in retro-go/bios/msx: %s" % (", ".join(missing) or "none")]
    if "col" in totals:
        lines += ["", "ColecoVision BIOS: " + ("copied (%s)" % coleco_found if coleco_found else
                  "NOT FOUND, no ColecoVision game starts without coleco.rom in retro-go/bios")]
    lines += ["", "Rules used:", RULES, "Copy the folders in here onto the root of the card. Every line is in romset-report.csv."]
    text = "\n".join(lines)
    with open(os.path.join(args.dst, "romset-report.txt"), "w", encoding="utf-8") as f:
        f.write(text + "\n")
    print(text)


if __name__ == "__main__":
    main()
