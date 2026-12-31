#!/bin/bash
# Builds the kit's ZX Spectrum for a PC: tools/tests/zx/build.sh, then /tmp/zx-test/run and /tmp/zx-test/check.
set -e
cd "$(dirname "$0")"
O=${OUT:-/tmp/zx-test}; mkdir -p "$O"
F=../../../fmsx/components
for t in run check; do
    [ $t = run ] || CFLAGS="-O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined" # Finds what a PC forgives
    gcc -g -Wall ${CFLAGS:--O2} -I$F/zx $t.c $F/zx/*.c $F/msx/shared.c -o "$O/$t"
done
