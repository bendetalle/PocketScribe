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
    "$ED/binder_ui.cpp" \
    "$ED/outliner_ui.cpp" \
    "$ED/sleep_stats.cpp" \
    "$ED/pocketscribe_nav.cpp" \
    -o "$OUT/phase2_test"

"$OUT/phase2_test"
