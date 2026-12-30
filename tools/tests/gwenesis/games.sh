#!/bin/bash
# Plays Mega Drive games with the new processors and with the old ones, and compares picture, sound and memory over
# all frames. The old ones first get the changes that the new ones have on purpose (corrected_z80.py and
# corrected_68k.py), so a game that still differs shows a fault. Half way each saves, and the other loads that.
#   tools/tests/gwenesis/games.sh <frames> <game file>...     free games: github.com/retrobrews/md-games
. "$(dirname "$0")/build.sh"; export O=${OUT:-/tmp/gwenesis-test}; mkdir -p "$O"; T=$R/tools/tests/gwenesis
export frames=$1; shift
rm -rf "$O/z80" "$O/68k" "$O/tree"; python3 "$T/corrected_z80.py" "$G/src/cpus/Z80" "$O/z80" || exit 1
python3 "$T/corrected_68k.py" "$G/src/cpus/M68K" "$O/68k" || exit 1
MD_OLD_Z80=1 MD_OLD_68K=1 Z80=$O/z80 K68=$O/68k build "$O/old" "$T/run_game.c" || exit 1
# The old Z80 keeps two undocumented flag bits at 0; the new one is compared with them at 0 too
mkdir -p "$O/tree/gwenesis/components" "$O/tree/retro-core/components"
cp -r "$G" "$O/tree/gwenesis/components/"; cp -r "$R/retro-core/components/arcade" "$O/tree/retro-core/components/"
sed -i 's/^#define XF 0x08/#define XF 0/; s/^#define YF 0x20/#define YF 0/' "$O/tree/retro-core/components/arcade/z80.c"
G=$O/tree/gwenesis/components/gwenesis build "$O/new" "$T/run_game.c" || exit 1
one() {
    local t half=$((frames / 2)) a b x y; t=$(mktemp -d)
    play() { timeout 300 "$O/$1" "$2" "$frames" "${@:3}" 2>/dev/null | tail -1; }
    a=$(play old "$1") b=$(play new "$1")
    play old "$1" -w "$t/old" $half > "$t/1"; play new "$1" -w "$t/new" $half > "$t/2"
    x=$(play new "$1" -r "$t/old" $half) y=$(play old "$1" -r "$t/new" $half)
    r="same"; [ -n "$a" ] && [ "$a" = "$b" ] || r="DIFFERENT ($a, $b)"
    s="saves load both ways"; [ -n "$x" ] && [ "$x" = "$y" ] || s="SAVES DIFFER"
    echo "$r, $s: $(basename "$1")"; rm -r "$t"
}
export -f one
printf '%s\0' "$@" | xargs -0 -P "$(nproc)" -I{} bash -c 'one "{}"' | tee "$O/games.txt" | grep -av "^same, saves load"
n=$(grep -ac "^same, saves load" "$O/games.txt"); echo "$n of $# games the same"
[ "$n" = $# ]
