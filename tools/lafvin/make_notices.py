#!/usr/bin/env python3
"""Collect the licence texts a download of the kit's image has to come with into one file.

    python tools/lafvin/make_notices.py LICENCES.txt            # after a build, with ESP-IDF's export.sh loaded
    python tools/lafvin/make_notices.py LICENCES.txt --no-idf   # this repository's parts only
    python tools/lafvin/make_notices.py store/LICENCES.txt --apps  # the extra apps in store/ (docs/lafvin/apps.md)

Many of the licences ask that their notice travels with the compiled program, and the image itself has no room for
them. The texts are copied from the source files, so they stay what the authors wrote. What each part is, and where
it goes, is in docs/lafvin/licences.md. A file that has moved stops the script: a missing notice must not go unseen.

Python 3 standard library only.
"""
import argparse, os, re, sys, textwrap

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RC = "retro-core/components/"

# (what, file, how): "all" = whole file; "head" = the first comment block; (from, to) = lines from one text to another
REPO = [
    ("Retro-Go, by ducalex and contributors, and this project's own GPL-2.0 code (GPL version 2)", "COPYING", "all"),
    ("Game & Watch emulator and Gwenesis's own files, by bzhxx (GPL version 3 or later)", RC + "gw-emulator/LICENSE", "all"),
    ("Gwenesis, the text it is published with (AGPL version 3)", "gwenesis/components/gwenesis/LICENSE", "all"),
    ("Nofrendo, by Matthew Conte (GNU Library GPL version 2): notice", RC + "nofrendo/nes/nes.c", "head"),
    ("Snes9x 2005: NOT FOR COMMERCIAL USE", RC + "snes9x/src/LICENSE", "all"),
    ("SNES: LakeSnes, by angelo_wf and contributors (MIT)", RC + "free-snes/LICENSE", "all"),
    ("SNES: picture code, by snesrev (MIT)", RC + "free-snes/LICENSE.snesrev", "all"),
    ("SNES: snes-retro-go-sd, by its contributors (MIT)", RC + "free-snes/LICENSE.snes-retro-go-sd", "all"),
    ("SMS Plus, by Charles MacDonald, with Eke-Eke (GPL version 2 or later): notice", RC + "smsplus/sms.c", "head"),
    ("SMS Plus: Z80 by Juergen Buchmueller: NOT FOR COMMERCIAL USE", RC + "smsplus/cpu/z80.c", "head"),
    ("SMS Plus: credits", RC + "smsplus/CREDITS", "all"),
    ("gnuboy: credits (GPL version 2)", RC + "gnuboy/CREDITS", "all"),
    ("PCE-GO: credits (GPL version 2)", RC + "pce-go/CREDITS", "all"),
    ("Handy, by K. Wilkins (zlib)", RC + "handy/license.txt", "all"),
    ("Game & Watch: SM5xx processors from MAME, by hap (BSD-3-Clause, text below)", RC + "gw-emulator/src/cpus/sm510base.c", "head"),
    ("Game & Watch: blz4, by Joergen Ibsen (zlib)", RC + "gw-emulator/src/lz4_depack.c", ("blz4 - Example", "*/")),
    ("Space Cadet pinball engine, by Andrey Muzychenko (MIT)", RC + "pinball/LICENSE", "all"),
    ("Gwenesis: Musashi 4.60, the 68000, by Karl Stenerud (MIT)", "gwenesis/components/gwenesis/src/cpus/m68000/m68kcpu.h", ("MUSASHI", "*/")),
    ("Gwenesis: Musashi 68000, by Karl Stenerud: NOT FOR COMMERCIAL USE", "gwenesis/components/gwenesis/src/cpus/M68K/m68k.h", ("MUSASHI", "*/")),
    ("Gwenesis: Z80, by Marat Fayzullin: NOT FOR COMMERCIAL USE", "gwenesis/components/gwenesis/src/cpus/Z80/Z80.c", "head"),
    ("Gwenesis: YM2612, by Jarek Burczynski and Tatsuyuki Satoh", "gwenesis/components/gwenesis/src/sound/ym2612.c", "head"),
    ("PrBoom: authors (GPL version 2 or later)", "prboom-go/components/prboom/AUTHORS", "all"),
    ("PrBoom: getopt, by the University of California (BSD)", "prboom-go/components/prboom/d_server.c", ("Copyright (c) 1987", "*/")),
    ("OpenTyrian (GPL version 2 or later): notice", "prboom-go/components/opentyrian/src/opentyr.c", "head"),
    ("OpenTyrian: Mersenne Twister, by Matsumoto, Nishimura and Landry (BSD)", "prboom-go/components/opentyrian/src/mtrand.c", "head"),
    ("gpSP, by Exophase and later contributors (GPL version 2 or later): notice", "gbsp/components/gbsp-libretro/main.c", ("gameplaySP", "*/")),
    ("libretro-common (MIT)", "gbsp/components/gbsp-libretro/libretro/libretro-common/include/compat/msvc.h", "head"),
    ("LodePNG, by Lode Vandevenne (zlib)", "components/retro-go/libs/lodepng/LICENSE", "all"),
    ("miniz, by Rich Geldreich and others (MIT)", "components/retro-go/libs/miniz/LICENSE", "all"),
    ("cJSON, by Dave Gamble and contributors (MIT)", "components/retro-go/libs/cJSON/LICENSE", "all"),
    ("Fonts: Bitstream Vera, also the base of DejaVu Sans", "tools/fonts/COPYRIGHT.TXT", ("Copyright (c) 2003", "fonts at gnome dot org")),
]
# Parts that open pull requests add; taken along once their files are there
LATER = [
    ("Frodo, by Christian Bauer (GPL version 2 or later): notice", "prboom-go/components/frodo-lite/C64.cpp", "head"),
    ("minimp3, by lieff (CC0)", "launcher/main/minimp3.h", ("https://github.com/lieff/minimp3", "*/")),
    ("Quake, by id Software and Nicola Wrachien (GPL version 2 or later): notice", "quake/components/mg24quake/engine/host.c", "head"),
    ("Quake: printf, by Marco Paland (MIT)", "quake/components/mg24quake/port/printf.c", "head"),
    ("femto8, by Ben Baker, Chris January and contributors (MIT)", "gwenesis/components/femto8/LICENSE", "all"),
    ("femto8: Lua, by Lua.org, PUC-Rio (MIT)", "gwenesis/components/femto8/src/lua/lua.h", ("* Copyright (C) 1994", "****/")),
    ("femto8: cart unpacking, by Lexaloffle Games LLP", "gwenesis/components/femto8/src/lexaloffle/p8_compress.c", "head"),
    ("femto8: pxa cart unpacking, by Lexaloffle Games LLP (MIT)", "gwenesis/components/femto8/src/lexaloffle/pxa_compress_snippets.c", "head"),
]
# ESP-IDF v5.3.2, below $IDF_PATH/components
IDF = [
    ("ESP-IDF, by Espressif (Apache-2.0)", "../LICENSE", "all"),
    ("newlib", "newlib/COPYING.NEWLIB", "all"),
    ("FreeRTOS kernel (MIT)", "freertos/FreeRTOS-Kernel/LICENSE.md", "all"),
    ("lwIP (BSD)", "lwip/lwip/COPYING", "all"),
    ("wpa_supplicant (BSD)", "wpa_supplicant/COPYING", "all"),
    ("FatFs, by ChaN", "fatfs/src/ff.c", "head"),
    ("Apache NimBLE (Apache-2.0): notice", "bt/host/nimble/nimble/NOTICE", "all"),
]
# Extra apps in store/: the start code and what every one of them links from ESP-IDF. Add an app's own parts here
APPS = [
    ("The extra apps and their start code, by wilcox101-maker (MIT)", "extras/LICENCE.txt", "all"),
    ("Fonts of Desk clock, Book reader, Save keeper and Markdown notes: Noto, by Google (OFL 1.1)", "extras/apps-common/fonts/OFL.txt", "all"),
    ("MD4C in Markdown notes, by Martin Mitáš (MIT)", "extras/markdown/MD4C-LICENCE.md", "all"),
]
APPS_IDF = ("ESP-IDF", "newlib", "FreeRTOS", "wpa_supplicant", "FatFs")  # wpa_supplicant: Kit test looks for Wi-Fi networks
USB = [("TinyUSB, by Ha Thach (MIT)", "launcher/managed_components/espressif__tinyusb/LICENSE", "all")]

BSD3 = """Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
following conditions are met:
1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
   disclaimer.
2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following
   disclaimer in the documentation and/or other materials provided with the distribution.
3. Neither the name of the copyright holder nor the names of its contributors may be used to endorse or promote
   products derived from this software without specific prior written permission.
THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE."""

NOT_FOR_SALE = """The image holds several programs with different licences. Some of what is in it may not be used
commercially ({}), so do not sell this firmware or a device with it installed."""

# Switches in the environment that build an old, non-commercial core, read by the CMakeLists.txt files:
# (switch, app, (the old core's file, what it is), (the new core's file, what it is) or None if it needs no notice)
CORES = [
    ("SNES_OLD_CORE", "retro-core", ("snes9x/src/LICENSE", "Snes9x"), ("free-snes/LICENSE", "LakeSnes")),
    ("SMS_OLD_Z80", "SMS Plus", ("smsplus/cpu/z80.c", "old Z80"), None),
    ("MD_OLD_Z80", "Gwenesis", ("cpus/Z80/Z80.c", "old Z80"), None),
    ("MD_OLD_68K", "Gwenesis", ("cpus/M68K/m68k.h", "old 68000"), ("cpus/m68000/m68kcpu.h", "68000")),
]

INTRO = """Licences of Retro-Go ReMaxxed, firmware for the LAFVIN Retro Game Kit
Based on Retro-Go 1.46 by ducalex and its contributors: https://github.com/ducalex/retro-go

@

Source code: https://github.com/wilcox101-maker/Lafvin-ESP32-S3-Retro-Game-Handheld-Maxxed
at the tag or commit the image was built from. Built with ESP-IDF v5.3.2 (https://github.com/espressif/esp-idf).
What goes where: docs/lafvin/licences.md in that repository.

Changed files are marked in each part's README or in the repository's history. There is no warranty.
Not connected with LAFVIN, the Retro-Go project, My Arcade's Gamestation Retro Go or any console or game maker;
their names are their owners' trademarks and only say what the firmware runs on or works with.
"""


APPS_INTRO = """Licences of the extra apps for the LAFVIN kit that are in this folder

Source code: https://github.com/wilcox101-maker/Lafvin-ESP32-S3-Retro-Game-Handheld-Maxxed, folder extras.
Built with ESP-IDF v5.3.2 (https://github.com/espressif/esp-idf). There is no warranty. Not connected with LAFVIN.
"""


def cut(text, how, path):
    if how == "all":
        return text.strip("\n")
    lines = text.splitlines()
    if how == "head":
        first = next((i for i, l in enumerate(lines) if l.lstrip().startswith(("/*", "//"))), None)
        if first is None:
            sys.exit(f"{path}: no comment at the top")
        end = first
        if lines[first].lstrip().startswith("//") or re.match(r"\s*/\*.*\*/\s*$", lines[first]):  # one comment per line
            while end + 1 < len(lines) and re.match(r"\s*(//|/\*.*\*/\s*$)", lines[end + 1]):
                end += 1
            return "\n".join(lines[first:end + 1])
        how = (lines[first], "*/")
    start = next((i for i, l in enumerate(lines) if how[0] in l), None)
    end = next((i for i, l in enumerate(lines) if start is not None and i >= start and how[1] in l), None)
    if end is None:
        sys.exit(f"{path}: the notice is not where it was ({how[0]!r} to {how[1]!r})")
    return "\n".join(lines[start:end + 1])


def write(path_out, intro, parts):
    out = [intro]
    for title, path, how in parts:
        if not os.path.exists(path):
            sys.exit(f"missing: {path}\n(for: {title})")
        with open(path, encoding="utf-8", errors="replace") as f:
            out.append("=" * 100 + f"\n{title}\n" + "=" * 100 + "\n\n" + cut(f.read(), how, path) + "\n")
    out.append("=" * 100 + "\nBSD-3-Clause, for the parts that name it\n" + "=" * 100 + "\n\n" + BSD3 + "\n")
    with open(path_out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out))
    print(f"{path_out}: {len(parts)} notices")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out")
    ap.add_argument("--no-idf", action="store_true", help="leave out ESP-IDF's and TinyUSB's texts (not enough for a release)")
    ap.add_argument("--apps", action="store_true", help="the notices of the extra apps in store/, not of the firmware")
    args = ap.parse_args()

    if args.apps:
        idf = os.environ.get("IDF_PATH") or sys.exit("IDF_PATH is not set: load ESP-IDF's export.sh")
        parts = [(t, os.path.join(ROOT, f), h) for t, f, h in APPS]
        parts += [(t, os.path.join(idf, "components", f), h) for t, f, h in IDF if t.startswith(APPS_IDF)]
        return write(args.out, APPS_INTRO, parts)

    parts = [(t, os.path.join(ROOT, f), h) for t, f, h in REPO]
    limits = []
    for switch, app, old, new in CORES:
        if os.environ.get(switch) == "1":
            limits.append(f"the {old[1]} inside {app}")
            old = new
        parts = [part for part in parts if old is None or not part[1].endswith(old[0])]
    parts += [(t, os.path.join(ROOT, f), h) for t, f, h in LATER if os.path.exists(os.path.join(ROOT, f))]
    if not args.no_idf:
        idf = os.environ.get("IDF_PATH") or sys.exit("IDF_PATH is not set: load ESP-IDF's export.sh, or use --no-idf")
        parts += [(t, os.path.join(idf, "components", f), h) for t, f, h in IDF]
        parts += [(t, os.path.join(ROOT, f), h) for t, f, h in USB]

    limits.append("some of the launcher's pictures")
    what = limits[0] if len(limits) == 1 else ", ".join(limits[:-1]) + " and " + limits[-1]
    intro = INTRO.replace("@", textwrap.fill(NOT_FOR_SALE.format(what), 110))
    write(args.out, intro, parts)


if __name__ == "__main__":
    main()
