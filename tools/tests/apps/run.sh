#!/bin/bash
# Runs one extra app on the PC with the keys in <app>/keys.txt and a card of its own, in one of the four looks:
#   run.sh <app id> <output folder> [look 0-3] [keys file]      (ZONE=EST5EDT,M3.2.0,M11.1.0: the launcher's time zone)
# Pictures (.ppm, and .png when Pillow is there) and log.txt end up in the output folder. qemu.sh runs the same keys in the chip emulator
# and compares the checksums.
set -e
HERE=$(cd "$(dirname "$0")" && pwd); ID=$1; mkdir -p "$2"; OUT=$(cd "$2" && pwd); LOOK=${3:-1}; KEYS=${4:-$HERE/$ID/keys.txt}
[ -n "$RUN_ONLY" ] || "$HERE/build.sh" "$ID" "$OUT/app"
rm -rf "$OUT/card" "$OUT"/*.ppm "$OUT"/*.png
mkdir -p "$OUT/card/test" "$OUT/card/retro-go/config" "$OUT/card/retro-go/cache"
printf '{\n\t"Look":\t%d,\n\t"Volume":\t60,\n\t"DispBacklight":\t70%s\n}' "$LOOK" "${ZONE:+,$'\n\t'\"Timezone\":$'\t'\"$ZONE\"}" > "$OUT/card/retro-go/config/global.json"
[ ! -x "$HERE/$ID/card.sh" ] || "$HERE/$ID/card.sh" "$OUT/card"
if [ -n "$ASCII" ]; then # the tool that makes the card for qemu.sh turns every name into small letters
    find "$OUT/card" -mindepth 1 -depth -name '*[A-Z]*' | while read -r f; do mv -T "$f" "$(dirname "$f")/$(basename "$f" | tr A-Z a-z)"; done
fi
cp "$KEYS" "$OUT/card/test/keys.txt"
[ -z "$CARD_ONLY" ] || exit 0
cd "$OUT"
SHOTS="$OUT" timeout 120 ./app > log.txt 2>&1 || { tail -30 log.txt; echo "FAILED: $ID, look $LOOK"; exit 1; }
grep -q "TEST end" log.txt
WANTED=$(grep -c '^shot' card/test/keys.txt) GOT=$(grep -c 'TEST shot' log.txt) || true
[ "$WANTED" = "$GOT" ] || { echo "FAILED: $ID, look $LOOK: $GOT of $WANTED pictures, the app ended early"; exit 1; }
python3 - "$OUT" 2> /dev/null <<'PY' || true
import glob, sys
from PIL import Image
for f in glob.glob(sys.argv[1] + "/*.ppm"): Image.open(f).save(f[:-3] + "png")
PY
echo "$ID, look $LOOK: $(grep -c 'TEST shot' log.txt) pictures, $(grep 'TEST end' log.txt)"
