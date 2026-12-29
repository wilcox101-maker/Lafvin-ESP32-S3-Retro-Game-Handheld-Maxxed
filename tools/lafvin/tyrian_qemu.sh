#!/bin/bash
# Runs the kit's Doom app in Espressif's QEMU (ESP32-S3, 16 MB flash, 8 MB quad PSRAM) and starts
# Tyrian or Doom in it. Tyrian plays itself (opentyrian/port/tyr_selftest.c).
#   tools/lafvin/tyrian_qemu.sh tyrian <folder with the Tyrian 2.1 files> [seconds] [outdir]
#   tools/lafvin/tyrian_qemu.sh doom <game.wad> [seconds] [outdir]
# Needs: ESP-IDF exported, qemu-system-xtensa from Espressif's esp_develop 9.2.2 or newer on PATH.
# SKIP_BUILD=1 reuses the image of the run before. As with gba_qemu.sh, a pass means that the app
# boots, plays and doesn't crash; QEMU's clock is not the chip's, so it says nothing about speed.
set -e
GAME=$1; FILES=$(realpath "$2"); T=${3:-110}; OUT=${4:-/tmp/tyrian-qemu}
cd "$(dirname "$0")/../.."
rm -rf "$OUT/card"; mkdir -p "$OUT/card/roms/$GAME" "$OUT/card/retro-go/config"
if [ -z "$SKIP_BUILD" ]; then
    if [ "$(cat prboom-go/build/.rg_target 2>/dev/null)" != lafvin-qemu-tyrtest ]; then
        python rg_tool.py --target lafvin-qemu clean prboom-go > /dev/null
    fi
    TYRTEST=1 PROJECT_VER=qemu python rg_tool.py --target lafvin-qemu --fatsize 0xC00000 build-img prboom-go > "$OUT/build.log" 2>&1 \
        || { grep -E "error|undefined reference" "$OUT/build.log" | cut -c1-300 | head -20; exit 1; }
    echo lafvin-qemu-tyrtest > prboom-go/build/.rg_target
fi
if [ "$GAME" = tyrian ]; then
    find "$FILES" -maxdepth 1 -type f ! -iname "*.exe" -exec cp {} "$OUT/card/roms/tyrian/" \;
    ROM=$(cd "$OUT/card/roms/tyrian"; ls | grep -i "^tyrian.hdt$")
else
    ROM=game.wad; cp "$FILES" "$OUT/card/roms/doom/$ROM"
fi
echo "{\"BootName\":\"$GAME\",\"BootArgs\":\"/sd/roms/$GAME/$ROM\",\"BootFlags\":0}" > "$OUT/card/retro-go/config/boot.json"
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
rm -f "$OUT"/frame-*.png "$OUT/serial.log"
timeout "$T" qemu-system-xtensa -M esp32s3 -nographic -no-reboot \
    -drive file="$OUT/flash.bin",if=mtd,format=raw \
    -drive file="$OUT/efuse.bin",if=none,format=raw,id=efuse \
    -global driver=nvram.esp32s3.efuse,property=drive,value=efuse \
    -m 8M \
    -serial file:"$OUT/serial.log" > /dev/null 2>&1 || true
grep -a -v GBAPIC "$OUT/serial.log" | tail -${LINES_SHOWN:-40}
python tools/lafvin/gba_qemu_pics.py "$OUT/serial.log" "$OUT"
