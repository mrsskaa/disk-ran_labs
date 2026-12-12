#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh scripts/build.sh
python3 scripts/quality.py
python3 scripts/compatibility.py > results/compatibility.txt
"${CXX:-clang++}" -std=c++17 -O2 '-DAVL_SOURCE="avl_after.cpp"' src/layout.cpp -o build/layout
build/layout > results/layout.txt
python3 scripts/measure.py
python3 scripts/profile.py
python3 scripts/summarize.py
python3 scripts/audit_results.py
