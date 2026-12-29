#!/bin/bash
# Builds Gwenesis on a PC and runs the checks that need no game files.
#   tools/tests/gwenesis/run.sh        MD_OLD_Z80=1 in front: with the old Z80
R=$(realpath "$(dirname "$0")/../../.."); G=$R/gwenesis/components/gwenesis; O=${OUT:-/tmp/gwenesis-test}
mkdir -p "$O"
I=(); for d in . src/{bus,cpus/M68K,cpus/Z80,io,savestate,sound,vdp}; do I+=(-I"$G/$d"); done
Z=(); [ "$MD_OLD_Z80" = 1 ] && Z=(-DMD_OLD_Z80=1 "$G/src/cpus/Z80/Z80.c")
for t in reset saves; do
    gcc -O2 -g -w -DRETRO_GO "${I[@]}" "$R/tools/tests/gwenesis/test_$t.c" \
        "$G"/src/{bus,io,savestate,sound,vdp,cpus/M68K}/*.c "${Z[@]}" -lm -o "$O/$t" || exit 1
done
bad=0
"$O/reset" > "$O/reset.txt" || bad=1
grep -a want "$O/reset.txt"
a=$("$O/saves" w "$O/state" | tail -1); b=$("$O/saves" r "$O/state" | tail -1)
echo "saved while playing: $a, loaded by another run: $b"
[ -n "$a" ] && [ "$a" = "$b" ] || bad=1
exit $bad
