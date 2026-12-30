#!/bin/bash
# Builds and runs test_synth.c. Needs gcc and SDL2's development files (for Retro-Go's headers).
set -e
cd "$(dirname "$0")/../../.."
T=gwenesis/components/femto8
OUT=$(mktemp -d); trap 'rm -rf "$OUT"' EXIT
cat > "$OUT/lock.c" <<'EOF'
#include <rg_system.h>
rg_mutex_t *rg_mutex_create(void) { return (void *)1; }
bool rg_mutex_give(rg_mutex_t *mutex) { return true; }
bool rg_mutex_take(rg_mutex_t *mutex, int timeoutMS) { return true; }
EOF
gcc -g -O1 -Wall -fsanitize=address,undefined -DRETRO_GO -DRG_TARGET_SDL2 $(sdl2-config --cflags) -Icomponents/retro-go \
    -I$T/port -I$T/src -include $T/port/p8_prefix.h tools/tests/pico8/test_synth.c $T/port/p8_synth.c "$OUT/lock.c" -lm -o "$OUT/test"
"$OUT/test"
