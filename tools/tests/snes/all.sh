#!/bin/bash
# all.sh <folder of games> [frames] : runs the check on every game and says how each ended. PICS=<folder> keeps pictures
cd "$(dirname "$0")"; export F=${2:-1800} C=${OUT:-/tmp/snes-test}/check
one() { n=$(basename "$1"); r=$(SHOTS=${PICS:+$PICS/${n%.*}} timeout 100 "$C" "$1" "$F" 2>&1); x=$?; echo "exit $x | $(tail -1 <<< "$r") | $(grep -o "[A-Za-z0-9-]* attached\|not started.*" <<< "$r" | head -1) | $(basename "$1")"; }; export -f one
find "$1" -maxdepth 1 -type f | sort | tr '\n' '\0' | xargs -0 -P5 -I{} bash -c 'one "$1"' _ {}
