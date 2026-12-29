#!/bin/bash
# Builds Gwenesis on a PC and runs the checks that need no game files.
#   tools/tests/gwenesis/run.sh
set -e
R=$(realpath "$(dirname "$0")/../../.."); G=$R/gwenesis/components/gwenesis; O=${OUT:-/tmp/gwenesis-test}
mkdir -p "$O"
I=(); for d in . src/{bus,cpus/M68K,cpus/Z80,io,savestate,sound,vdp}; do I+=(-I"$G/$d"); done
gcc -O2 -g -w -DRETRO_GO -DMD_OLD_Z80=1 "${I[@]}" "$R/tools/tests/gwenesis/test_reset.c" \
    "$G"/src/{bus,io,savestate,sound,vdp,cpus/M68K}/*.c "$G/src/cpus/Z80/Z80.c" -lm -o "$O/reset"
"$O/reset" > "$O/reset.txt" && r=0 || r=1
grep -a want "$O/reset.txt"
exit $r
