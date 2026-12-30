#!/bin/bash
# Runs the Mega Drive's 68000 against the public 68000 test data (180 MB, MIT licence), one instruction at a time.
#   tools/tests/gwenesis/m68000.sh [folder with the data]
. "$(dirname "$0")/build.sh"; O=${OUT:-/tmp/gwenesis-test}; mkdir -p "$O"; T=$R/tools/tests/gwenesis
data=${1:-$O/m68000}
if [ ! -d "$data/v1" ]; then
    git init -q "$data" && git -C "$data" fetch -q --depth 1 https://github.com/SingleStepTests/m68000 \
        64b253116a3de04aaac4346c43680960dc9b67e5 && git -C "$data" checkout -q FETCH_HEAD || exit 1
fi
gcc -O1 -g -w -DM68K_NO_SAVES -DM68K_BUS_HEADER='"m68k_flat_bus.h"' -I"$T" -I"$G/src/cpus/m68000" \
    "$T/test_68000.c" "$G/src/cpus/m68000/m68kcpu.c" -o "$O/test_68000" || exit 1
"$O/test_68000" "$data"/v1/*.bin
