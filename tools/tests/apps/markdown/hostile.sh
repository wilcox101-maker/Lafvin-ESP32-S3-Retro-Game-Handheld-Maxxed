#!/bin/bash
# The Markdown app's own code against broken, huge and hostile files, see hostile.c: hostile.sh <work folder> [random files]
set -e
HERE=$(cd "$(dirname "$0")" && pwd); TOP=$(cd "$HERE/../../../.." && pwd); M=$TOP/extras/markdown/main; mkdir -p "$1"; cd "$1"
rm -rf files; python3 "$HERE/hostile.py" "$PWD/files" "${2:-800}"
( cd "$TOP/extras/apps-common/fonts" && for f in *.fnt; do ld -r -b binary -z noexecstack -o "$OLDPWD/$f.o" "$f"; done )
W="-Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc -Wl,--wrap=free"
${CC:-cc} -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -DNO_MAIN '-DCARD="card"' -D_GNU_SOURCE -include "$TOP/tools/tests/apps/host.h" \
    -I"$TOP/extras/kit/include" -I"$TOP/extras/apps-common/include" -I"$M" "$HERE/hostile.c" "$TOP/tools/tests/apps/host.c" "$TOP"/extras/apps-common/{ui,card}.c \
    "$M"/{edit,note,typing,words,word_list,md4c,entity}.c ./*.fnt.o $W -o hostile
# In as many parts as the computer has processors, each with a card of its own
P=$(nproc); rm -rf part-*; FAILED=
for p in $(seq "$P"); do
    mkdir -p part-$p/card/notes part-$p/card/retro-go/app-data part-$p/card/retro-go/config
    ( cd part-$p && ls ../files/*.md | awk "NR % $P == $p - 1" | xargs ../hostile > log.txt 2>&1 && touch done ) &
done
wait
for p in $(seq "$P"); do [ -e part-$p/done ] || { echo "FAILED in part $p"; tail -30 part-$p/log.txt; FAILED=1; }; done
[ -z "$FAILED" ]
cat part-*/log.txt | grep -vE "^random|all files done" | sort
echo "$(ls files | wc -l) files, no crash, nothing lost"
