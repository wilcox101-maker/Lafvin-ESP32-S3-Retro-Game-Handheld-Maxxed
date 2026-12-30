#!/bin/bash
# "Restore firmware" and the recovery page in Espressif's QEMU, with the real boot loader, updater and flash layout. Two
# builds of the same code, "old" on the chip and "new" on the card, answer their own pages (answers.py).
#   tools/tests/recovery/run.sh [case...]      all cases without one; RUN_ONLY=1 uses what was built last time
#   whole     a file without a signature, from Recovery mode to the new launcher
#   signed    the same with a signature, by the spare key; stranger: signed by an unknown key, nothing may be written
#   cut       the power goes while the launcher is written; then a start with an empty card, then with the file again
#   damaged   the launcher's checksum is wrong: the boot loader starts another app, which has the recovery page too
#   crash     the launcher crashes at every start: the third time the updater opens the recovery page
#   quit      MENU is held all the time: Recovery mode when switched on, but not after a hung game was ended with it
#   proven    the launcher crashes after it has run for 35 seconds: that never counts up
# Needs: ESP-IDF exported, openssl, qemu-system-xtensa from Espressif's esp_develop 9.2.2 or newer on PATH.
export OUT=${OUT:-/tmp/recovery-qemu}
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../../.." && pwd); mkdir -p "$OUT"; BAD=0

build() { # name version [what to define for it]
    sed -i '/#define [A-Z]*TEST/d' components/retro-go/rg_system.h
    [ -z "$3" ] || sed -i "s/^#pragma once/&\n#define $3/" components/retro-go/rg_system.h
    for app in launcher updater retro-core; do # in QEMU the hardware's sums are not to be trusted (store_qemu.sh)
        printf 'CONFIG_MBEDTLS_HARDWARE_SHA=n\nCONFIG_MBEDTLS_HARDWARE_MPI=n\nCONFIG_MBEDTLS_HARDWARE_AES=n\n' > $app/sdkconfig
    done
    RG_TEST_KEYS="$OUT/keys.h" PROJECT_VER=$2 python rg_tool.py --target lafvin-qemu --fatsize 0xA00000 build-img > "$OUT/build-$1.log" 2>&1 \
        || { grep -E "error|undefined reference|overflow" "$OUT/build-$1.log" | cut -c1-300 | head -20; exit 1; }
    mv retro-go_$2_*.img "$OUT/$1.img"
}
if [ -z "$RUN_ONLY" ]; then
    SRC=$(mktemp -d "$OUT/src.XXXX")
    (cd "$ROOT" && git ls-files -z --cached --others --exclude-standard | tar c --null -T - --ignore-failed-read) | tar x -C "$SRC"
    python "$HERE/answers.py" "$SRC" || exit 1
    for k in main spare stranger; do openssl genpkey -algorithm EC -pkeyopt ec_paramgen_curve:P-256 -out "$OUT/$k.key" 2> /dev/null; done
    { echo "#include <stdint.h>"; echo "#define STORE_KEYS_COUNT 2"; echo "static const uint8_t store_keys[2][91] = {"
      for k in main spare; do echo "{$(openssl pkey -in "$OUT/$k.key" -pubout -outform DER | od -An -v -tu1 | tr -s ' \n' ',' | sed 's/^,//; s/,$//')},"; done
      echo "};"; } > "$OUT/keys.h"
    cd "$SRC" && git init -q . || exit 1
    build new new; build crash old "CRASHTEST 3"; build proven old "CRASHTEST 35"; build quit old HANGTEST; build plain old
fi
head -c 1024 /dev/zero > "$OUT/efuse.bin"

# QEMU 9.2.2 itself crashes now and then, mostly when the chip restarts. Where a restart may be a new run, it is one.
start() { # until, seconds, [-no-reboot], [cut]
    : > "$OUT/run.log"
    qemu-system-xtensa -M esp32s3 -nographic $3 -m 8M -drive file="$OUT/flash.bin",if=mtd,format=raw \
        -drive file="$OUT/efuse.bin",if=none,format=raw,id=efuse -global driver=nvram.esp32s3.efuse,property=drive,value=efuse \
        -serial file:"$OUT/run.log" > /dev/null 2>&1 & local q=$! end=$((SECONDS + $2))
    while [ $SECONDS -lt $end ] && kill -0 $q 2> /dev/null; do
        sleep .3
        if [ -n "$4" ]; then python "$HERE/flash.py" partial && break
        elif grep -aqE "$1" "$OUT/run.log"; then sleep 1; break; fi
    done
    kill -9 $q; wait $q; cat "$OUT/run.log" >> "$OUT/$CASE.log"
} 2> /dev/null
runs() { # until, how many runs, seconds each, [cut]
    for ((i = 0; i < $2; i++)); do
        start "$1" $3 -no-reboot $4
        if [ -n "$4" ]; then python "$HERE/flash.py" partial && return; elif grep -aqE "$1" "$OUT/run.log"; then return; fi
    done
}
count() { grep -ac "$1" "$OUT/$CASE.log"; }
expect() { grep -aqE "$1" "$OUT/$CASE.log" || { echo "  $CASE: missing: $1"; BAD=1; }; }
never() { ! grep -aqE "$1" "$OUT/$CASE.log" || { echo "  $CASE: must not come: $1"; BAD=1; }; }
prepare() { cp "$OUT/$1.img" "$OUT/old.img"; python "$HERE/flash.py" make $2; : > "$OUT/$CASE.log"; }
flash_is() { python "$HERE/flash.py" state | tee "$OUT/$CASE.state"; ! grep -v "${3:-^$}" "$OUT/$CASE.state" | grep -q " [No?=]*[$1]" || { echo "  $CASE: $2"; BAD=1; }; }
is_new() { flash_is "o?" "not all of it is new"; }
is_old() { flash_is "N?" "something was written"; }

for CASE in ${@:-whole signed stranger cut damaged crash quit proven}; do
    echo "== $CASE"
    case $CASE in
    whole) prepare plain; runs "^launcher new" 25 60; expect "DIALOG Not signed"; expect "^launcher new"; is_new;;
    signed) prepare plain spare; runs "^launcher new" 25 60; never "Not signed"; expect "^launcher new"; is_new;;
    stranger) prepare plain stranger; runs "TOO MANY" 4 60; expect "The signature is wrong"; never "^(updater|launcher) new"; is_old;;
    cut) prepare plain main; runs - 25 60 cut; python "$HERE/flash.py" state
        python "$HERE/flash.py" card-out; runs "TOO MANY" 6 40; expect "There is no firmware on the card"
        python "$HERE/flash.py" card-in; runs "^launcher new" 25 60; expect "^launcher new"; is_new;;
    damaged) prepare plain main; python "$HERE/flash.py" break; runs "^launcher new" 25 60
        expect "Checksum failed"; expect "^retro-core old"; expect "^launcher new"
        flash_is "o?" "not all of it is new" "^updater";; # that app can't check a signature, so it leaves the updater to itself
    crash) # the count is in memory that only a restart inside one run keeps, so QEMU has to live through them
        for try in 1 2 3 4 5 6 7 8 9 10; do
            prepare crash main; start "TOO MANY|^launcher new|DIALOG Recovery mode . Try the launcher again" 90
            [ "$(count "Try the launcher again")" = 0 ] || break
        done
        expect "^updater old"; expect "The launcher keeps crashing"; expect "Try the launcher again"
        [ "$(count "CRASHTEST: crashing")" = 3 ] || { echo "  crash: not after three crashes"; BAD=1; };;
    quit) # until the launcher is there again after the game
        for try in {1..30}; do # QEMU lives through all four restarts about one time in ten
            prepare quit main; start "NOTHING" 80; [ "$(count "HANGTEST: launcher, cold 0")" -lt 2 ] || break
        done
        expect "HANGTEST: launcher, cold 0"; expect "HANGTEST: the game hangs"; expect "Application terminated!"
        [ "$(count "Entering recovery mode")" = 1 ] || { echo "  quit: Recovery mode came $(count "Entering recovery mode") times, not once"; BAD=1; }
        [ "$(count "HANGTEST: launcher, cold 0")" -ge 2 ] || { echo "  quit: the launcher did not come back"; BAD=1; }
        never "System Panic!";;
    proven)
        for try in 1 2 3 4 5 6; do
            prepare proven main; start "keeps crashing" 260; [ "$(count "CRASHTEST: crashing")" -lt 4 ] || break
        done
        [ "$(count "CRASHTEST: crashing")" -ge 4 ] || { echo "  proven: fewer than four crashes seen"; BAD=1; }
        never "keeps crashing";;
    esac
done
[ $BAD = 0 ] && echo "Recovery: passed" || { echo "Recovery: FAILED, see $OUT"; exit 1; }
