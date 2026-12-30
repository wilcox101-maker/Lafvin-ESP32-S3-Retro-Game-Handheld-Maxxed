#!/bin/bash
# Tests the kit's download code (rg_network.c) over TLS in Espressif's QEMU. No kit and no internet needed.
#   . $IDF_PATH/export.sh; tools/tests/http/run.sh [git ref]      without a ref: the working tree
# The chip's own AES, SHA and big number units are off: QEMU's can't reach PSRAM, as the chip's can.
# Needs qemu-system-xtensa 9.2.2 (9.0.0 crashes) and openssl. Everything runs twice, the second time with
# only 33 KB of internal memory free. Expected: every /dl/ line gets 2097152
# bytes, /see/ (a 303) too, /big gets 12582912, /drop stops short of its length, /list/ lines give their
# status, and the server on port 8444 (unknown certificate) is refused.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../../.." && pwd); REF=$1; W=${OUT:-/tmp/http-test}
rm -rf "$W"; mkdir -p "$W/srv"; cp -r "$HERE/CMakeLists.txt" "$HERE/main" "$W/"
get() { if [ -n "$REF" ]; then git -C "$ROOT" show "$REF:$1"; else cat "$ROOT/$1"; fi; }

cd "$W/srv" # test certificates of the same kinds GitHub uses: P-256 leaf, P-384 above it
for k in ca int; do openssl ecparam -name secp384r1 -genkey -noout -out $k.key; done
for k in good bad; do openssl ecparam -name prime256v1 -genkey -noout -out $k.key; done
openssl req -x509 -new -key ca.key -sha384 -out ca.pem -days 30 -subj "/CN=Test CA"
openssl req -new -key int.key -subj "/CN=Test Int" | openssl x509 -req -sha384 -CA ca.pem -CAkey ca.key -CAcreateserial \
    -days 30 -out int.pem -extfile <(echo "basicConstraints=critical,CA:TRUE") 2>/dev/null
openssl req -new -key good.key -subj "/CN=10.0.2.2" | openssl x509 -req -sha384 -CA int.pem -CAkey int.key -CAcreateserial \
    -days 30 -out good.pem -extfile <(echo "subjectAltName=IP:10.0.2.2") 2>/dev/null
cat int.pem >> good.pem
openssl req -x509 -new -key bad.key -out bad.pem -days 30 -subj "/CN=10.0.2.2" -addext "subjectAltName=IP:10.0.2.2"
python3 "$HERE/server.py" > server.log 2>&1 & SERVER=$!
trap 'kill $SERVER $QEMU 2>/dev/null || true' EXIT

cd "$W"
N=components/retro-go/rg_network
{
    echo '#include <esp_http_client.h>'
    get $N.c | sed -n '/^#if defined(CONFIG_MBEDTLS_CERT/,/^#endif/p'
    get $N.h | sed -n '/define RG_HTTP_DEFAULT_CONFIG/,/^    }/p'
    get $N.h | awk '/^typedef struct/{b=""} {b=b $0 "\n"} /rg_http_cfg_t;|rg_http_req_t;/{printf "%s", b; b=""}'
    get $N.c | awk '/^static esp_err_t http_event_handler/{print "#ifdef RG_ENABLE_NETWORKING"; p=1} /^rg_http_req_t \*rg_network_http_open/{p=1} p'
} > main/http_code.h
TARGET_CONFIG=$(get components/retro-go/targets/lafvin-retro-game/sdkconfig | grep -E '^CONFIG_(ESP_TLS|MBEDTLS)' || true)
cat > sdkconfig.defaults <<D
CONFIG_IDF_TARGET="esp32s3"
CONFIG_ETH_USE_OPENETH=y
CONFIG_SPIRAM=y
CONFIG_SPIRAM_MODE_QUAD=y
CONFIG_SPIRAM_USE_MALLOC=y
CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=32768
CONFIG_ESP_MAIN_TASK_STACK_SIZE=16384
CONFIG_ESPTOOLPY_FLASHSIZE_4MB=y
CONFIG_PARTITION_TABLE_SINGLE_APP_LARGE=y
CONFIG_ESP_TASK_WDT_EN=n
CONFIG_ESP_INT_WDT=n
CONFIG_MBEDTLS_HARDWARE_SHA=n
CONFIG_MBEDTLS_HARDWARE_AES=n
CONFIG_MBEDTLS_HARDWARE_MPI=n
$TARGET_CONFIG
D
if echo "$TARGET_CONFIG" | grep -q CERTIFICATE_BUNDLE=y; then
    echo CONFIG_MBEDTLS_CUSTOM_CERTIFICATE_BUNDLE=y >> sdkconfig.defaults
    echo "CONFIG_MBEDTLS_CUSTOM_CERTIFICATE_BUNDLE_PATH=\"$W/srv/ca.pem\"" >> sdkconfig.defaults
fi
idf.py build > build.log 2>&1 || { grep -E 'error' build.log | head -20 | cut -c1-300; exit 1; }
(cd build && esptool.py --chip esp32s3 merge_bin --fill-flash-size 4MB -o flash.bin @flash_args) > /dev/null
head -c 1024 /dev/zero > efuse.bin
qemu-system-xtensa -M esp32s3 -m 8M -nographic -drive file=build/flash.bin,if=mtd,format=raw \
    -drive file=efuse.bin,if=none,format=raw,id=efuse -global driver=nvram.esp32s3.efuse,property=drive,value=efuse \
    -nic user,model=open_eth -serial file:serial.log > /dev/null 2>&1 & QEMU=$!
for _ in $(seq 240); do sleep 1; if grep -aqE "RESULT done|Guru" serial.log 2>/dev/null; then break; fi; done
grep -aE "RESULT|took at most|Guru" serial.log
