#!/bin/sh
# run.sh – Builds and runs the protocol unit tests on this computer.
#
# Needs ESP-IDF activated (for IDF_PATH, which holds Unity) and a C compiler.
# Usage: sh components/protocol/test/run.sh   (from firmware/)
set -e

HERE=$(cd "$(dirname "$0")" && pwd)
UNITY="$IDF_PATH/components/unity/unity/src"
OUT=$(mktemp -d)

cc -std=c11 -Wall -Wextra -Werror \
    -I "$HERE/.." -I "$HERE/../../logic" -I "$UNITY" \
    "$HERE/test_protocol.c" "$HERE/../protocol.c" "$UNITY/unity.c" \
    -o "$OUT/test_protocol"

"$OUT/test_protocol"
