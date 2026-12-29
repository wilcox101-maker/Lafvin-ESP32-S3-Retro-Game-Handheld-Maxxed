#!/bin/bash
# Builds SMS Plus on a PC and checks how it loads games (see test_loading.c).
#   tools/tests/smsplus/loading.sh
set -e
R=$(realpath "$(dirname "$0")/../../.."); O=${OUT:-/tmp/sms-loading}
rm -rf "$O"; mkdir -p "$O"
cp -r "$R"/retro-core/components/{smsplus,arcade} "$R/tools/tests/smsplus/test_loading.c" "$O/"
cd "$O"
sed -i 's/ long int/ int/' smsplus/shared.h  # uint32 has to be 32 bits on a 64-bit PC too
gcc -O1 -g -w -fsanitize=address -fno-sanitize-recover -DSMS_OLD_Z80="${SMS_OLD_Z80:-0}" -Ismsplus -Ismsplus/cpu -Ismsplus/sound \
    test_loading.c smsplus/*.c smsplus/*/*.c -lm -o test
ASAN_OPTIONS=detect_leaks=0:halt_on_error=0 ./test 2>&1 | grep -v "^ \* "
exit "${PIPESTATUS[0]}"
