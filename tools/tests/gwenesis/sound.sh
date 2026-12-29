#!/bin/bash
# Checks the way of the Mega Drive's sound to the speaker on a PC.
#   tools/tests/gwenesis/sound.sh
R=$(realpath "$(dirname "$0")/../../.."); G=$R/gwenesis/components/gwenesis/src; O=${OUT:-/tmp/gwenesis-test}; mkdir -p "$O"
gcc -O2 -g -w -fsanitize=address,undefined -I"$R/gwenesis/main" -I"$G/sound" -I"$G/bus" -I"$G/savestate" -I"$G/vdp" -I"$G/io" \
    "$R/tools/tests/gwenesis/test_sound.c" "$G/sound/gwenesis_sn76489.c" -lm -o "$O/sound" && "$O/sound"
