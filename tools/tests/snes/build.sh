#!/bin/bash
# Builds the check on a PC into $OUT (/tmp/snes-test); CFLAGS from outside. Then: /tmp/snes-test/check <game.sfc>
cd "$(dirname "$0")"; S=../../../retro-core/components/free-snes; O=${OUT:-/tmp/snes-test}; mkdir -p "$O"
gcc ${CFLAGS:--O2} -g -w -std=gnu11 -include $S/src/kit.h -I$S check.c $S/snes_core.c $S/src/*.c -lm -pthread -o "$O/check"
