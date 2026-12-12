#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
BUILD_DIR=${AVL_BUILD_DIR:-build}
mkdir -p "$BUILD_DIR"
"${CXX:-clang++}" -std=c++17 -O2 src/avl_after.cpp -o "$BUILD_DIR/avl_after"
cat > "$BUILD_DIR/demo.in" <<EOF
+ Apple 10
apple
+ APPLE 20
- pear
! Save $BUILD_DIR/demo.bin
- apple
apple
! Load $BUILD_DIR/demo.bin
APPLE
EOF
printf 'Ввод:\n'
cat "$BUILD_DIR/demo.in"
printf '\nВывод программы:\n'
"$BUILD_DIR/avl_after" < "$BUILD_DIR/demo.in"
