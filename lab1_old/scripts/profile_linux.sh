#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
CXX=${CXX:-g++}
for version in before after
do
    mkdir -p "build/gprof_$version"
    "$CXX" -std=c++17 -O2 -g -pg "-DAVL_SOURCE=\"avl_$version.cpp\"" src/bench.cpp -o "build/gprof_$version/bench"
    (
        cd "build/gprof_$version"
        ./bench 100000 16 20261120 profile.bin profile > workload.txt
        gprof ./bench gmon.out > "../../results/gprof_$version.txt"
    )
    valgrind --tool=memcheck --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=definite,indirect --error-exitcode=99 "build/tests_$version" "build/valgrind_$version.bin" > "results/valgrind_$version.txt" 2>&1
done
