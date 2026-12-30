#!/bin/bash
# Save keeper on the PC, with the power gone after every single change to the card in turn. Whatever happens, every byte
# that a game had saved must still be there: in its save, or in a finished backup.
#   cut.sh <work folder>
set -e
HERE=$(cd "$(dirname "$0")" && pwd); mkdir -p "$1"; cd "$1"
cat > cut.c <<'C'
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
static int count;
static void step(void) { static int at = -1; if (at < 0) at = getenv("CUT") ? atoi(getenv("CUT")) : 0; if (at && ++count >= at) _exit(99); }
#define REAL(name) __typeof__(name) *real = dlsym(RTLD_NEXT, #name)
int rename(const char *a, const char *b) { REAL(rename); step(); return real(a, b); }
int remove(const char *a) { REAL(remove); step(); return real(a); }
int rmdir(const char *a) { REAL(rmdir); step(); return real(a); }
int mkdir(const char *a, mode_t m) { REAL(mkdir); step(); return real(a, m); }
FILE *fopen(const char *a, const char *m) { REAL(fopen); if (*m == 'w') step(); return real(a, m); }
size_t fwrite(const void *d, size_t s, size_t n, FILE *f) { REAL(fwrite); if (f != stdout && f != stderr) { step(); size_t r = real(d, s, n, f); fflush(f); return r; } return real(d, s, n, f); }
C
cc -shared -fPIC -o cut.so cut.c -ldl
SAN= "$HERE/../build.sh" save-keeper "$PWD/app"
cat > check.py <<'P'
# Every file of the save as it was must still exist whole, in the saves or in a finished backup of the same game
import os, re, sys
def tree(top):
    return {os.path.relpath(os.path.join(d, f), top): open(os.path.join(d, f), "rb").read() for d, _, fs in os.walk(top) for f in fs}
before, now = tree(sys.argv[1]), tree(sys.argv[2])
kept = set()
for path, data in now.items():
    m = re.fullmatch(r"backups/(.*)/[^/]+/backup-\d+/([^/]+)", path)
    kept.add((m[1] + "/" + m[2] if m else path[6:] if path.startswith("saves/") else path, data))
lost = [p for p, d in before.items() if p.startswith("saves/") and not p.endswith(".new") and (p[6:], d) not in kept]
old = [p for p in before if re.search(r"/backup-\d+/", p) and now.get(p) != before[p]]
sys.exit("LOST: %s" % (lost + old) if lost or old else 0)
P
# A game with a backup that differs from its save; put the backup back, which keeps the present save first
rm -rf base; mkdir -p "base/test" "base/retro-go/config" "base/retro-go/saves/nes" "base/retro-go/backups/nes/Moon.nes/backup-001"
B="base/retro-go/backups/nes/Moon.nes/backup-001"
for f in Moon.nes.sav Moon.nes-1.sav Moon.nes.sram; do head -c 20000 /dev/urandom > "base/retro-go/saves/nes/$f"; head -c 20000 /dev/urandom > "$B/$f"; done
echo "time=1798000000" > "$B/info.txt"
printf 'wait 200\npress DOWN\npress A\npress DOWN\npress A\npress A\npress UP\npress A\nwait 100\nshot done\npress B\npress B\n' > base/test/keys.txt
n=0
while true; do
    n=$((n + 1)); rm -rf card; cp -r base card
    CODE=0; CUT=$n LD_PRELOAD=$PWD/cut.so ./app > log.txt 2>&1 || CODE=$?
    python3 check.py base/retro-go card/retro-go || { echo "FAILED at cut $n"; exit 1; }
    [ $CODE = 99 ] || break
    # and the next start must clear up and work: once more without a cut
    ./app > log2.txt 2>&1 || { tail -5 log2.txt; echo "FAILED after cut $n"; exit 1; }
    python3 check.py base/retro-go card/retro-go || { echo "FAILED after cut $n"; exit 1; }
done
for f in Moon.nes.sav Moon.nes-1.sav Moon.nes.sram; do cmp "$B/$f" "card/retro-go/saves/nes/$f"; done
[ $CODE = 0 ] && [ $n -gt 20 ] && echo "$((n - 1)) power cuts, nothing lost; the backup is back"
