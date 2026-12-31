#!/bin/sh
# Every long question must be seen whole, with its answers, in every font: see test_dialogs.c. Needs gcc and SDL2. DUMP=folder writes pictures.
set -e
cd "$(dirname "$0")/../.."
out=${TMPDIR:-/tmp}/test_dialogs; mkdir -p "$out"
python3 tools/tests/dialog_texts.py > "$out/texts.inc"
# The SNES's buttons, and the message about them
flags="-DRG_TARGET_SDL2 -DRETRO_GO -DCJSON_HIDE_SYMBOLS -DSDL_MAIN_HANDLED=1 $(sdl2-config --cflags) -Icomponents/retro-go"
gcc -w $flags -DRG_BUILD_INFO='"test"' tools/tests/test_snes_buttons.c -o "$out/test_snes_buttons"
"$out/test_snes_buttons"
"$out/test_snes_buttons" texts >> "$out/texts.inc"
sources=$(ls components/retro-go/*.c | grep -v -e '/rg_gui\.c$' -e '/rg_signature\.c$')
gcc -O1 -w -DRG_TARGET_SDL2 -DRETRO_GO -DCJSON_HIDE_SYMBOLS -DSDL_MAIN_HANDLED=1 -DRG_BUILD_INFO='"test"' $(sdl2-config --cflags) \
    -I"$out" -Icomponents/retro-go -Icomponents/retro-go/libs/cJSON -Icomponents/retro-go/libs/lodepng -Icomponents/retro-go/libs/miniz \
    tools/tests/test_dialogs.c $sources components/retro-go/drivers/audio/*.c components/retro-go/fonts/*.c \
    components/retro-go/libs/cJSON/*.c components/retro-go/libs/lodepng/*.c components/retro-go/libs/miniz/*.c \
    $(sdl2-config --libs) -lm -Wl,--unresolved-symbols=ignore-all -o "$out/test_dialogs"
"$out/test_dialogs"
gcc -O1 -w -DRG_TARGET_SDL2 -DRETRO_GO -DCJSON_HIDE_SYMBOLS -DSDL_MAIN_HANDLED=1 -DRG_BUILD_INFO='"test"' $(sdl2-config --cflags) \
    -Icomponents/retro-go -Icomponents/retro-go/libs/cJSON -Icomponents/retro-go/libs/lodepng -Icomponents/retro-go/libs/miniz \
    tools/tests/test_wifi_wait.c $sources components/retro-go/drivers/audio/*.c components/retro-go/fonts/*.c \
    components/retro-go/libs/cJSON/*.c components/retro-go/libs/lodepng/*.c components/retro-go/libs/miniz/*.c \
    $(sdl2-config --libs) -lm -Wl,--unresolved-symbols=ignore-all -o "$out/test_wifi_wait"
"$out/test_wifi_wait"
