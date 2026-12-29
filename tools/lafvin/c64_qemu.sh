#!/bin/bash
# Runs the C64 app in Espressif's QEMU (ESP32-S3) with one game on a FAT partition that stands in
# for the card. The game plays itself (prboom-go/components/c64/c64_selftest.h); see also gba_qemu.sh.
#   C64ROMS=<folder with the ROM files> tools/lafvin/c64_qemu.sh <game file> [seconds] [outdir]
# Settings, optional: C64TEST=n frames (default 1500); C64ICOUNT=2 makes QEMU's clock count
# instructions, 4 ns each: the "us" figures are then instructions / 250 per frame, a floor for the
# time on the chip that leaves out all waiting for memory.
set -e
GAME=$1; T=${2:-120}; OUT=${3:-/tmp/c64-qemu}
cd "$(dirname "$0")/../.."
mkdir -p "$OUT/card/roms/c64" "$OUT/card/retro-go/config" "$OUT/card/retro-go/bios/c64"
if [ "$(cat prboom-go/build/.rg_target 2>/dev/null)" != lafvin-qemu ]; then
    python rg_tool.py --target lafvin-qemu clean prboom-go >/dev/null
fi
touch prboom-go/components/c64/CMakeLists.txt  # C64TEST is read when CMake runs
C64TEST=${C64TEST:-1500} PROJECT_VER=qemu python rg_tool.py --target lafvin-qemu --fatsize 0xC00000 release prboom-go > "$OUT/build.log" 2>&1 \
    || { grep -E "error|undefined reference" "$OUT/build.log" | cut -c1-300 | head -20; exit 1; }
echo lafvin-qemu > prboom-go/build/.rg_target
IMG=$(ls -t retro-go_qemu_lafvin-qemu.img | head -1)
NAME=game.${GAME##*.}
cp "$GAME" "$OUT/card/roms/c64/$NAME"
cp "$C64ROMS"/* "$OUT/card/retro-go/bios/c64/"
echo '{"BootName":"c64","BootArgs":"/sd/roms/c64/'"$NAME"'","BootFlags":0}' > "$OUT/card/retro-go/config/boot.json"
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
open(out + "/flash.bin", "wb").write(img.ljust(16 * 1024 * 1024, b"\xff"))
PY
head -c 1024 /dev/zero > "$OUT/efuse.bin"
timeout "$T" qemu-system-xtensa -M esp32s3 -nographic -no-reboot ${C64ICOUNT:+-icount shift=$C64ICOUNT,sleep=off} \
    -drive file="$OUT/flash.bin",if=mtd,format=raw \
    -drive file="$OUT/efuse.bin",if=none,format=raw,id=efuse \
    -global driver=nvram.esp32s3.efuse,property=drive,value=efuse \
    -m 8M -serial file:"$OUT/serial.log" > /dev/null 2>&1 || true
grep -a -v GBAPIC "$OUT/serial.log" | tail -${LINES_SHOWN:-50}
python tools/lafvin/gba_qemu_pics.py "$OUT/serial.log" "$OUT"
