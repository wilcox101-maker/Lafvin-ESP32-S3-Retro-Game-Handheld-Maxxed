#!/bin/bash
# Runs the launcher in Espressif's QEMU (ESP32-S3, 16 MB flash, 8 MB quad PSRAM) with an empty card and a stand-in for
# GitHub. The launcher reads the store list over TLS, installs "Kit test", copies it to the slot and starts it, all by
# itself (launcher/main/store_selftest.c), and the app hands back: once normally, once started without a copy, once by
# crashing. A second app crashes before its own start. A wrong server, a cut list, a file that is not the listed one and a damaged file must be refused.
#   tools/lafvin/store_qemu.sh [seconds] [outdir]
# STORE_FREE_KB and STORE_LARGEST_KB: fast memory left before the downloads, and its largest piece.
# Needs: ESP-IDF exported, openssl, qemu-system-xtensa from Espressif's esp_develop 9.2.2 or newer on PATH.
# RUN_ONLY=1 uses what was built last time. QEMU's flash, card and network are not the kit's, so its times say nothing
# about the kit.
set -e
T=${1:-120}; OUT=${2:-/tmp/store-qemu}
cd "$(dirname "$0")/../.."
APP=$OUT/kit-test/kit-test.bin; IMG=retro-go_qemu_lafvin-qemu.img
rm -rf "$OUT/card" "$OUT/web"; mkdir -p "$OUT/card/retro-go/config" "$OUT/card/roms/test" "$OUT/web" "$OUT/keys"

if [ -z "$RUN_ONLY" ]; then
    ( # certificates of the kinds GitHub uses, as in tools/tests/http/run.sh: P-256, and P-384 above it
        cd "$OUT/keys"
        openssl ecparam -name secp384r1 -genkey -noout -out ca.key
        for k in good bad; do openssl ecparam -name prime256v1 -genkey -noout -out $k.key; done
        openssl req -x509 -new -key ca.key -sha384 -out ca.pem -days 30 -subj "/CN=Test CA"
        openssl req -new -key good.key -subj "/CN=10.0.2.2" | openssl x509 -req -sha384 -CA ca.pem -CAkey ca.key \
            -CAcreateserial -days 30 -out good.pem -extfile <(echo "subjectAltName=IP:10.0.2.2") 2> /dev/null
        openssl req -x509 -new -key bad.key -out bad.pem -days 30 -subj "/CN=10.0.2.2" -addext "subjectAltName=IP:10.0.2.2"
    )
    # Kit test, and the same with a crash in a constructor, which runs before app_main()
    for id in kit-test kit-crash; do
        KIT_QEMU=1 KIT_CRASH=$([ $id = kit-crash ] && echo 1) idf.py -C extras/kit-test -B "$OUT/$id" -DKIT_APP_ID=$id \
            -DSDKCONFIG="$OUT/sdkconfig-$id" \
            -DSDKCONFIG_DEFAULTS="$PWD/extras/kit/sdkconfig.defaults;$PWD/extras/kit/sdkconfig.qemu" build > "$OUT/$id.log" 2>&1 \
            || { grep -E "error|undefined reference" "$OUT/$id.log" | cut -c1-300 | head -20; exit 1; }
    done
    python rg_tool.py --target lafvin-qemu clean launcher > /dev/null
    { # on top of the target's settings: the network card, and TLS as the kit has it, but trusting the test's certificate
        grep -E '^CONFIG_(ESP_TLS|MBEDTLS)' components/retro-go/targets/lafvin-retro-game/sdkconfig || true
        cat <<D
CONFIG_ETH_USE_OPENETH=y
CONFIG_ESP_TLS_INSECURE=n
CONFIG_ESP_TLS_SKIP_SERVER_CERT_VERIFY=n
CONFIG_MBEDTLS_HARDWARE_SHA=n
CONFIG_MBEDTLS_HARDWARE_AES=n
CONFIG_MBEDTLS_HARDWARE_MPI=n
CONFIG_MBEDTLS_CUSTOM_CERTIFICATE_BUNDLE=y
CONFIG_MBEDTLS_CUSTOM_CERTIFICATE_BUNDLE_PATH="$OUT/keys/ca.pem"
D
    } > launcher/sdkconfig
    STORETEST=1 PROJECT_VER=qemu python rg_tool.py --target lafvin-qemu --fatsize 0x800000 build-img > "$OUT/build.log" 2>&1 \
        || { grep -E "error|undefined reference|overflow" "$OUT/build.log" | cut -c1-300 | head -20; exit 1; }
fi

# The list: the app, and one whose download is a different file
cp "$APP" "$OUT/web/kit-test.bin"; head -c 100000 /dev/urandom > "$OUT/web/other.bin"
python tools/lafvin/make_store_entry.py "$APP" --name "Kit test" --licence MIT --about "Test" \
    --source https://example.org/ --download https://10.0.2.2:8443/dl/kit-test.bin --list > "$OUT/web/apps.json"
cp "$OUT/kit-crash/kit-test.bin" "$OUT/web/kit-crash.bin"
python tools/lafvin/make_store_entry.py "$OUT/web/kit-crash.bin" --name "Kit crash" --licence MIT \
    --source https://example.org/ --download https://10.0.2.2:8443/dl/kit-crash.bin > "$OUT/crash.json"
python - "$OUT" <<'PY'
import json, sys
web = sys.argv[1] + "/web"
data = json.load(open(web + "/apps.json"))
data["apps"].append(json.load(open(sys.argv[1] + "/crash.json")))
data["apps"].append(dict(data["apps"][0], id="other", size=100000, download="https://10.0.2.2:8443/dl/other.bin"))
json.dump(data, open(web + "/apps.json", "w"))
json.dump(dict(data, apps=[]), open(web + "/empty.json", "w"))
PY
python tools/lafvin/store_server.py "$OUT/web" "$OUT/keys" > "$OUT/server.log" 2>&1 & SERVER=$!
trap 'kill $SERVER $QEMU 2>/dev/null || true' EXIT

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
while [ $((RUNS++)) -lt 14 ] && [ $SECONDS -lt $END ] && ! grep -aq "STORETEST done" "$OUT/serial.log" 2>/dev/null; do
    qemu-system-xtensa -M esp32s3 -nographic -no-reboot -m 8M \
        -drive file="$OUT/flash.bin",if=mtd,format=raw \
        -drive file="$OUT/efuse.bin",if=none,format=raw,id=efuse \
        -global driver=nvram.esp32s3.efuse,property=drive,value=efuse \
        -nic user,model=open_eth -serial file:"$OUT/run.log" > /dev/null 2>&1 & QEMU=$!
    while kill -0 $QEMU 2>/dev/null && [ $SECONDS -lt $END ] && ! grep -aq "STORETEST done" "$OUT/run.log" 2>/dev/null; do sleep 0.3; done
    kill $QEMU 2>/dev/null || true; wait $QEMU 2>/dev/null || [ $? != 139 ] || echo "QEMU itself crashed in run $RUNS, going on"
    cat "$OUT/run.log" >> "$OUT/serial.log"
done
grep -aE "STORETEST|test: |kit: |abort|Guru" "$OUT/serial.log" || true
BAD=0
while read -r wanted; do
    grep -aqE "$wanted" "$OUT/serial.log" || { echo "Missing: $wanted"; BAD=1; }
done <<'WANTED'
list, missing: There is no store list yet
list, no server: The server could not be reached
list, wrong certificate: The server could not be reached
list, cut short: The connection was lost
list, empty: 0 apps
list, good: 3 apps
not the listed file: (The|This) file
install 0: ok
install 1: ok
file '/sd/roms/test/Spiel .*card ready
file '', card ready
file 'crash', card ready
crashing before the start
kit-test, next start: launcher
unknown app: The app is not installed
damaged app: The file is damaged
repaired app: started
WANTED
[ $BAD = 0 ] && echo "Passed." || { echo "FAILED, see $OUT/serial.log"; exit 1; }
