# Sourced: build <output> <test.c> [flags]. Compiles Gwenesis for a PC with the processors the kit would get.
# MD_OLD_Z80=1 and MD_OLD_68K=1 take the old ones; K68 and Z80 name other folders for them.
R=$(realpath "$(dirname "${BASH_SOURCE[0]}")/../../.."); G=${GW:-$R/gwenesis/components/gwenesis}
build() {
    local k=${K68:-$G/src/cpus/m68000} z=${Z80:-$G/src/cpus/Z80} d I Z=()
    [ "$MD_OLD_68K" = 1 ] && k=${K68:-$G/src/cpus/M68K}
    I=(-I"$k" -I"$z"); for d in . src/{bus,io,savestate,sound,vdp}; do I+=(-I"$G/$d"); done
    [ "$MD_OLD_Z80" = 1 ] && Z=(-DMD_OLD_Z80=1 "$z/Z80.c")
    gcc -O2 -g -w -DRETRO_GO "${I[@]}" "${@:3}" "$2" "$G"/src/{bus,io,savestate,sound,vdp}/*.c "$k"/*.c "${Z[@]}" \
        -lm -o "$1"
}
