#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build results
CXX=${CXX:-clang++}
for version in before after
do
    "$CXX" -std=c++17 -O2 -g -Wall -Wextra -Wpedantic "src/avl_$version.cpp" -o "build/avl_$version"
    for target in bench tests save_regression
    do
        "$CXX" -std=c++17 -O2 -g -Wall -Wextra -Wpedantic "-DAVL_SOURCE=\"avl_$version.cpp\"" "src/$target.cpp" -o "build/${target}_$version"
    done
    "$CXX" -std=c++17 -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined "-DAVL_SOURCE=\"avl_$version.cpp\"" src/tests.cpp -o "build/asan_$version"
done
