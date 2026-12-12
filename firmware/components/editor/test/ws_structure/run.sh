#!/bin/bash
# Host unit tests for ws_structure.cpp (US-003 / BL-003) under ASan + UBSan.
set -e
H=$(cd "$(dirname "$0")" && pwd)
E=$(cd "$H/../.." && pwd)
OUT=${OUT:-$H/out}
mkdir -p "$OUT"
F="-g -O0 -std=gnu++20 -Wall -Wextra -Werror -fsanitize=address,undefined"
I="-I$E/private_include -I$E/include"
g++ $F $I "$E/frontmatter.cpp" "$E/ws_structure.cpp" "$H/test.cpp" -o "$OUT/ws_structure_test"
"$OUT/ws_structure_test"
