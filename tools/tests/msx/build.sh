#!/bin/bash
# Builds the kit's MSX for a PC: tools/tests/msx/build.sh, then /tmp/msx-test/run and /tmp/msx-test/check.
set -e
cd "$(dirname "$0")"
O=${OUT:-/tmp/msx-test}; mkdir -p "$O"
M=../../../fmsx/components/msx
for t in run check; do
    [ ! -f $t.c ] || gcc -g -Wall ${CFLAGS:--O2} -I$M $t.c $M/*.c -o "$O/$t"
done
