#!/bin/bash
# Runs the GBA app in Espressif's QEMU (ESP32-S3, 16 MB flash, 8 MB quad PSRAM) with one game on
# a FAT partition that stands in for the card. The game plays itself (gbsp/main/gbsp_selftest.h).
#   tools/lafvin/gba_qemu.sh <game.gba> [seconds] [outdir]
# Needs: ESP-IDF exported, qemu-system-xtensa from Espressif's esp_develop 9.2.2 or newer on PATH
# (QEMU's octal PSRAM model stops this firmware at start-up, so the lafvin-qemu target uses quad).
# Settings, all optional: GBAREL=1 release build, as the kit runs; GBAJIT=0 interpreter instead of
# the translator; GBATEST_FRAMES=n length;
# GBATEST_PIC=n frames between pictures; GBATEST_START=1 press only START (skips opening scenes), 2 start a race and drive;
# GBATEST_MENU=0 no save/load/reset pass; GBATEST_NOHLE=1 no native sound-mixer shortcut;
# GBATEST_SKIP=n always leave out n frames after a drawn one;
# GBATEST_ROMSUM=1 check the game data in memory against the file every 15 frames;
# GBABIOS=<file> your own BIOS on the test card (never commit one).
# What it proves: the app boots, loads the game, draws and does not crash. QEMU's clock is not the
# chip's, so the speeds it prints say nothing about the kit.
set -e
ROM=$1; T=${2:-240}; OUT=${3:-/tmp/gba-qemu}
cd "$(dirname "$0")/../.."
mkdir -p "$OUT/card/roms/gba" "$OUT/card/retro-go/config"
KIND="lafvin-qemu-${GBAJIT:-1}-${GBAREL:-0}"
if [ "$(cat gbsp/build/.rg_target 2>/dev/null)" != "$KIND" ]; then
    python rg_tool.py --target lafvin-qemu clean gbsp >/dev/null
fi
touch gbsp/main/CMakeLists.txt  # the GBATEST_* settings are read when CMake runs
# GBAREL=1: the release settings the kit's image is built with (code left out of release builds
# is left out here too); otherwise a development build with debug log lines
if [ "${GBAREL:-0}" = 1 ]; then CMD=release; else CMD=build-img; fi
GBATEST=1 PROJECT_VER=qemu python rg_tool.py --target lafvin-qemu --fatsize 0xC00000 $CMD gbsp > "$OUT/build.log" 2>&1 \
    || { grep -E "error|undefined reference" "$OUT/build.log" | cut -c1-300 | head -20; exit 1; }
echo "$KIND" > gbsp/build/.rg_target
cp "$ROM" "$OUT/card/roms/gba/game.gba"
if [ -n "$GBABIOS" ]; then mkdir -p "$OUT/card/retro-go/bios"; cp "$GBABIOS" "$OUT/card/retro-go/bios/gba_bios.bin"; fi  # optional: your own BIOS
echo '{"BootName":"gba","BootArgs":"/sd/roms/gba/game.gba","BootFlags":0}' > "$OUT/card/retro-go/config/boot.json"
python "$IDF_PATH/components/fatfs/wl_fatfsgen.py" --long_name_support --partition_size $((12 * 1024 * 1024)) \
    --sector_size 4096 --output_file "$OUT/card.bin" "$OUT/card" > /dev/null
IMG=$(ls -t retro-go_qemu_lafvin-qemu.img | head -1)
python - "$IMG" "$OUT" <<'PY'
import struct, sys
img = bytearray(open(sys.argv[1], "rb").read()); out = sys.argv[2]
for i in range(32):
    e = img[0x8000 + 32 * i:0x8000 + 32 * i + 32]
    if e[:2] != b"\xaa\x50": break
    t, s, off, size = struct.unpack("<BBII", e[2:12])
    if e[12:28].rstrip(b"\0") == b"vfs":
        card = open(out + "/card.bin", "rb").read()
        assert len(card) <= size
        img[off:off + len(card)] = card
img = img.ljust(16 * 1024 * 1024, b"\xff")
open(out + "/flash.bin", "wb").write(img)
PY
head -c 1024 /dev/zero > "$OUT/efuse.bin"
timeout "$T" qemu-system-xtensa -M esp32s3 -nographic -no-reboot \
    -drive file="$OUT/flash.bin",if=mtd,format=raw \
    -drive file="$OUT/efuse.bin",if=none,format=raw,id=efuse \
    -global driver=nvram.esp32s3.efuse,property=drive,value=efuse \
    -m 8M \
    -serial file:"$OUT/serial.log" > /dev/null 2>&1 || true
grep -a -v GBAPIC "$OUT/serial.log" | tail -${LINES_SHOWN:-40}
python tools/lafvin/gba_qemu_pics.py "$OUT/serial.log" "$OUT"
