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
    "$ED/device_backup.cpp" \
    "$ED/dual_boot.cpp" \
    -o "$OUT/device_backup_test"

"$OUT/device_backup_test"