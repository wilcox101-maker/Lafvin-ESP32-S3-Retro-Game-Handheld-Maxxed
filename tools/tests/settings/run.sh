#!/bin/bash
# Settings backup (components/retro-go/rg_backup.c) on the PC: tools/tests/settings/run.sh
set -e
cd "$(dirname "$0")/../../.."
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
gcc -D_GNU_SOURCE -g -Wall -Wextra -fsanitize=address,undefined -Icomponents/retro-go tools/tests/settings/test_backup.c \
    components/retro-go/rg_backup.c -o "$T/test"
mkdir "$T/card"; "$T/test" "$T/card"
