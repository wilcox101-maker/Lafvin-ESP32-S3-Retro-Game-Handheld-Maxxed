#!/bin/bash
# Runs the Quake app in Espressif's QEMU (ESP32-S3, 16 MB flash, 8 MB quad PSRAM) with a converted PAK
# on a FAT partition that stands in for the card. Quake plays itself (port/qk_selftest.c).
#   tools/lafvin/quake_qemu.sh <converted.pak> [seconds] [outdir]
# The PAK must fit the 14 MB partition: the shareware one does not, cut maps out of it first.
# Needs what gba_qemu.sh needs. Proves the app boots, draws, saves and loads; says nothing about speed.
# QKREL=1: the release settings the kit's image is built with.
set -e
PAK=$1; T=${2:-300}; OUT=${3:-/tmp/quake-qemu}
cd "$(dirname "$0")/../.."
mkdir -p "$OUT/card/roms/quake" "$OUT/card/retro-go/config"
KIND="lafvin-qemu-${QKREL:-0}"
if [ "$(cat quake/build/.rg_target 2>/dev/null)" != "$KIND" ]; then
    python rg_tool.py --target lafvin-qemu clean quake >/dev/null
fi
if [ "${QKREL:-0}" = 1 ]; then CMD=release; else CMD=build-img; fi
QKTEST=1 PROJECT_VER=qemu python rg_tool.py --target lafvin-qemu --fatsize 0xE00000 $CMD quake > "$OUT/build.log" 2>&1 \
    || { grep -E "error|undefined reference|overflowed" "$OUT/build.log" | cut -c1-300 | head -20; exit 1; }
echo "$KIND" > quake/build/.rg_target
cp "$PAK" "$OUT/card/roms/quake/quake.pak"
echo '{"BootName":"quake","BootArgs":"/sd/roms/quake/quake.pak","BootFlags":0}' > "$OUT/card/retro-go/config/boot.json"
python "$IDF_PATH/components/fatfs/wl_fatfsgen.py" --long_name_support --partition_size $((14 * 1024 * 1024)) \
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
open(out + "/flash.bin", "wb").write(img.ljust(16 * 1024 * 1024, b"\xff"))
PY
head -c 1024 /dev/zero > "$OUT/efuse.bin"
rm -f "$OUT/serial.log" "$OUT"/frame-*.png
qemu-system-xtensa -M esp32s3 -nographic \
    -drive file="$OUT/flash.bin",if=mtd,format=raw \
    -drive file="$OUT/efuse.bin",if=none,format=raw,id=efuse \
    -global driver=nvram.esp32s3.efuse,property=drive,value=efuse \
    -m 8M -serial file:"$OUT/serial.log" > /dev/null 2>&1 &
QEMU=$!
for ((i = 0; i < T; i++)); do   # stop as soon as the test ends or the app dies
    sleep 1
    kill -0 $QEMU 2>/dev/null || break
    grep -aqE "QKTEST done|Guru Meditation|abort\(\)|RG_PANIC|Backtrace" "$OUT/serial.log" 2>/dev/null && { sleep 1; break; }
done
kill $QEMU 2>/dev/null || true
grep -a -v -E 'GBAPIC|STACK:' "$OUT/serial.log" | tail -${LINES_SHOWN:-60}
python tools/lafvin/gba_qemu_pics.py "$OUT/serial.log" "$OUT"
