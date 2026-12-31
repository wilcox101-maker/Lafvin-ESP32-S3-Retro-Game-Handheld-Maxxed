#!/usr/bin/env python3
"""Find a cover picture for every game on the card that has none, for the launcher's cover box.

    python get_covers.py --card E:\\ --out D:\\covers --local C:\\RetroBat\\roms

Reads the games in <card>/roms/<system> and writes <out>/romart/<system>/<game>.png, the name the
launcher looks for first (launcher/main/gui.c, gui_load_preview, "based on filename"). The card is
only read: copy the finished romart folder onto it afterwards.

Where the pictures come from (the better match wins; for an equal match the PC's own copy is used):
  - --local: an EmulationStation / RetroBat / Batocera "roms" folder that has been scraped already
    (gamelist.xml, <thumbnail> = box front).
  - The libretro thumbnail server (thumbnails.libretro.com, "Named_Boxarts"), which needs no account.
    --offline leaves it out.

How a game is matched: by the CRC32 of the game file in the No-Intro lists that libretro publishes,
else by the exact file name, else by the title without the parts in brackets, where the region has to
be compatible. There is no "looks similar" guess: a game without a match is listed in
covers-report.csv, and can be named by hand in a --names file (lines of  system,game file,picture;
picture = a file on the PC or a title on the libretro server).

Python 3.8+ and Pillow (pip install pillow). Pictures belong to their owners: they are for the card,
not for this repository.
"""
import argparse, csv, html, io, os, re, sys, threading, time, unicodedata, urllib.error, urllib.parse, urllib.request
import xml.etree.ElementTree as ET
import zipfile, zlib
from concurrent.futures import ThreadPoolExecutor

SERVER = "https://thumbnails.libretro.com/"
GITHUB = "https://raw.githubusercontent.com/libretro-thumbnails/"
NO_INTRO = "https://raw.githubusercontent.com/libretro/libretro-database/master/metadat/no-intro/"
BOX = (160, 168)  # docs/RETRO-GO-README.md, "Game covers": 160x168, 8 bit
BAD = '&*/:`<>?\\|"'  # characters the server's file names have as "_" (docs.libretro.com, thumbnails)

# folder on the card -> (file endings the launcher lists, local folder names, libretro system names, header bytes)
# Endings and header sizes: launcher/main/applications.c, applications_init()
SYSTEMS = {
    "nes": ("nes fc fds nsf zip", "nes", ["Nintendo - Nintendo Entertainment System"], 16),
    "snes": ("smc sfc zip", "snes", ["Nintendo - Super Nintendo Entertainment System"], 0),
    "gb": ("gb gbc zip", "gb gbc", ["Nintendo - Game Boy", "Nintendo - Game Boy Color"], 0),
    "gbc": ("gbc gb zip", "gbc gb", ["Nintendo - Game Boy Color", "Nintendo - Game Boy"], 0),
    "gba": ("gba zip", "gba", ["Nintendo - Game Boy Advance"], 0),
    "gw": ("gw", "gameandwatch", ["Handheld Electronic Game"], 0),
    "sms": ("sms sg zip", "mastersystem", ["Sega - Master System - Mark III"], 0),
    "gg": ("gg zip", "gamegear", ["Sega - Game Gear"], 0),
    "md": ("md gen bin zip", "megadrive genesis", ["Sega - Mega Drive - Genesis"], 0),
    "col": ("col rom zip", "colecovision", ["Coleco - ColecoVision"], 0),
    "pce": ("pce zip", "pcengine", ["NEC - PC Engine - TurboGrafx 16"], 0),
    "lnx": ("lnx zip", "lynx", ["Atari - Lynx"], 64),
    "doom": ("wad zip", "doom", ["DOOM"], 0),
    "msx": ("rom mx1 mx2 dsk", "msx msx1 msx2", ["Microsoft - MSX", "Microsoft - MSX2"], 0),
    "vic20": ("prg d64 tap t64 a0 b0 20 40 60 70", "vic20", ["Commodore - VIC-20"], 0),
    "zx": ("z80 sna tap tzx", "zxspectrum zx", ["Sinclair - ZX Spectrum"], 0),
    "arc": ("zip", "mame fbneo arcade", ["MAME", "FBNeo - Arcade Games"], 0),
    "c64": ("d64 prg t64 tap crt g64 x64", "c64", ["Commodore - 64"], 0),
    "quake": ("pak", "quake", ["Quake"], 0),
    "tyrian": ("hdt", "dos", ["DOS"], 0),
    "pin": ("dat", "pinball", [], 0),  # no library has these two tabs: use --names
    "upb": ("exe", "pinball", [], 0),
}
# Games whose file has a fixed name -> the title of the picture
FIXED = {("quake", "quake"): "Quake (v1.06)", ("tyrian", "tyrian"): "Tyrian"}
# Files in the pin folder that are tables; the others hold fonts and the like (applications.c, scan_folder_cb)
TABLES = {"pinball.dat", "cadet.dat", "dragon.dat", "pirates.dat"}
# Arcade sets are named by short codes; these are the titles of the ones this firmware plays
ARCADE = {
    "puckman": "Puck Man", "pacman": "Pac-Man (Midway)", "mspacman": "Ms. Pac-Man", "mspacmab": "Ms. Pac-Man",
    "pacplus": "Pac-Man Plus", "crush": "Crush Roller", "eyes": "Eyes", "mrtnt": "Mr. TNT", "lizwiz": "Lizard Wizard",
    "ponpoko": "Ponpoko", "dremshpr": "Dream Shopper", "vanvan": "Van-Van Car", "galaga": "Galaga", "galaxian": "Galaxian",
    "mooncrst": "Moon Cresta", "jumpbug": "Jump Bug",
    "galagao": "Galaga", "galagamw": "Galaga", "digdug": "Dig Dug", "digdug1": "Dig Dug", "digdugat": "Dig Dug",
    "1942": "1942", "1942a": "1942", "1942b": "1942", "frogger": "Frogger", "froggers1": "Frogger",
    "froggers2": "Frogger", "dkong": "Donkey Kong", "dkongo": "Donkey Kong", "dkongj": "Donkey Kong",
    "dkongjr": "Donkey Kong Junior", "xevious": "Xevious", "rallyx": "Rally-X", "nrallyx": "New Rally-X",
    "pbaction": "Pinball Action", "bombjack": "Bomb Jack", "bombjack2": "Bomb Jack", "timeplt": "Time Pilot", "timepltc": "Time Pilot",
    "timeplta": "Time Pilot", "pooyan": "Pooyan", "pooyans": "Pooyan", "pootan": "Pooyan", "mrdo": "Mr. Do!",
    "mrdot": "Mr. Do!", "ladybug": "Lady Bug", "pengo": "Pengo", "pengoj": "Pengo", "invaders": "Space Invaders", "phoenix": "Phoenix", "jungler": "Jungler", "locomotn": "Loco-Motion",
    "tactcian": "Tactician", "commsega": "Commando (Sega)", "higemaru": "Pirate Ship Higemaru", "vulgus": "Vulgus", "ckong": "Crazy Kong", "armorcar": "Armored Car", "rescue": "Rescue", "minefld": "Minefield", "superbon": "Agent Super Bond", "moonwar": "Moon War", "jrpacman": "Jr. Pac-Man", "jrpacmanf": "Jr. Pac-Man", "exedexes": "Exed Exes", "savgbees": "Savage Bees", "scramble": "Scramble", "theend": "The End", "scobra": "Super Cobra",
    "tazmania": "Tazz-Mania", "losttomb": "Lost Tomb", "anteater": "Anteater", "turtles": "Turtles", "amidar": "Amidar",
}
REGIONS = {"usa": "U", "us": "U", "u": "U", "europe": "E", "e": "E", "uk": "E", "japan": "J", "j": "J", "world": "UEJ",
           "w": "UEJ", "ue": "UE", "ju": "UJ", "jue": "UEJ", "eu": "UE", "australia": "E", "germany": "E", "france": "E",
           "spain": "E", "italy": "E", "korea": "J", "asia": "J"}
UNFINISHED = re.compile(r"\((proto|beta|demo|sample|pirate|hack|unl|aftermarket)\b", re.I)


def title_key(name):
    """'Legend of Zelda, The - A Link (USA) [!]' and 'The Legend of Zelda_ A Link' give the same key."""
    name = unicodedata.normalize("NFKD", name)
    name = "".join(c for c in name if not unicodedata.combining(c)).lower()
    name = re.split(r"[(\[]", name, maxsplit=1)[0].replace("'", "")
    words = re.findall(r"[a-z0-9]+", name)
    return "".join(w for w in words if w not in ("the", "a", "an", "and"))


def regions(name):
    found = set()
    for part in re.findall(r"\(([^)]*)\)", name):
        codes = [REGIONS.get(p.strip().lower()) for p in part.split(",")]
        if codes and all(codes):
            found.update("".join(codes))
    return found


class Art:
    """One picture that could be used. name decides the match, where is a path or a server address."""
    def __init__(self, name, where, local):
        self.name, self.where, self.local = name, where, local


class Index:
    def __init__(self):
        self.exact, self.titles = {}, {}

    def add(self, art, *more_titles):
        self.exact.setdefault(art.name.lower(), []).append(art)
        for key in {title_key(t) for t in (art.name,) + more_titles if t} - {""}:
            self.titles.setdefault(key, []).append(art)

    def find(self, names, title):
        """Every picture that fits, best first, as (art, how it matched).
        names: the exact names, best first. title: the name whose words and region have to fit."""
        found = []
        for how, name in names:
            hits = self.exact.get(name.lower()) or self.exact.get(re.sub("[%s]" % re.escape(BAD), "_", name).lower())
            found += [(art, how) for art in sorted(hits or [], key=lambda a: not a.local)]
        want, close = regions(title), []
        for art in self.titles.get(title_key(title), []) if title_key(title) else []:
            have = regions(art.name)
            if want and have and not want & have:
                continue
            close.append(((not want & have, bool(UNFINISHED.search(art.name)) != bool(UNFINISHED.search(title)),
                           not art.local, len(art.name), art.name), art))
        have = {id(art) for art, _how in found}
        found += [(art, "title") for _rank, art in sorted(close, key=lambda c: c[0]) if id(art) not in have]
        return found


class Web:
    def __init__(self, cache):
        self.cache = cache
        os.makedirs(cache, exist_ok=True)

    def get(self, url, keep=True):
        path = os.path.join(self.cache, "%08x-%s" % (zlib.crc32(url.encode()), re.sub(r"\W+", "_", url)[-60:]))
        if keep and os.path.isfile(path):
            with open(path, "rb") as f:
                return f.read()
        for attempt in range(4):
            try:
                req = urllib.request.Request(url, headers={"User-Agent": "get_covers/1.0"})
                with urllib.request.urlopen(req, timeout=60) as r:
                    data = r.read(40 * 1024 * 1024)
                break
            except urllib.error.HTTPError as e:
                if e.code < 500 and e.code != 429:
                    raise
                if attempt == 3:
                    raise
            except (urllib.error.URLError, OSError):
                if attempt == 3:
                    raise
            time.sleep(2 ** attempt)
        if keep:
            part = "%s.%d.part" % (path, threading.get_ident())
            with open(part, "wb") as f:
                f.write(data)
            try:
                os.replace(part, path)
            except PermissionError:  # Windows: another thread is reading the same picture, so it is there already
                os.remove(part)
        return data


def add_local(index, root, folders):
    count = 0
    for folder in folders:
        base = os.path.join(root, folder)
        path = os.path.join(base, "gamelist.xml")
        if not os.path.isfile(path):
            continue
        for game in ET.parse(path).getroot().iter("game"):
            rom, thumb = game.findtext("path") or "", game.findtext("thumbnail") or ""
            pic = os.path.normpath(os.path.join(base, thumb.replace("\\", "/")))
            if rom and thumb and os.path.isfile(pic):
                stem = os.path.splitext(os.path.basename(rom.replace("\\", "/")))[0]
                index.add(Art(stem, pic, True), game.findtext("name"))
                count += 1
    return count


def add_server(index, web, systems):
    count = 0
    for system in systems:
        url = SERVER + urllib.parse.quote(system) + "/Named_Boxarts/"
        for link in re.findall(r'href="([^"]+\.png)"', web.get(url).decode("utf-8", "replace")):
            link = html.unescape(link)
            index.add(Art(urllib.parse.unquote(link)[:-4], url + link, False))
            count += 1
    return count


def crc_names(web, systems):
    """CRC32 -> No-Intro name, from the lists libretro publishes. Systems without a list give nothing."""
    names = {}
    for system in systems:
        try:
            text = web.get(NO_INTRO + urllib.parse.quote(system) + ".dat").decode("utf-8", "replace")
        except urllib.error.HTTPError:
            continue
        for block in re.split(r"\ngame \(", text)[1:]:
            name = re.search(r'\bname "([^"]+)"', block)
            for crc in re.findall(r"\bcrc ([0-9A-Fa-f]{8})\b", block) if name else []:
                names.setdefault(int(crc, 16), name.group(1))
    return names


def game_crcs(path, header):
    """CRC32 of the whole file and of the file without its header (iNES, Lynx, SNES copier)."""
    try:
        if path.lower().endswith(".zip"):
            with zipfile.ZipFile(path) as z:
                info = next(i for i in z.infolist() if not i.is_dir())
                data = z.read(info) if info.file_size <= 64 * 1024 * 1024 else b""
        else:
            with open(path, "rb") as f:
                data = f.read(64 * 1024 * 1024)
    except (OSError, StopIteration, RuntimeError, NotImplementedError, zipfile.BadZipFile, zlib.error):
        return []
    skip = header or (512 if len(data) % 1024 == 512 else 0)
    return [zlib.crc32(data), zlib.crc32(data[skip:])] if skip else [zlib.crc32(data)]


def save_cover(data, path):
    from PIL import Image
    with Image.open(io.BytesIO(data)) as img:
        img = img.convert("RGBA")
        img.thumbnail(BOX, Image.LANCZOS)
        flat = Image.new("RGB", img.size)
        flat.paste(img, mask=img.getchannel("A"))
        os.makedirs(os.path.dirname(path), exist_ok=True)
        flat.quantize(256, method=Image.MEDIANCUT, dither=Image.FLOYDSTEINBERG).save(path + ".part", "PNG", optimize=True)
        os.replace(path + ".part", path)


def fetch(art, web):
    if art.local:
        with open(art.where, "rb") as f:
            return f.read()
    try:
        data = web.get(art.where)
    except urllib.error.HTTPError as e:
        if e.code != 404:
            raise
        # The server lists links whose picture has another name now. Its source on GitHub keeps the link as text.
        system, name = art.where[len(SERVER):].split("/Named_Boxarts/")
        data = web.get(GITHUB + urllib.parse.quote(urllib.parse.unquote(system).replace(" ", "_"))
                       + "/master/Named_Boxarts/" + name)
    if len(data) < 300 and data.strip().endswith(b".png"):  # a link in the picture library stored as text
        data = web.get(urllib.parse.urljoin(art.where, urllib.parse.quote(data.strip().decode("utf-8"))))
    return data


def list_games(folder, endings, problems):
    games = []
    for root, _dirs, files in os.walk(folder, onerror=lambda e: problems.append("%s: %s" % (e.filename, e.strerror))):
        for name in sorted(files):
            if "." in name and name.rsplit(".", 1)[-1].lower() in endings and not name.startswith("."):
                games.append(os.path.join(root, name))
    return games


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--card", required=True, help="the card, or a folder laid out like it (only read)")
    ap.add_argument("--out", required=True, help="folder for romart/, the report and the download cache")
    ap.add_argument("--local", help="roms folder of a scraped RetroBat / EmulationStation")
    ap.add_argument("--systems", help="only these, for example nes,snes")
    ap.add_argument("--names", help="csv: system,game file,picture file or libretro title")
    ap.add_argument("--offline", action="store_true", help="use --local only, download nothing")
    ap.add_argument("--replace", action="store_true", help="also for games that have a cover already")
    ap.add_argument("--dry-run", action="store_true", help="match and report, save no pictures")
    args = ap.parse_args(argv)
    try:
        import PIL  # noqa: F401
    except ImportError:
        sys.exit("Pillow is needed: python -m pip install pillow")
    wanted = args.systems.split(",") if args.systems else list(SYSTEMS)
    if set(wanted) - set(SYSTEMS):
        sys.exit("Unknown system: %s" % ", ".join(sorted(set(wanted) - set(SYSTEMS))))
    by_hand = {}
    if args.names:
        with open(args.names, newline="", encoding="utf-8-sig") as f:
            by_hand = {(r[0].strip(), r[1].strip().lower()): r[2].strip() for r in csv.reader(f) if len(r) == 3}

    web, problems, rows = Web(os.path.join(args.out, "cache")), [], []
    for system in wanted:
        endings, local, servers, header = SYSTEMS[system]
        folder = os.path.join(args.card, "roms", system)
        if not os.path.isdir(folder):
            continue
        games = list_games(folder, endings.split(), problems)
        if system == "pin":
            games = [g for g in games if os.path.basename(g).lower() in TABLES]
        elif system == "upb":  # a table has its sounds next to it
            games = [g for g in games if os.path.isfile(g[:-4] + ".BNK") or os.path.isfile(g[:-4] + ".bnk")]
        art_in, art_out = (os.path.join(base, "romart", system) for base in (args.card, args.out))
        count = {"games": len(games), "had": 0, "local": 0, "server": 0, "none": 0}
        todo = []
        for path in games:
            stem = os.path.splitext(os.path.basename(path))[0]
            if not args.replace and os.path.isfile(os.path.join(art_in, stem + ".png")):
                count["had"] += 1
            else:
                todo.append((path, stem))
        if todo:
            index, crcs = Index(), {}
            if args.local:
                add_local(index, args.local, local.split())
            if not args.offline:
                try:
                    add_server(index, web, servers)
                    crcs = crc_names(web, servers) if system != "arc" else {}
                except (urllib.error.URLError, OSError) as e:
                    problems.append("%s: picture server: %s" % (system, e))

            def one(job):
                path, stem = job
                hand = by_hand.get((system, os.path.basename(path).lower()))
                known = next((crcs[c] for c in game_crcs(path, header) if c in crcs), None) if crcs else None
                title = ARCADE.get(stem.lower(), stem) if system == "arc" else \
                    FIXED.get((system, stem.lower())) or known or stem.replace("_", " ")
                if hand and os.path.isfile(hand):
                    fits = [(Art(stem, hand, True), "by hand")]
                elif hand:
                    fits = index.find([("by hand", hand)], hand)
                else:
                    fits = index.find([("file name", stem)] + ([("title", title)] if system == "arc" or (system, stem.lower()) in FIXED else []) + ([("checksum", known)] if known else []), title)
                errors = []
                for art, how in fits[:8]:
                    try:
                        if not args.dry_run:
                            save_cover(fetch(art, web), os.path.join(art_out, stem + ".png"))
                        return path, art, how, known, []
                    except Exception as e:  # a missing or broken picture: take the next one that fits
                        errors.append("%s/%s: %s: %s" % (system, stem, art.where, e))
                return path, None, "", known, errors

            with ThreadPoolExecutor(6) as pool:
                for path, art, how, known, errors in pool.map(one, todo):
                    result = ("local" if art.local else "server") if art else "none"
                    count[result] += 1
                    problems += errors
                    rows.append((system, os.path.basename(path), result, how, art.name if art else "", known or ""))
        print("%-5s %5d games: %4d had a cover, %4d from this PC, %4d from the server, %4d without"
              % (system, count["games"], count["had"], count["local"], count["server"], count["none"]), flush=True)

    os.makedirs(args.out, exist_ok=True)
    with open(os.path.join(args.out, "covers-report.csv"), "w", newline="", encoding="utf-8-sig") as f:
        w = csv.writer(f)
        w.writerow(("system", "game", "source", "matched by", "picture name", "No-Intro name"))
        w.writerows(rows)
    for p in problems:
        print("PROBLEM  " + p)
    print("Copy %s onto the root of the card. Every game is in covers-report.csv." % os.path.join(args.out, "romart"))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
