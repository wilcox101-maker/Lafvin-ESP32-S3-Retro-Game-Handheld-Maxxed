#!/bin/bash
# The same keys as run.sh, but in Espressif's chip emulator (ESP32-S3) with a card in flash, with no more fast memory
# than the kit has left while Wi-Fi is on. Every picture must have the checksum it had on the PC.
#   qemu.sh <app id> <output folder of run.sh> [seconds]      (run.sh first, with ASCII=1: the tool that makes the card's
#                                                               file system knows only some letters in file names)
# Needs qemu-system-xtensa from Espressif's esp_develop 9.2.2 in $QEMU or on PATH, and ESP-IDF v5.3.2: exported, or
# IDF="docker run --rm -v $PWD:$PWD -v /tmp:/tmp -w $PWD espressif/idf:v5.3.2". RUN_ONLY=1 builds nothing.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); TOP=$(cd "$HERE/../../.." && pwd); ID=$1; OUT=$(cd "$2" && pwd); T=${3:-100}
LOOK=${LOOK:-1}; cd "$TOP"
CARD_ONLY=1 RUN_ONLY=1 "$HERE/run.sh" "$ID" "$OUT/again" "$LOOK" "${KEYS:-$HERE/$ID/keys.txt}"; rm -rf "$OUT/qcard"; mv "$OUT/again/card" "$OUT/qcard"
cat > "$OUT/partitions.csv" <<P
otadata, data, ota, 0x9000, 0x2000
launcher, app, ota_0, 0x10000, 0x1E0000
extra, app, ota_1, 0x1F0000, 0x1E0000
vfs, data, fat, 0x400000, 0xA00000
P
cat > "$OUT/build.sh" <<B
set -e
[ -n "\$IDF_PATH" ] && command -v idf.py > /dev/null || . /opt/esp/idf/export.sh > /dev/null
if [ -z "$RUN_ONLY" ]; then
    rm -f "$OUT/sdkconfig" # made anew from the defaults
    APP_TEST=1 KIT_QEMU=1 idf.py -C "$TOP/extras/$ID" -B "$OUT/build" -DSDKCONFIG="$OUT/sdkconfig" \
        -DSDKCONFIG_DEFAULTS="$TOP/extras/kit/sdkconfig.defaults;$TOP/extras/apps-common/apps.defaults;$TOP/extras/kit/sdkconfig.qemu" build
fi
python "\$IDF_PATH/components/partition_table/gen_esp32part.py" --flash-size 16MB "$OUT/partitions.csv" "$OUT/partitions.bin"
python "\$IDF_PATH/components/fatfs/wl_fatfsgen.py" --long_name_support --partition_size 0xA00000 --sector_size 4096 --output_file "$OUT/qcard.bin" "$OUT/qcard"
# As on the kit: the app is in "extra", and the table names it as the next start. The launcher is only a valid app here
python -c 'import struct, sys, zlib; seq = struct.pack("<I", 2); open(sys.argv[1], "wb").write((seq + b"\xff" * 24 + struct.pack("<I", zlib.crc32(seq, 0xFFFFFFFF))).ljust(0x2000, b"\xff"))' "$OUT/otadata.bin"
python -m esptool --chip esp32s3 merge_bin -o "$OUT/flash.bin" --fill-flash-size 16MB 0 "$OUT/build/bootloader/bootloader.bin" \
    0x8000 "$OUT/partitions.bin" 0x9000 "$OUT/otadata.bin" 0x10000 "$OUT/build/$ID.bin" 0x1F0000 "$OUT/build/$ID.bin" 0x400000 "$OUT/qcard.bin"
B
$IDF bash "$OUT/build.sh" > "$OUT/build.log" 2>&1 || { grep -iE "error|undefined|overflow" "$OUT/build.log" | head -20; tail -3 "$OUT/build.log"; exit 1; }
head -c 1024 /dev/zero > "$OUT/efuse.bin"
for try in 1 2 3 4 5 6; do # QEMU 9.2.2 itself crashes now and then
    cp "$OUT/flash.bin" "$OUT/flash-run.bin"; rm -f "$OUT/qemu.log"
    ${QEMU:-qemu-system-xtensa} -M esp32s3 -nographic -no-reboot -m 8M -drive file="$OUT/flash-run.bin",if=mtd,format=raw \
        -drive file="$OUT/efuse.bin",if=none,format=raw,id=efuse -global driver=nvram.esp32s3.efuse,property=drive,value=efuse \
        -serial file:"$OUT/qemu.log" > /dev/null 2>&1 & P=$!
    END=$((SECONDS + T))
    while kill -0 $P 2>/dev/null && [ $SECONDS -lt $END ] && ! grep -aqE "TEST end|Guru|abort\(\)" "$OUT/qemu.log" 2>/dev/null; do sleep 0.3; done
    kill $P 2>/dev/null || true; CODE=0; wait $P 2>/dev/null || CODE=$?
    [ $CODE = 139 ] || [ $CODE = 134 ] || break
    echo "QEMU itself crashed, run $try"
done
grep -aE "TEST (memory|least|end)|Guru|abort|E \([0-9]+\)" "$OUT/qemu.log" | head -20
diff <(grep -aoE "TEST (shot|sound|light|end).*" "$OUT/log.txt") <(grep -aoE "TEST (shot|sound|light|end).*" "$OUT/qemu.log" | tr -d '\r') > "$OUT/differences.txt" \
    && echo "$ID: all $(grep -c 'TEST shot' "$OUT/log.txt") pictures as on the PC" || { head -20 "$OUT/differences.txt"; echo "FAILED: $ID"; exit 1; }
