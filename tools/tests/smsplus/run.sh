#!/bin/bash
# Compares SMS Plus's two Z80 cores (see test_z80_same.c) and runs CP/M test programs on the new one.
#   tools/tests/smsplus/run.sh [zexall.cim ...]
set -e
cd "$(dirname "$0")/../../.."
O=${OUT:-/tmp/z80-same}; S=retro-core/components/smsplus
mkdir -p "$O"
F="-O2 -g -w -shared -fPIC -Itools/tests/smsplus -I$S/cpu"
python3 tools/tests/smsplus/corrected.py $S/cpu/z80.c "$O/z80_corrected.c"
gcc $F -DSMS_OLD_Z80=1 "$O/z80_corrected.c" -o "$O/old.so"
gcc $F -DSMS_OLD_Z80=0 -DZ80_TABLES= $S/cpu/z80_gpl.c -o "$O/new.so"
gcc -O2 -w -I$S/cpu tools/tests/smsplus/test_z80_same.c -o "$O/test" -ldl
"$O/test" "$O/old.so" "$O/new.so"
for p in "$@"; do "$O/test" "$O/old.so" "$O/new.so" "$(realpath "$p")"; done
