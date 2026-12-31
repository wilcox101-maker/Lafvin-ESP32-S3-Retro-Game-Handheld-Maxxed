#!/usr/bin/env python3
"""Runs the kit's VIC-20 in Espressif's QEMU (ESP32-S3), on Windows or Linux, with the standard library only.

  python tools/lafvin/vic20_qemu.py <game.prg, .d64, .tap or cartridge> <folder with the BIOS files> <new folder for the results> [--skip-build]

Needs an exported ESP-IDF and qemu-system-xtensa (Espressif's 9.2.2 or newer) on PATH or in $QEMU. The app is built with
VICTEST=1: it presses its own buttons (fmsx/main/vic20_selftest.h). QEMU counts instructions here, 4 ns each, so its times
compare two builds but are not the chip's: that one also waits for its memory.
"""
import json, os, shutil, struct, subprocess, sys, time

game, bios, out = (os.path.abspath(p) for p in sys.argv[1:4])
root = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
os.makedirs(out, exist_ok=True)
if "--skip-build" not in sys.argv:
    env = dict(os.environ, VICTEST="1", PROJECT_VER="qemu")
    for step in (["clean", "fmsx"], ["--fatsize", "0xC00000", "build-img", "fmsx"]):
        with open(os.path.join(out, "build.log"), "w") as log:
            if subprocess.run([sys.executable, "rg_tool.py", "--target", "lafvin-qemu", *step], cwd=root, env=env,
                              stdout=log, stderr=log).returncode:
                sys.exit("Build failed, see " + log.name)
card = os.path.join(out, "card-" + str(int(time.time())))
name = "game" + os.path.splitext(game)[1].lower()
for folder in ("roms/vic20", "retro-go/config", "retro-go/bios/vic20"):
    os.makedirs(os.path.join(card, folder))
shutil.copy(game, os.path.join(card, "roms/vic20", name))
for f in os.listdir(bios):
    if f.lower().endswith(".rom"):
        shutil.copy(os.path.join(bios, f), os.path.join(card, "retro-go/bios/vic20", f))
with open(os.path.join(card, "retro-go/config/boot.json"), "w") as f:
    json.dump({"BootName": "vic20", "BootArgs": "/sd/roms/vic20/" + name, "BootFlags": 0}, f)
fat = os.path.join(out, "card.bin")
subprocess.run([sys.executable, os.path.join(os.environ["IDF_PATH"], "components/fatfs/wl_fatfsgen.py"), "--long_name_support",
                "--partition_size", str(12 << 20), "--sector_size", "4096", "--output_file", fat, card],
               check=True, stdout=subprocess.DEVNULL)
img = bytearray(open(os.path.join(root, "retro-go_qemu_lafvin-qemu.img"), "rb").read())
for i in range(32):
    entry = img[0x8000 + 32 * i:0x8020 + 32 * i]
    if entry[:2] != b"\xaa\x50":
        break
    offset, size = struct.unpack("<II", entry[4:12])
    if entry[12:28].rstrip(b"\0") == b"vfs":
        data = open(fat, "rb").read()
        assert len(data) <= size
        img[offset:offset + len(data)] = data
with open(os.path.join(out, "flash.bin"), "wb") as f:
    f.write(img.ljust(16 << 20, b"\xff"))
with open(os.path.join(out, "efuse.bin"), "wb") as f:
    f.write(bytes(1024))
serial = os.path.join(out, "serial.log")
open(serial, "w").close()
qemu = subprocess.Popen(
    [os.environ.get("QEMU", "qemu-system-xtensa"), "-M", "esp32s3", "-nographic", "-no-reboot", "-m", "8M",
     "-icount", "shift=2,sleep=off", "-drive", "file=flash.bin,if=mtd,format=raw",
     "-drive", "file=efuse.bin,if=none,format=raw,id=efuse", "-global", "driver=nvram.esp32s3.efuse,property=drive,value=efuse",
     "-serial", "file:serial.log"], cwd=out, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
text = ""
for _ in range(300):
    time.sleep(2)
    text = open(serial, errors="replace").read()
    if any(word in text for word in ("ALLDONE", "Guru", "abort()")) or qemu.poll() is not None:
        break
qemu.kill()
print("\n".join([l[:200] for l in text.splitlines() if "GBAPIC" not in l][-45:]))
subprocess.run([sys.executable, os.path.join(root, "tools/lafvin/gba_qemu_pics.py"), serial, out])
sys.exit("ALLDONE" not in text)
