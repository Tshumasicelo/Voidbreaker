#!/usr/bin/env bash
# Builds and runs the game rule tests. Needs a C++20 compiler, not Unreal.
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
"${CXX:-g++}" -std=c++20 -O1 -g -Wall -Wextra -Wshadow -Werror -fno-exceptions -fno-rtti ${CXXFLAGS:-} \
	tests/core_tests.cpp Source/Voidbreaker/Core/*.cpp -o "$out/core_tests"
"$out/core_tests" Content/Data
python3 tools/check_design.py > "$out/design.txt" || { cat "$out/design.txt"; exit 1; }
echo "Design data checks passed"
