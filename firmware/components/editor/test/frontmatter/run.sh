#!/bin/bash
# Host unit tests for frontmatter.cpp (US-002 / BL-002) under ASan + UBSan.
set -e
H=$(cd "$(dirname "$0")" && pwd)
E=$(cd "$H/../.." && pwd)
OUT=${OUT:-$H/out}
mkdir -p "$OUT"
F="-g -O0 -std=gnu++20 -Wall -Wextra -Werror -fsanitize=address,undefined"
I="-I$E/private_include -I$E/include"
g++ $F $I "$E/frontmatter.cpp" "$H/test.cpp" -o "$OUT/frontmatter_test"
"$OUT/frontmatter_test"
