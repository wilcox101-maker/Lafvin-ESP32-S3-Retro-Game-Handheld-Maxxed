#!/bin/bash
# Builds the PICO-8 player for a PC (Retro-Go's SDL2 target): the kit's own port, sound, menus and
# engine files. Needs gcc and SDL2's development files.
#   tools/tests/pico8/build_pc.sh <empty build folder>
# Two programs come out: <folder>/pico8 <cart> plays a cart in a window; <folder>/pico8-test <cart>
# runs a cart that ends by itself, for run_regression.sh.
set -e
OUT=$(realpath -m "$1")
cd "$(dirname "$0")/../../.."
T=gwenesis/components/femto8
RG=components/retro-go
mkdir -p "$OUT/rg" "$OUT/p8" "$OUT/sd/roms/pico8" "$OUT/sd/retro-go/config" "$OUT/sd/retro-go/saves"
FLAGS="-g -O1 -fsanitize=address,undefined -fno-sanitize=shift,alignment -DRETRO_GO -DRG_TARGET_SDL2"
# Retro-Go's PC tasks wait on plain variables, which only works without optimisation (-O0)
RGFLAGS="$FLAGS -O0 -w -DCJSON_HIDE_SYMBOLS -DRG_BUILD_INFO=\"SDL2\" -I$RG -I$RG/libs/cJSON -I$RG/libs/lodepng -I$RG/libs/miniz"
printf '%s\0' $RG/*.c $RG/drivers/audio/*.c $RG/fonts/*.c $RG/libs/cJSON/*.c $RG/libs/lodepng/*.c $RG/libs/miniz/*.c |
    xargs -0 -P"$(nproc)" -I{} sh -c 'gcc '"$(printf '%s ' $RGFLAGS | sed 's/"SDL2"/\\"SDL2\\"/')"' $(sdl2-config --cflags) -c {} -o '"$OUT"'/rg/$(echo {} | tr / _).o'
P8="$FLAGS -Wall -Wno-unused-function -Wno-format-truncation -DNDEBUG -I$T/port -I$T/src -I$T/src/lua -I$T/src/lexaloffle -I$T/src/data -I$RG -I$RG/libs/lodepng -include $T/port/p8_prefix.h"
printf '%s\0' $T/src/*.c $T/src/lua/*.c $T/src/lexaloffle/*.c $T/port/*.c |
    xargs -0 -P"$(nproc)" -I{} sh -c 'gcc '"$P8"' -c {} -o '"$OUT"'/p8/$(basename {}).o'
gcc $P8 $(sdl2-config --cflags) -c tools/tests/pico8/pc_main.c -o "$OUT/pc_main.o"
gcc $FLAGS -no-pie "$OUT"/pc_main.o "$OUT"/rg/*.o "$OUT"/p8/*.o $(sdl2-config --libs) -lm -o "$OUT/pico8"
gcc $P8 -DP8_TEST_EXIT -c $T/port/p8_app.c -o "$OUT/p8_app_test.o"
gcc $FLAGS -no-pie "$OUT"/pc_main.o "$OUT"/rg/*.o $(ls "$OUT"/p8/*.o | grep -v p8_app.c.o) "$OUT/p8_app_test.o" $(sdl2-config --libs) -lm -o "$OUT/pico8-test"
