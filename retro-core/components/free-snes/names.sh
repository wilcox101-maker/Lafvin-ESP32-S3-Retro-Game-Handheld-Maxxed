#!/bin/bash
# Writes src/names.h: every global name of the core gets "lake_" in front, since the other emulators in the same app
# have a cpu_reset and a ppu_init too. Run it after adding a function: ./names.sh (needs gcc and nm on a PC)
cd "$(dirname "$0")"; T=$(mktemp -d); echo > src/names.h
for f in src/*.c snes_core.c; do gcc -std=gnu11 -w -include src/kit.h -c "$f" -o "$T/$(basename "$f" .c).o" || exit 1; done
(echo "// Made by names.sh"; echo "#pragma once"; nm -g --defined-only "$T"/*.o | awk 'NF == 3 {print $3}' | grep -v "^snes_core_" | sort -u | sed 's/.*/#define & lake_&/') > "$T/names"
cat "$T/names" > src/names.h; wc -l src/names.h
