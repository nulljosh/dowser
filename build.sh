#!/bin/sh
# Builds the web copy of Dowser into landing/dowser.wasm from game/: user/mirage.c, user/mirage_core.h and
# Joshua Tree's text drawing (libjt). Needs Homebrew LLVM (clang with the wasm32 target, wasm-ld).
set -e
cd "$(dirname "$0")"
JT=${JT:-game}
CC=${CC:-/opt/homebrew/opt/llvm/bin/clang}
"$CC" --target=wasm32 -O2 -ffreestanding -fno-builtin -nostdlib -I"$JT/user" -Wall -Wextra -Werror \
  -Wl,--no-entry -Wl,--strip-all -o landing/dowser.wasm "$JT/user/mirage.c" "$JT/user/libjt/text.c"
echo "landing/dowser.wasm: $(wc -c < landing/dowser.wasm | tr -d ' ') bytes from $JT ($(cat "$JT/VERSION"))"
cp brand/tokens.css landing/tokens.css
cp icon.svg landing/icon.svg
