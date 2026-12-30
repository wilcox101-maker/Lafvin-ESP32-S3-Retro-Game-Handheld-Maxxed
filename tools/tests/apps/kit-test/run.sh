#!/bin/bash
# Kit test on the PC, with address and undefined behaviour checks: run.sh <folder for the pictures>
set -e
APP=$(cd "$(dirname "$0")/../../../../extras" && pwd); HERE=$(cd "$(dirname "$0")" && pwd); mkdir -p "$1"; cd "$1"
${CC:-cc} -g -O1 -Wall -Wno-format-truncation -fsanitize=address,undefined -fno-sanitize-recover=undefined -D_GNU_SOURCE \
    -I"$APP/kit/include" "$HERE/host.c" "$APP/kit-test/main/main.c" "$APP/kit-test/main/buttons.c" -lm -o kit-test
ASAN_OPTIONS=detect_leaks=0 ./kit-test
