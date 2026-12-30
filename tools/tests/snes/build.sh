#!/bin/bash
# Builds the check on a PC into $OUT (/tmp/snes-test); CFLAGS from outside. Then: /tmp/snes-test/check <game.sfc>
# The core goes through a library, as in the kit's build: the linker then takes only the files it misses something from.
cd "$(dirname "$0")"; S=../../../retro-core/components/free-snes; O=${OUT:-/tmp/snes-test}; rm -rf "$O/o"; mkdir -p "$O/o"
F="${CFLAGS:--O2} -g -w -std=gnu11 -include $S/src/kit.h -I$S"
for f in $S/snes_core.c $S/src/*.c; do gcc $F -c "$f" -o "$O/o/$(basename "$f").o" & done; wait
# On the kit an atomic_flag is no lock (src/snes.c, apu_lock); a PC can't show that, so nobody may use one
grep -n "atomic_flag_" $S/*.c $S/src/*.[ch] && exit 1
# A function without a declaration would lose half of a pointer on a PC
gcc -fsyntax-only -std=gnu11 -Wimplicit-function-declaration -include $S/src/kit.h -I$S $S/snes_core.c $S/src/*.c 2>&1 | grep "implicit declaration" && exit 1
rm -f "$O/libsnes.a"; ar rcs "$O/libsnes.a" "$O"/o/*.o && gcc $F check.c "$O/libsnes.a" -lm -pthread -o "$O/check"
