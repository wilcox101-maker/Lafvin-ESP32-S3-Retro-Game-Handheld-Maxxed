#!/bin/bash
# The Markdown app on the PC, with the power gone after every single change to the card in turn: a note that is being
# saved must be there afterwards, whole, as it was before or as it was typed.   cut.sh <work folder>
set -e
HERE=$(cd "$(dirname "$0")" && pwd); mkdir -p "$1"; cd "$1"
sed -n '/^cat > cut.c/,/^C$/p' "$HERE/../save-keeper/cut.sh" | sed '1d;$d' > cut.c # the same way to pull the plug
cc -shared -fPIC -o cut.so cut.c -ldl
SAN= "$HERE/../build.sh" markdown "$PWD/app"
python3 - <<'P'
import os
os.makedirs("base/notes", exist_ok=True); os.makedirs("base/test", exist_ok=True); os.makedirs("base/retro-go/config", exist_ok=True); os.makedirs("base/retro-go/app-data", exist_ok=True)
old = "".join("Line %d of a note that is long enough to be cut.\r\n" % i for i in range(400))
open("base/notes/long.md", "w", newline="").write(old)
open("base/retro-go/app-data/markdown.txt", "w").write("tiles=1\n")
open("old", "w", newline="").write(old); open("new", "w", newline="").write("Ab" + old)
P
# Open the only note, type "ab" at its start, wait for the draft, save
printf 'wait 200\npress A\npress A\npress UP\npress UP\npress UP\npress LEFT\nwait 4000\npress MENU\npress A\nwait 100\nshot done\n' > base/test/keys.txt
# Afterwards: throw a draft away if there is one, then only look
printf 'wait 200\nshot start\n' > look.txt
n=0; olds=0; news=0; drafts=0
while true; do
    n=$((n + 1)); rm -rf card; cp -r base card
    CODE=0; CUT=$n LD_PRELOAD=$PWD/cut.so ./app > log.txt 2>&1 || CODE=$?
    [ ! -e card/retro-go/app-data/markdown-draft.txt ] || { drafts=$((drafts + 1)); grep -q "^AbLine 0" card/retro-go/app-data/markdown-draft.txt || { echo "FAILED: draft, cut $n"; exit 1; }; }
    rm -f card/retro-go/app-data/markdown-draft.txt*
    cp look.txt card/test/keys.txt; ./app > log2.txt 2>&1 || { tail -5 log2.txt; echo "FAILED after cut $n"; exit 1; }
    if cmp -s card/notes/long.md old; then olds=$((olds + 1)); elif cmp -s card/notes/long.md new; then news=$((news + 1)); else echo "LOST at cut $n"; ls -l card/notes; exit 1; fi
    [ $CODE = 99 ] || break
done
[ $CODE = 0 ] && [ $olds -gt 0 ] && [ $news -gt 1 ] && echo "$((n - 1)) power cuts: $olds times the old note, $news times the new one, always whole; $drafts drafts"
