#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
ED="$HERE/../.."
OUT="$HERE/out"
mkdir -p "$OUT"

c++ -std=c++17 -Wall -Wextra -Werror -g -O1 \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -DPOCKETSCRIBE_HOST_TEST \
    -I"$ED/private_include" \
    "$HERE/test.cpp" \
    "$ED/frontmatter.cpp" \
    "$ED/ws_structure.cpp" \
    "$ED/project_config.cpp" \
    "$ED/keymap.cpp" \
    "$ED/inspector_ui.cpp" \
    -o "$OUT/phase3_test"

"$OUT/phase3_test"
