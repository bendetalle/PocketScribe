#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
ED="$HERE/../.."
OUT="$HERE/out"
mkdir -p "$OUT"

c++ -std=c++17 -Wall -Wextra -Werror -g -O1 \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -DPOCKETSCRIBE_HOST_TEST \
    -I"$ED/include" \
    -I"$ED/private_include" \
    -I"$HERE/stub" \
    "$HERE/test.cpp" \
    "$ED/md_editor.cpp" \
    "$ED/keymap.cpp" \
    -o "$OUT/md_lists_test"

"$OUT/md_lists_test"