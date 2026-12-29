#!/bin/bash
# Builds Tyrian for a PC window (Retro-Go's SDL2 target): the kit's own port, menus and engine
# files, without Doom. Needs gcc and SDL2's development files.
#   tools/tests/tyrian/build_pc.sh <empty build folder>
# Then put the Tyrian 2.1 data files in <folder>/sd/roms/tyrian and run ./tyrian in that folder.
set -e
OUT=$(realpath -m "$1")
cd "$(dirname "$0")/../../.."
T=prboom-go/components/opentyrian
RG=components/retro-go
mkdir -p "$OUT/rg" "$OUT/ot" "$OUT/sd/roms/tyrian" "$OUT/sd/retro-go/config" "$OUT/sd/retro-go/saves"
FLAGS="-g -O1 -fsanitize=address,undefined -fno-sanitize-recover=bounds -DRETRO_GO -DRG_TARGET_SDL2"
# Retro-Go's PC tasks wait on plain variables, which only works without optimisation (-O0)
RGFLAGS="$FLAGS -O0 -w -DCJSON_HIDE_SYMBOLS -DRG_BUILD_INFO=\"SDL2\" -I$RG -I$RG/libs/cJSON -I$RG/libs/lodepng -I$RG/libs/miniz"
printf '%s\0' $RG/*.c $RG/drivers/audio/*.c $RG/fonts/*.c $RG/libs/cJSON/*.c $RG/libs/lodepng/*.c $RG/libs/miniz/*.c |
    xargs -0 -P"$(nproc)" -I{} sh -c 'gcc '"$(printf '%s ' $RGFLAGS | sed 's/"SDL2"/\\"SDL2\\"/')"' $(sdl2-config --cflags) -c {} -o '"$OUT"'/rg/$(echo {} | tr / _).o'
printf '%s\0' $T/src/*.c $T/port/*.c |
    xargs -0 -P"$(nproc)" -I{} sh -c 'gcc '"$FLAGS"' -DNDEBUG -DRG_BUILD_INFO=0 -I'$T/port' -I'$T/src' -I'$RG' -Iprboom-go/components/prboom -include '$T/port/tyr_prefix.h' -c {} -o '"$OUT"'/ot/$(basename {}).o'
gcc $FLAGS -w -c prboom-go/components/prboom/dbopl.c -o "$OUT/ot/dbopl.o"
gcc $FLAGS -w $(sdl2-config --cflags) -I$RG -I$T/port -c tools/tests/tyrian/pc_main.c -o "$OUT/pc_main.o"
gcc $FLAGS -no-pie "$OUT"/pc_main.o "$OUT"/rg/*.o "$OUT"/ot/*.o $(sdl2-config --libs) -lm -lstdc++ -o "$OUT/tyrian"
