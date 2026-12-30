#!/bin/bash
# Runs the launcher in Espressif's QEMU (ESP32-S3, 16 MB flash, 8 MB quad PSRAM) with an empty card and a stand-in for
# GitHub. The launcher reads the store list over TLS, installs "Kit test", copies it to the slot and starts it, all by
# itself (launcher/main/store_selftest.c), and the app hands back: once normally, once started without a copy, once by
# crashing. A second app crashes before its own start.
# Last, a game of the firmware's own starts as before, and starts again after RESET. A wrong server, a cut list, a file that is not the listed one and a damaged file must be refused.
#   tools/lafvin/store_qemu.sh [seconds] [outdir]
# STORE_FREE_KB and STORE_LARGEST_KB: fast memory left before the downloads, and its largest piece.
# Needs: ESP-IDF exported, openssl, qemu-system-xtensa from Espressif's esp_develop 9.2.2 or newer on PATH.
# RUN_ONLY=1 uses what was built last time. QEMU's flash, card and network are not the kit's, so its times say nothing
# about the kit.
set -e
T=${1:-240}; OUT=${2:-/tmp/store-qemu}
cd "$(dirname "$0")/../.."
APP=$OUT/kit-test/kit-test.bin; IMG=retro-go_qemu_lafvin-qemu.img
rm -rf "$OUT/card" "$OUT/web"; mkdir -p "$OUT/card/retro-go/config" "$OUT/card/roms/test" "$OUT/card/roms/nes" "$OUT/web" "$OUT/keys"

if [ -z "$RUN_ONLY" ]; then
    ( # certificates like those of GitHub and GitHub Pages in December 2026: RSA all the way, 2,048 bits below 4,096
        cd "$OUT/keys"
        sign() { openssl x509 -req -sha256 -CA $1.pem -CAkey $1.key -CAcreateserial -days 30 -out $2.pem -extfile <(echo "$3") 2> /dev/null; }
        openssl req -x509 -newkey rsa:4096 -nodes -keyout ca.key -out ca.pem -days 30 -subj "/CN=Test CA" 2> /dev/null
        for k in int good; do openssl genrsa -out $k.key 2048 2> /dev/null; done
        openssl req -new -key int.key -subj "/CN=Test Int" | sign ca int "basicConstraints=critical,CA:TRUE"
        openssl req -new -key good.key -subj "/CN=10.0.2.2" | sign int good "subjectAltName=IP:10.0.2.2"
        cat int.pem >> good.pem
        openssl req -x509 -newkey rsa:2048 -nodes -keyout bad.key -out bad.pem -days 30 -subj "/CN=10.0.2.2" \
            -addext "subjectAltName=IP:10.0.2.2" 2> /dev/null
    )
    # The keys of the list, main and spare
    for k in main spare; do openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out "$OUT/keys/$k.key" 2> /dev/null; done
    python - "$OUT/keys" <<'PY'
import subprocess, sys
rows = []
for name in ("main", "spare"):
    der = subprocess.run(["openssl", "pkey", "-in", "%s/%s.key" % (sys.argv[1], name), "-pubout", "-outform", "DER"], check=True, capture_output=True).stdout
    assert len(der) == 91
    rows.append("{" + ",".join(map(str, der)) + "}")
open(sys.argv[1] + "/store_keys.h", "w").write("#include <stdint.h>\n#define STORE_KEYS_COUNT 2\nstatic const uint8_t store_keys[2][91] = {%s};\n" % ",".join(rows))
PY
    # Kit test, and the same with a crash in a constructor, which runs before app_main()
    for id in kit-test kit-crash; do
        KIT_QEMU=1 KIT_CRASH=$([ $id = kit-crash ] && echo 1) idf.py -C extras/kit-test -B "$OUT/$id" -DKIT_APP_ID=$id \
            -DSDKCONFIG="$OUT/sdkconfig-$id" \
            -DSDKCONFIG_DEFAULTS="$PWD/extras/kit/sdkconfig.defaults;$PWD/extras/kit-test/wifi.defaults;$PWD/extras/kit/sdkconfig.qemu" build > "$OUT/$id.log" 2>&1 \
            || { grep -E "error|undefined reference" "$OUT/$id.log" | cut -c1-300 | head -20; exit 1; }
    done
    python rg_tool.py --target lafvin-qemu clean launcher retro-core > /dev/null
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
    RG_TEST_KEYS="$OUT/keys/store_keys.h" STORETEST=1 PROJECT_VER=qemu python rg_tool.py --target lafvin-qemu --fatsize 0x800000 build-img > "$OUT/build.log" 2>&1 \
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
json.dump(dict(data, number=5), open(web + "/apps.json", "w"))
json.dump(dict(data, number=4, apps=[]), open(web + "/empty.json", "w"))
json.dump(dict(data, number=6, apps=[]), open(web + "/changed.json", "w"))
json.dump(dict(data, apps=[]), open(web + "/unnumbered.json", "w"))
json.dump(dict(data, number=9, apps=[]), open(web + "/own.json", "w"))
PY
sign() { { printf 'lafvin-retro-game app list 1\n'; cat "$OUT/web/$2"; } | openssl dgst -sha256 -sign "$OUT/keys/$1.key" | base64 -w 0 > "$OUT/web/$2.sig"; }
sign main apps.json; sign spare empty.json; sign main changed.json; sign main unnumbered.json
echo >> "$OUT/web/changed.json"
python tools/lafvin/store_server.py "$OUT/web" "$OUT/keys" > "$OUT/server.log" 2>&1 & SERVER=$!
sleep 1; kill -0 $SERVER || { echo "The stand-in server did not start:"; tail -1 "$OUT/server.log"; exit 1; }
trap 'kill $SERVER $QEMU 2>/dev/null || true' EXIT

python - "$OUT/card/roms/nes/test.nes" <<'PY'
import sys # the smallest NES game: switches the background on and waits
code = bytes([0x78, 0xA9, 0x08, 0x8D, 0x01, 0x20, 0x4C, 0x06, 0x80])
prg = code.ljust(0x3FFA, b"\xEA") + bytes([0x06, 0x80, 0x00, 0x80, 0x06, 0x80])
open(sys.argv[1], "wb").write(b"NES\x1a\x01\x01" + bytes(10) + prg + bytes(8192))
PY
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
END=$((SECONDS + T)); RUNS=0; GAMES=0
while [ $((RUNS++)) -lt 40 ] && [ $SECONDS -lt $END ] && [ $GAMES -lt 2 ]; do
    qemu-system-xtensa -M esp32s3 -nographic -no-reboot -m 8M \
        -drive file="$OUT/flash.bin",if=mtd,format=raw \
        -drive file="$OUT/efuse.bin",if=none,format=raw,id=efuse \
        -global driver=nvram.esp32s3.efuse,property=drive,value=efuse \
        -nic user,model=open_eth -serial file:"$OUT/run.log" > /dev/null 2>&1 & QEMU=$!
    while kill -0 $QEMU 2>/dev/null && [ $SECONDS -lt $END ]; do
        sleep 0.3
        # The game has run for some seconds: end it as RESET does
        if [ "$(grep -a -A999 'retro-core qemu' "$OUT/run.log" 2>/dev/null | grep -ac 'FPS:[1-9]')" -ge 4 ]; then
            GAMES=$((GAMES + 1)); break
        fi
    done
    kill $QEMU 2>/dev/null || true; wait $QEMU 2>/dev/null || [ $? != 139 ] || echo "QEMU itself crashed in run $RUNS, going on"
    cat "$OUT/run.log" >> "$OUT/serial.log"
done 2> /dev/null
echo "The firmware's own game started and played $GAMES times"
grep -aE "STORETEST|test: |kit: |abort|Guru" "$OUT/serial.log" || true
BAD=0; [ $GAMES = 2 ] || BAD=1
while read -r wanted; do
    grep -aqE "$wanted" "$OUT/serial.log" || { echo "Missing: $wanted"; BAD=1; }
done <<'WANTED'
signature alone: refused
list, missing: There is no store list yet
list, no server: The server could not be reached
list, wrong certificate: The server could not be reached
list, cut short: The connection was lost
list, sent on without https: The server could not be reached
list, empty: 0 apps
list, own address: 0 apps
list, own address without https: The address in
list, second address: 3 apps
list, older: The server has an older list
list, without a signature: The list on the server is not signed
list, changed: The signature doesn't fit
list, without a number: The server has an older list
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
