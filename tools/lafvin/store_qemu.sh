#!/bin/bash
# Runs the launcher in Espressif's QEMU (ESP32-S3, 16 MB flash, 8 MB quad PSRAM) with the app "Kit test" installed on
# its card. The launcher copies the app to the slot and starts it by itself (launcher/main/store_selftest.c), and the
# app hands back: once normally, once from the slot as it is, once by crashing. Then a damaged file must be refused.
#   tools/lafvin/store_qemu.sh [seconds] [outdir]
# Needs: ESP-IDF exported, qemu-system-xtensa from Espressif's esp_develop 9.2.2 or newer on PATH.
# IMG=<file> uses that launcher image, APP=<file> that build of the app. QEMU's flash and card are not the kit's, so
# its times say nothing about the kit.
set -e
T=${1:-90}; OUT=${2:-/tmp/store-qemu}
cd "$(dirname "$0")/../.."
rm -rf "$OUT/card"; mkdir -p "$OUT/card/retro-go/apps" "$OUT/card/retro-go/config" "$OUT/card/roms/test"
if [ -z "$APP" ]; then
    KIT_QEMU=1 idf.py -C extras/kit-test -B "$OUT/kit-test" -DSDKCONFIG="$OUT/sdkconfig" \
        -DSDKCONFIG_DEFAULTS="$PWD/extras/kit/sdkconfig.defaults;$PWD/extras/kit/sdkconfig.qemu" build > "$OUT/app.log" 2>&1 \
        || { grep -E "error|undefined reference" "$OUT/app.log" | cut -c1-300 | head -20; exit 1; }
    APP=$OUT/kit-test/kit-test.bin
fi
if [ -z "$IMG" ]; then
    python rg_tool.py --target lafvin-qemu clean launcher > /dev/null
    STORETEST=1 PROJECT_VER=qemu python rg_tool.py --target lafvin-qemu --fatsize 0x800000 build-img > "$OUT/build.log" 2>&1 \
        || { grep -E "error|undefined reference|overflow" "$OUT/build.log" | cut -c1-300 | head -20; exit 1; }
    IMG=retro-go_qemu_lafvin-qemu.img
fi
cp "$APP" "$OUT/card/retro-go/apps/kit-test.bin"
python tools/lafvin/make_store_entry.py "$APP" --name "Kit test" --licence MIT --about "Test" \
    --source https://example.org/ --download https://example.org/kit-test.bin --list > "$OUT/card/retro-go/apps/kit-test.json"
echo '{"BootName":"","BootArgs":"","BootFlags":0}' > "$OUT/card/retro-go/config/boot.json"
python "$IDF_PATH/components/fatfs/wl_fatfsgen.py" --long_name_support --partition_size $((8 * 1024 * 1024)) \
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
open(out + "/flash.bin", "wb").write(img[:16 * 1024 * 1024].ljust(16 * 1024 * 1024, b"\xff"))
PY
head -c 1024 /dev/zero > "$OUT/efuse.bin"; rm -f "$OUT/serial.log" "$OUT/run.log"
# Every restart of the chip is a new run with the same flash: QEMU 9.2.2 itself crashes there, and now and then in the
# middle of a run. A step is only counted when it is through, so a run that was lost is done again. (With one thread for
# both cores the launcher does not get past its start in QEMU.)
END=$((SECONDS + T)); RUNS=0
while [ $((RUNS++)) -lt 12 ] && [ $SECONDS -lt $END ] && ! grep -aq "STORETEST done" "$OUT/serial.log" 2>/dev/null; do
    qemu-system-xtensa -M esp32s3 -nographic -no-reboot -m 8M \
        -drive file="$OUT/flash.bin",if=mtd,format=raw \
        -drive file="$OUT/efuse.bin",if=none,format=raw,id=efuse \
        -global driver=nvram.esp32s3.efuse,property=drive,value=efuse \
        -serial file:"$OUT/run.log" > /dev/null 2>&1 & QEMU=$!
    while kill -0 $QEMU 2>/dev/null && [ $SECONDS -lt $END ] && ! grep -aq "STORETEST done" "$OUT/run.log" 2>/dev/null; do sleep 0.3; done
    kill $QEMU 2>/dev/null || true; wait $QEMU 2>/dev/null || [ $? != 139 ] || echo "QEMU itself crashed in run $RUNS, going on"
    cat "$OUT/run.log" >> "$OUT/serial.log"
done
grep -aE "STORETEST|test: |kit: |abort|Guru" "$OUT/serial.log" || true
[ "$(grep -ac 'test: file' "$OUT/serial.log")" = 3 ] && grep -aq "STORETEST damaged app: .*checksum" "$OUT/serial.log" \
    && grep -aq "STORETEST repaired app: started" "$OUT/serial.log" && echo "Passed." || { echo "FAILED, see $OUT/serial.log"; exit 1; }
