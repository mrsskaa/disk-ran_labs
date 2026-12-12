#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh scripts/build.sh
mkdir -p results_iterative
for version in before after
do
    "build/tests_$version" "build/iterative_$version.bin" > "results_iterative/tests_$version.txt"
    ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
        "build/asan_$version" "build/iterative_asan_$version.bin" > "results_iterative/asan_$version.txt" 2>&1
    "build/save_regression_$version" "build/iterative_invalid_$version.bin" > "results_iterative/save_regression_$version.txt"
done
python3 scripts/compatibility.py > results_iterative/compatibility.txt
sh scripts/demo.sh > results_iterative/demo.txt
"${CXX:-clang++}" -std=c++17 -O2 -Wall -Wextra -Wpedantic src/iterative_checks.cpp -o build/iterative_checks
(ulimit -s 256; build/iterative_checks build/iterative_deep.bin) > results_iterative/limited_stack.txt
printf 'PASS: iterative AVL, ASan, UBSan, compatibility, demo\n'
