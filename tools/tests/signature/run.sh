#!/bin/bash
# The kit's signature checks (components/retro-go/rg_signature.c, rg_update.c) on the PC, with lists and images that
# test_sign_store_list.py signs with keys made for this run:  tools/tests/signature/run.sh [folder with ready samples]
# Needs OpenSSL and Mbed TLS (libmbedtls-dev).
set -e
cd "$(dirname "$0")/../../.."
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
S=${1:-$T/samples}
[ -n "$1" ] || python3 tools/tests/test_sign_store_list.py --vectors "$S" > "$T/log" || { cat "$T/log"; exit 1; }
gcc -D_GNU_SOURCE -g -Wall -fsanitize=address,undefined -DRG_SIGNATURE_HOST_TEST -DRG_UPDATE_HOST_TEST "-DRG_TEST_KEYS=\"$S/store_keys.h\"" \
    -Icomponents/retro-go tools/tests/signature/test_signature.c components/retro-go/rg_signature.c components/retro-go/rg_update.c \
    -lmbedcrypto -o "$T/test"
ASAN_OPTIONS=detect_leaks=0 "$T/test" "$S"
