#!/bin/bash
# Builds Gwenesis on a PC and runs the checks that need no game files.
#   tools/tests/gwenesis/run.sh        MD_OLD_Z80=1 or MD_OLD_68K=1 in front: with the old processors
. "$(dirname "$0")/build.sh"; O=${OUT:-/tmp/gwenesis-test}; mkdir -p "$O"
bad=0
python3 "$R/tools/lafvin/musashi/make_ops.py" --check || bad=1
for t in reset saves; do build "$O/$t" "$R/tools/tests/gwenesis/test_$t.c" || exit 1; done
"$O/reset" > "$O/reset.txt" || bad=1
grep -a want "$O/reset.txt"
a=$("$O/saves" w "$O/state" | tail -1); b=$("$O/saves" r "$O/state" | tail -1)
echo "saved while playing: $a, loaded by another run: $b"
[ -n "$a" ] && [ "$a" = "$b" ] || bad=1
exit $bad
