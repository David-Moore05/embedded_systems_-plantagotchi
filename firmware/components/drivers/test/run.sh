#!/bin/sh
# run.sh – Builds and runs the drivers unit tests on this computer.
#
# Only the plain-C modules have tests here. Each test_<module>.c is built
# with ../<module>.c and Unity, then run.
# Needs ESP-IDF activated (for IDF_PATH, which holds Unity) and a C compiler.
# Usage: sh components/drivers/test/run.sh   (from firmware/)
set -e

HERE=$(cd "$(dirname "$0")" && pwd)
UNITY="$IDF_PATH/components/unity/unity/src"
OUT=$(mktemp -d)

for test in "$HERE"/test_*.c; do
    module=$(basename "$test" .c | sed 's/^test_//')
    cc -std=c11 -Wall -Wextra -Werror \
        -I "$HERE/.." -I "$UNITY" \
        "$test" "$HERE/../$module.c" "$UNITY/unity.c" \
        -o "$OUT/test_$module"
    "$OUT/test_$module"
done
