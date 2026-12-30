#!/bin/bash
# Runs the kit's Mega Drive app in Espressif's QEMU (ESP32-S3, 16 MB flash, 8 MB quad PSRAM) and starts
# PICO-8 or the Mega Drive in it. PICO-8's buttons press themselves (femto8/port/p8_selftest.c).
#   tools/lafvin/pico8_qemu.sh pico8 <cart.p8 or cart.p8.png> [seconds] [outdir]
#   tools/lafvin/pico8_qemu.sh md <game.md> [seconds] [outdir]
# Needs: ESP-IDF exported, qemu-system-xtensa from Espressif's esp_develop 9.2.2 or newer on PATH.
# FREE=<KB> sets how much internal memory PICO-8 finds at its start; 96 is what the kit has.
# PIECE=<KB> also cuts it into pieces no larger than that, for a kit with the Bluetooth pad switched on.
# BUILD_ONLY=1 stops after the build; IMG=<file> uses that image instead of building one. As with
# gba_qemu.sh, a pass means that the app boots, plays and doesn't crash; QEMU's clock is not the
# chip's, so it says nothing about speed.
set -e
GAME=$1; FILE=$(realpath "$2"); T=${3:-60}; OUT=${4:-/tmp/pico8-qemu}
cd "$(dirname "$0")/../.."
rm -rf "$OUT/card"; mkdir -p "$OUT/card/roms/$GAME" "$OUT/card/retro-go/config" "$OUT/card/retro-go/saves"
if [ -z "$IMG" ]; then
    if [ "$(cat gwenesis/build/.rg_target 2>/dev/null)" != lafvin-qemu-p8test ]; then
        python rg_tool.py --target lafvin-qemu clean gwenesis > /dev/null
    fi
    P8TEST=1 PROJECT_VER=qemu python rg_tool.py --target lafvin-qemu --fatsize 0xC00000 build-img gwenesis > "$OUT/build.log" 2>&1 \
        || { grep -E "error|undefined reference|overflow" "$OUT/build.log" | cut -c1-300 | head -20; exit 1; }
    echo lafvin-qemu-p8test > gwenesis/build/.rg_target
    IMG=$(ls -t retro-go_qemu_lafvin-qemu.img | head -1)
fi
[ -n "$BUILD_ONLY" ] && exit 0
ROM=game.${FILE##*.}
cp "$FILE" "$OUT/card/roms/$GAME/$ROM"
echo "{\"BootName\":\"$GAME\",\"BootArgs\":\"/sd/roms/$GAME/$ROM\",\"BootFlags\":0}" > "$OUT/card/retro-go/config/boot.json"
echo "{\"TestFree\":${FREE:-96},\"TestPiece\":${PIECE:-64}}" > "$OUT/card/retro-go/config/pico8.json"
python "$IDF_PATH/components/fatfs/wl_fatfsgen.py" --long_name_support --partition_size $((12 * 1024 * 1024)) \
    --sector_size 4096 --output_file "$OUT/card.bin" "$OUT/card" > /dev/null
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
