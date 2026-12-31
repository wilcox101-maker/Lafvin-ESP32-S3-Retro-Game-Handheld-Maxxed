#!/bin/bash
# Builds the kit's VIC-20 for a PC: tools/tests/vic20/build.sh, then /tmp/vic20-test/run and /tmp/vic20-test/check.
set -e
cd "$(dirname "$0")"
O=${OUT:-/tmp/vic20-test}; mkdir -p "$O"
F=../../../fmsx/components
for t in run check; do
    [ $t = run ] || CFLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined" # Finds what a PC forgives
    gcc -g -Wall ${CFLAGS:--O2} -I$F/vic20 $t.c $F/vic20/*.c -lm -o "$O/$t"
done
