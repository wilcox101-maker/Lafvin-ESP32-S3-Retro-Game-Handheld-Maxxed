#!/bin/bash
# Builds an extra app for the PC, with address and undefined behaviour checks: build.sh <app id> <output>
# SAN= leaves the checks out. Runs in a folder that has the card as "card": see run.sh.
set -e
TOP=$(cd "$(dirname "$0")/../../.." && pwd); APP=$TOP/extras/$1; OUT=$2; WORK=$OUT.o; mkdir -p "$WORK"
( cd "$TOP/extras/apps-common/fonts" && for f in *.fnt; do ld -r -b binary -z noexecstack -o "$WORK/$f.o" "$f"; done )
EXTRA=; [ -f "$APP/main/zip.c" ] && EXTRA="-I${MINIZ:-/tmp/miniz} ${MINIZ:-/tmp/miniz}/miniz.c"
${CC:-cc} -g -O1 -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -Wno-missing-field-initializers -Wno-format-truncation \
    ${SAN--fsanitize=address,undefined -fno-sanitize-recover=undefined} -DAPP_TEST=1 '-DCARD="card"' -D_GNU_SOURCE -include "$TOP/tools/tests/apps/host.h" \
    -I"$TOP/extras/kit/include" -I"$TOP/extras/apps-common/include" -I"$APP/main" \
    "$TOP"/tools/tests/apps/host.c "$TOP"/extras/apps-common/{ui,card,plat_test}.c "$APP"/main/*.c $EXTRA "$WORK"/*.o -lm -o "$OUT"
