#!/bin/bash
# Plays each game with the new Z80 core and with the old one, and compares picture, sound and memory of every frame:
# with the old core as corrected.py leaves it everything must be the same, also after a save made by one core and
# loaded by the other. The old core as it was is run too, to see whether its mistakes showed in this game.
#   tools/tests/smsplus/games.sh <game.sms|game.gg|game.sg|game.col> ...
# FRAMES=n length (3600 = one minute); COLECO_BIOS=<your coleco.rom> for .col games; PICTURES=1 keeps the last picture
R=$(realpath "$(dirname "$0")/../../.."); O=${OUT:-/tmp/z80-same}; N=${FRAMES:-3600}
rm -rf "$O/src"; mkdir -p "$O/src"
cp -r "$R"/retro-core/components/{smsplus,arcade} "$R/tools/tests/smsplus/run_game.c" "$O/src/"
sed -i 's/ long int/ int/' "$O/src/smsplus/shared.h"  # uint32 has to be 32 bits on a 64-bit PC too
old=$O/src/smsplus/cpu/z80.c
for v in was 1 0; do
    [ $v = 1 ] && { mv "$old" "$O/was.c"; python3 "$R/tools/tests/smsplus/corrected.py" "$O/was.c" "$old" || exit 1; }
    (cd "$O/src" && gcc -O2 -g -w -DSMS_OLD_Z80=${v/was/1} -DZ80_TABLES= -Ismsplus -Ismsplus/cpu -Ismsplus/sound run_game.c \
        smsplus/*.c smsplus/*/*.c -lm -o "$O/game$v") || exit 1
done
bad=0
for g in "$@"; do
    c=0; b=()
    case "$g" in *.sg) c=5;; *.col) c=6; b=(-b "$COLECO_BIOS");; esac
    p=(); [ -n "$PICTURES" ] && p=(-p "$O/$(basename "$g").ppm")
    run() { "$O/game$1" "$g" $c "$N" "${b[@]}" "${@:2}" 2>>"$O/times.txt" | tail -1; }
    old=$(run 1); new=$(run 0 "${p[@]}")
    old2=$(run 1 -w "$O/old.sav" $((N / 2))); new2=$(run 0 -w "$O/new.sav" $((N / 2)))
    oldnew=$(run 0 -r "$O/old.sav" $((N / 2))); oldold=$(run 1 -r "$O/old.sav" $((N / 2)))
    newold=$(run 1 -r "$O/new.sav" $((N / 2)))
    s=same; [ "$old" = "$new" ] && [ "$old2" = "$new2" ] || s=DIFFERENT
    l="saves same"; cmp -s "$O/old.sav" "$O/new.sav" || l="save files differ"
    x="load same"; [ "$oldold" = "$oldnew" ] && [ "$newold" = "$oldnew" ] || x="load DIFFERENT"
    was=$(run was); w="old core as it was: "
    if [ "$was" = "$new" ]; then w+=same; elif [ "${was% *}" = "${new% *}" ]; then w+="same picture and sound"; else
        w+="differs from frame $(diff <("$O/gamewas" "$g" $c "$N" "${b[@]}" -v 2>&1 | cut -d' ' -f1,2) \
            <("$O/game0" "$g" $c "$N" "${b[@]}" -v 2>&1 | cut -d' ' -f1,2) | sed -n '2s/< \([0-9]*\).*/\1/p')"; fi
    echo "$(basename "$g"): $N frames $s (${new/ /-}), $l, $x; $w"
    [ "$s$x" = "sameload same" ] || bad=1
done
exit $bad
