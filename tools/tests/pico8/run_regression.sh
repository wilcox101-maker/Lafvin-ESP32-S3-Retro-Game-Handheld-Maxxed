#!/bin/bash
# Runs femto8's self-checking carts (tests/regression in its repository, not copied here) through the
# kit's port on a PC, several at a time.
#   tools/tests/pico8/run_regression.sh <folder from build_pc.sh> <femto8's clone> [cart...]
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy P8_NO_WAIT=1 ASAN_OPTIONS=detect_leaks=0
BIN=$(realpath "$1")/pico8-test; REPO=$(realpath "$2"); shift 2
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT
# femto8's script passes "-x <cart>"; the port takes the cart alone, and Retro-Go's PC build writes
# what it prints to stdout.txt and stderr.txt
cat > "$TMP/run" <<EOF
#!/bin/sh
shift
mkdir -p sd/retro-go/saves sd/retro-go/config
"$BIN" "\$PWD/\$1"
code=\$?
cat stdout.txt stderr.txt
exit \$code
EOF
chmod +x "$TMP/run"
[ $# -gt 0 ] || set -- $(cd "$REPO/tests/regression"; ls *.p8 | grep -v '^gen_')
printf '%s\n' "$@" | xargs -P"$(nproc)" -I{} sh -c \
    "'$REPO/tests/run_regression.sh' -v '$TMP/run' '$REPO/tests/regression/{}' > '$TMP/{}.log' 2>&1"
grep -h -A8 "^FAIL" "$TMP"/*.log
grep -h "runtime error\|AddressSanitizer" "$TMP"/*.log | sort | uniq -c
P=$(grep -l "^1 passed" "$TMP"/*.log | wc -l)
echo "$P of $# passed"
[ "$P" = $# ]
