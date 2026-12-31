#!/bin/bash
# Builds the check on a PC into $OUT (/tmp/snes-test); CFLAGS from outside
# (CFLAGS="-O1 -fsanitize=thread" finds data that two threads touch at once). Then: /tmp/snes-test/check <game.sfc>
# The core goes through a library, as in the kit's build: the linker then takes only the files it misses something from.
cd "$(dirname "$0")"; S=../../../retro-core/components/free-snes; O=${OUT:-/tmp/snes-test}; rm -rf "$O/o"; mkdir -p "$O/o"
F="${CFLAGS:--O2} -g -w -std=gnu11 -include $S/src/kit.h -I$S"
for f in $S/snes_core.c $S/src/*.c; do gcc $F -c "$f" -o "$O/o/$(basename "$f").o" & done; wait
# On the kit an atomic_flag is no lock (src/snes.c, apu_lock); a PC can't show that, so nobody may use one
grep -n "atomic_flag_" $S/*.c $S/src/*.[ch] && exit 1
# A function without a declaration would lose half of a pointer on a PC
gcc -fsyntax-only -std=gnu11 -Wimplicit-function-declaration -include $S/src/kit.h -I$S $S/snes_core.c $S/src/*.c 2>&1 | grep "implicit declaration" && exit 1
rm -f "$O/libsnes.a"; ar rcs "$O/libsnes.a" "$O"/o/*.o && gcc $F check.c "$O/libsnes.a" -lm -pthread -o "$O/check"
# The same with a short list between the game and the drawing (picture.c), which is full all the time: the same numbers
gcc $F -DPIC_LIST_WORDS=256 check.c $S/src/picture.c "$O/libsnes.a" -lm -pthread -o "$O/check-short"

# The sound chip in batches against one sample at a time: see dsp.c
for n in 32 1; do gcc $F -DDSP_BATCH=$n dsp.c $S/src/dsp.c $S/src/apu.c $S/src/spc.c "$O/libsnes.a" -lm -pthread -o "$O/dsp$n" && "$O/dsp$n" > "$O/dsp$n.txt" || exit 1; done
cmp "$O/dsp32.txt" "$O/dsp1.txt" && echo "sound in batches: the same, $(sort -u -k2 "$O/dsp1.txt" | wc -l) random tunes"

# The sound program's waiting loops skipped against run: see spc.c
for n in 1 0; do gcc $F -DAPU_IDLE_SKIP=$n spc.c $S/src/dsp.c $S/src/spc.c "$O/libsnes.a" -lm -pthread -o "$O/spc$n" && "$O/spc$n" > "$O/spc$n.txt" 2> "$O/spc$n.count" || exit 1; done
cmp "$O/spc1.txt" "$O/spc0.txt" && echo "waiting loops skipped: the same, $(sort -u -k2 "$O/spc0.txt" | wc -l) random programs, $(cat "$O/spc1.count") instructions instead of $(cat "$O/spc0.count")"
