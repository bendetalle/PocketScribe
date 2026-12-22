#!/bin/bash
# Host test of the Git sync client: builds git_sync.cpp and the git_*.c
# sources natively (with stub ESP-IDF headers) and runs whole syncs
# against a real bare repository through `git http-backend`.
#
# Needs gcc / g++, libcrypto (OpenSSL, for SHA-1), git and curl (the
# first run downloads miniz 1.14, the zlib of the ESP32 ROM).
#
#   ./run.sh            build into ./out and run
#   OUT=/tmp/x ./run.sh build and run elsewhere
set -e
H=$(cd "$(dirname "$0")" && pwd)
G=$(cd "$H/../.." && pwd)
OUT=${OUT:-$H/out}
mkdir -p "$OUT"
MINIZ_SHA256="254342f2712562d9cd86a1c5a5d7a6875d1d9f87e56a7b39b86d847368f9bebe"
sha256_check() {
    if command -v sha256sum >/dev/null 2>&1; then
        echo "$1  $2" | sha256sum -c -
    else
        echo "$1  $2" | shasum -a 256 -c -
    fi
}
if [ ! -f "$OUT/miniz.c" ]; then
    curl -sSfL -o "$OUT/miniz.c.tmp" \
        https://raw.githubusercontent.com/richgel999/miniz/v114/miniz.c
    sha256_check "$MINIZ_SHA256" "$OUT/miniz.c.tmp"
    mv "$OUT/miniz.c.tmp" "$OUT/miniz.c"
fi
I="-I$H/stub -I$OUT -I$G -I$G/include"
F="-g -O0 -fsanitize=address,undefined -fno-sanitize=alignment -Wno-deprecated-declarations"
gcc $F $I -w -c "$OUT/miniz.c" -o "$OUT/miniz.o"
for f in git_util git_odb git_pack git_merge git_net; do
    gcc $F $I -std=gnu11 -D_GNU_SOURCE -c "$G/$f.c" -o "$OUT/$f.o"
done
g++ $F $I -std=gnu++20 -c "$G/github_oauth.cpp" -o "$OUT/github_oauth.o"
g++ $F $I -std=gnu++20 -c "$H/support.cpp" -o "$OUT/support.o"
g++ $F $I -std=gnu++20 -c "$H/test.cpp" -o "$OUT/test.o"
CRYPTO_LIB="-lcrypto"
if [ "$(uname)" = "Darwin" ]; then
    CRYPTO_LIB=""
fi
g++ $F "$OUT"/*.o $CRYPTO_LIB -o "$OUT/git_sync_test"
cd "$OUT" && ./git_sync_test
