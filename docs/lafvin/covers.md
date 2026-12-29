# Cover pictures

The launcher shows a picture for the chosen game when the card has `romart/<system>/<game>.png`: same name as the
game file, `.png` in place of its ending, at most 160x168 pixels. `<system>` is the folder name under `roms`.
(`launcher/main/gui.c`, `gui_load_preview()`; size from [the Retro-Go README](../RETRO-GO-README.md#game-covers--artwork).)

`tools/lafvin/get_covers.py` makes these for every game that has none:

    python -m pip install pillow
    python tools/lafvin/get_covers.py --card E:\ --out D:\covers --local C:\RetroBat\roms

Then copy `D:\covers\romart` onto the root of the card. The tool only reads the card.

- **Sources.** An EmulationStation or RetroBat folder that is already scraped (`--local`, optional), and the box
  fronts on `thumbnails.libretro.com`, the library RetroArch uses. No account or key is needed. Downloads are kept in
  `<out>/cache`, so a second run is quick.
- **Matching.** By checksum in the No-Intro lists that libretro publishes, by exact file name, or by title with a
  compatible region. It never takes a similar-looking title, so some games stay without a picture; they are marked
  `none` in `covers-report.csv`.
- **By hand.** `--names my.csv` with lines of `system,game file,picture`. The picture is a file on the PC, or a title
  from the libretro library.
- **Pinball and Ultimate Pinball.** No library has pictures for these two tabs. Each table's own art, saved from its
  game folder, works well through `--names` (`pin,CADET.DAT,D:\covers\cadet.png`).
- **Check `arc` by eye.** A scraper can mix up games of the same name: RetroBat gives Sega's Commando (`commsega`) the
  flyer of Capcom's. A `--names` line fixes that.
- **Other options.** `--systems nes,snes`, `--dry-run`, `--offline`, and `--replace` to redo games that have a picture.
- **On the kit.** Covers show on the owner's kit (2026-12-29) once Preview is on. Options > Launcher options > Preview decides whether the cover or the last save picture comes first;
  with None no picture shows. The Terminal theme never shows covers.

The pictures belong to their owners. They go on your card, never into this repository.

Host test: `python3 tools/tests/test_covers.py` (no network).
