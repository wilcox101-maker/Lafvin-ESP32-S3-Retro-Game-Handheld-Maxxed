#!/usr/bin/env python3
"""The emulator's flash for run.sh, in the folder OUT: old.img is on the chip, new.img lies on the card."""
import os
import struct
import subprocess
import sys
import zlib

OUT = os.environ["OUT"]
FLASH, CARD = OUT + "/flash.bin", OUT + "/card.bin"


def read(name):
    with open(name if name.startswith("/") else OUT + "/" + name, "rb") as f:
        return bytearray(f.read())


def write(name, data):
    with open(name, "wb") as f:
        f.write(data)


def partitions(image):
    found = {}
    for at in range(0x8000, 0x8C00, 32):
        if image[at:at + 2] != b"\xaa\x50":
            break
        kind, _, offset, size = struct.unpack("<BBII", image[at + 2:at + 12])
        found[image[at + 12:at + 28].rstrip(b"\0").decode()] = (kind, offset, size)
    return found


old, new = read("old.img")[:-256], read("new.img")
footer, new = new[-256:], new[:-256]
table = partitions(new)
_, card_at, card_size = table["vfs"]
command = sys.argv[1]

if command == "make":  # make [key that signs the file on the card]
    body = bytes(new[:card_at])
    footer[96:100] = struct.pack("<I", zlib.crc32(body))
    if len(sys.argv) > 2:
        write(OUT + "/message", b"lafvin-retro-game firmware 1\n" + body + footer[:100])
        signature = subprocess.run(["openssl", "dgst", "-sha256", "-sign", OUT + "/" + sys.argv[2] + ".key", OUT + "/message"],
                                   check=True, capture_output=True).stdout
        footer[100:] = (b"SIG1" + bytes([len(signature)]) + signature).ljust(156, b"\xff")
    for folder in ("config", "firmware"):
        os.makedirs(OUT + "/card/retro-go/" + folder, exist_ok=True)
    write(OUT + "/card/retro-go/firmware/new.img", body + footer)
    write(OUT + "/card/retro-go/config/global.json", b'{"DispBacklight":1}')
    write(OUT + "/card/retro-go/config/boot.json", b'{"BootName":"","BootArgs":"","BootFlags":0}')
    subprocess.check_call([sys.executable, os.environ["IDF_PATH"] + "/components/fatfs/wl_fatfsgen.py", "--long_name_support",
                           "--partition_size", str(card_size), "--sector_size", "4096", "--output_file", CARD, OUT + "/card"],
                          stdout=subprocess.DEVNULL)
    flash, card = old.ljust(16 << 20, b"\xff"), read(CARD)
    flash[card_at:card_at + len(card)] = card
    write(FLASH, flash)
elif command == "state":  # a letter for each 64 KB, = where old and new are the same
    flash = read(FLASH)
    for name, (kind, offset, size) in table.items():
        if kind == 0:
            blocks = [slice(at, at + 65536) for at in range(offset, offset + size, 65536)]
            print("%-10s %s" % (name, "".join("?" if flash[b] not in (old[b], new[b]) else "=" if old[b] == new[b] else "N" if flash[b] == new[b] else "o" for b in blocks)))
elif command == "card-out":
    flash = read(FLASH)
    write(OUT + "/keep.bin", flash[card_at:])
    flash[card_at:] = b"\xff" * (len(flash) - card_at)
    write(FLASH, flash)
elif command == "card-in":
    flash = read(FLASH)
    flash[card_at:] = read("keep.bin")
    write(FLASH, flash)
elif command == "break":  # damages the launcher's code, so that its checksum is wrong
    flash = read(FLASH)
    at = table["launcher"][1] + 0x20000
    flash[at:at + 64] = bytes(64)
    write(FLASH, flash)
elif command == "partial":  # is the launcher half written?
    at = table["launcher"][1] + 0x30000
    sys.exit(0 if read(FLASH)[at:at + 65536] == new[at:at + 65536] else 1)
