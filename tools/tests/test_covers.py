#!/usr/bin/env python3
"""Host test for tools/lafvin/get_covers.py with a made-up card, RetroBat folder and server. No network."""
import csv, io, os, sys, tempfile, urllib.error, urllib.parse, zlib

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "lafvin"))
import get_covers as gc
from PIL import Image


def png(colour, size=(400, 547), mode="RGB"):
    out = io.BytesIO()
    Image.new(mode, size, colour).save(out, "PNG")
    return out.getvalue()


def put(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


NES = "Nintendo - Nintendo Entertainment System"
BODY = b"game body" * 100
SERVER = {
    "Contra (USA)": png("red"), "Contra (Japan)": png("blue"), "Bill _ Ted (USA)": png("green"),
    "Renamed Game (USA)": png("yellow"), "Linked (USA)": b"Contra (USA).png", "Only Japan (Japan)": png("blue"),
    "Broken (USA)": b"\x89PNG not really",
    "Gone (USA)": None, "Gone (USA)[b2]": png("green"), "Moved (USA)": None,
    "Quake (v1.06)": png("brown"),
}


def fake_get(self, url, keep=True):
    if url.startswith(gc.NO_INTRO):
        if urllib.parse.quote(NES) not in url:
            raise urllib.error.HTTPError(url, 404, "none", {}, None)
        return ('clrmamepro (\n)\n\ngame (\n\tname "Renamed Game (USA)"\n\trom ( name "x.nes" size 900 crc %08X )\n)\n'
                % zlib.crc32(BODY)).encode()
    base, name = url.rsplit("/", 1)
    if url.startswith(gc.GITHUB):  # the source of the picture library: links are text files
        if name != "Moved%20%28USA%29.png":
            raise urllib.error.HTTPError(url, 404, "none", {}, None)
        return b"Contra (Japan).png"
    if not name and url.endswith("/Quake/Named_Boxarts/"):
        return b'<a href="Quake%20%28v1.06%29.png">x</a>'
    if not name:
        return "".join('<a href="%s.png">x</a>' % urllib.parse.quote(n) for n in SERVER).encode() if NES in \
            urllib.parse.unquote(url) else b""
    if SERVER[urllib.parse.unquote(name)[:-4]] is None:  # listed, but not there
        raise urllib.error.HTTPError(url, 404, "none", {}, None)
    return SERVER[urllib.parse.unquote(name)[:-4]]


def main():
    gc.Web.get = fake_get
    assert gc.title_key("Legend of Zelda, The - A Link (USA) [!]") == gc.title_key("The Legend of Zelda_ Link")
    assert gc.title_key("Pokémon & Friends") == gc.title_key("Pokemon and Friends")
    assert gc.regions("X (USA, Europe) (Rev 1)") == {"U", "E"} and gc.regions("X (U) [!]") == {"U"}
    with tempfile.TemporaryDirectory() as tmp:
        card, out, local = (os.path.join(tmp, d) for d in ("card", "out", "local"))
        for name in ("Contra (USA)", "Contra (Europe)", "Bill & Ted (USA)", "Local One (USA)", "Linked (USA)", "Only Japan (USA)",
                     "Broken (USA)", "Gone (USA)", "Moved (USA)", "Had (USA)", "Hand (USA)", "My Homebrew v1.2"):
            put(os.path.join(card, "roms/nes", name + ".nes"), b"NES\x1a" + b"\0" * 12 + name.encode())
        put(os.path.join(card, "roms/nes/odd name.nes"), b"NES\x1a" + b"\0" * 12 + BODY)  # known by checksum only
        put(os.path.join(card, "roms/nes/notes.txt"), b"not a game")
        put(os.path.join(card, "roms/arc/pacman.zip"), b"")
        put(os.path.join(card, "roms/quake/quake.pak"), b"PACK")
        for name in ("pin/PINBALL.DAT", "pin/dragon/DRAGON.DAT", "pin/dragon/SCORES.DAT", "upb/SPACERAN.EXE",
                     "upb/SPACERAN.BNK", "upb/setup.exe"):  # only tables count as games
            put(os.path.join(card, "roms", name), b"")
        put(os.path.join(tmp, "dragon.png"), png("orange"))
        put(os.path.join(card, "romart/nes/Had (USA).png"), b"keep me")
        put(os.path.join(local, "nes/images/a.png"), png("purple"))
        put(os.path.join(local, "nes/gamelist.xml"), b"<gameList><game><path>./Local One, The (U) [!].nes</path><name>Local"
            b"</name><thumbnail>./images/a.png</thumbnail></game><game><path>./Gone (U).nes</path>"
            b"<thumbnail>./images/gone.png</thumbnail></game></gameList>")
        put(os.path.join(local, "mame/images/p.png"), png((255, 0, 0, 0), (400, 200), "RGBA"))
        put(os.path.join(local, "mame/gamelist.xml"),
            b"<gameList><game><path>./pacman.zip</path><thumbnail>./images/p.png</thumbnail></game></gameList>")
        names = os.path.join(tmp, "names.csv")
        put(names, ("nes,Hand (USA).nes,Contra (Japan)\npin,dragon.dat,%s\n" % os.path.join(tmp, "dragon.png")).encode())
        code = gc.main(["--card", card, "--out", out, "--local", local, "--names", names])
        assert code == 1  # the broken picture is reported
        with open(os.path.join(out, "covers-report.csv"), encoding="utf-8-sig") as f:
            got = {r["game"]: (r["source"], r["matched by"], r["picture name"]) for r in csv.DictReader(f)}
        assert got == {
            "Contra (USA).nes": ("server", "file name", "Contra (USA)"),
            "Contra (Europe).nes": ("none", "", ""),  # never another region's box
            "Bill & Ted (USA).nes": ("server", "file name", "Bill _ Ted (USA)"),
            "Local One (USA).nes": ("local", "title", "Local One, The (U) [!]"),
            "Linked (USA).nes": ("server", "file name", "Linked (USA)"),
            "Only Japan (USA).nes": ("none", "", ""),
            "Broken (USA).nes": ("none", "", ""),
            "Gone (USA).nes": ("server", "title", "Gone (USA)[b2]"),
            "Moved (USA).nes": ("server", "file name", "Moved (USA)"),
            "Hand (USA).nes": ("server", "by hand", "Contra (Japan)"),
            "My Homebrew v1.2.nes": ("none", "", ""),
            "odd name.nes": ("server", "checksum", "Renamed Game (USA)"),
            "pacman.zip": ("local", "file name", "pacman"),
            "quake.pak": ("server", "title", "Quake (v1.06)"),
            "PINBALL.DAT": ("none", "", ""), "DRAGON.DAT": ("local", "by hand", "DRAGON"),
            "SPACERAN.EXE": ("none", "", ""),
        }, got
        art = os.path.join(out, "romart")
        assert not os.path.exists(os.path.join(art, "nes/Had (USA).png"))
        with Image.open(os.path.join(art, "nes/Linked (USA).png")) as img:
            assert img.mode == "P" and img.height == 168 and img.width <= 160
            assert img.convert("RGB").getpixel((5, 5)) == (255, 0, 0)
        with Image.open(os.path.join(art, "arc/pacman.png")) as img:
            assert img.size == (160, 80) and img.convert("RGB").getpixel((5, 5)) == (0, 0, 0)
        assert not [f for _r, _d, fs in os.walk(out) for f in fs if f.endswith(".part")]
    print("covers: all passed")


if __name__ == "__main__":
    main()
