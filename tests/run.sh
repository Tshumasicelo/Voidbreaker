#!/usr/bin/env bash
# Builds and runs the game rule tests. Needs a C++20 compiler, not Unreal.
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
flags=(-std=c++20 -O1 -g -Wall -Wextra -Wshadow -Werror -fno-exceptions -fno-rtti ${CXXFLAGS:-})

# Waits for every job given, and fails if any of them failed.
finish() { local failed=0; for job in "$@"; do wait "$job" || failed=1; done; return $failed; }

jobs=()
for file in tests/core_tests.cpp Source/Voidbreaker/Core/*.cpp; do
	"${CXX:-g++}" "${flags[@]}" -c "$file" -o "$out/$(basename "$file" .cpp).o" & jobs+=($!)
done
finish "${jobs[@]}"
"${CXX:-g++}" "${flags[@]}" "$out"/*.o -o "$out/core_tests"

# The two slow tests run beside the others. Together the three parts are every test.
"$out/core_tests" Content/Data "-Balance" "-Whole campaign" > "$out/1.txt" 2>&1 & jobs=($!)
"$out/core_tests" Content/Data "Balance" > "$out/2.txt" 2>&1 & jobs+=($!)
"$out/core_tests" Content/Data "Whole campaign" > "$out/3.txt" 2>&1 & jobs+=($!)
python3 tools/check_design.py > "$out/4.txt" 2>&1 & jobs+=($!)
python3 tools/check_assets.py > "$out/5.txt" 2>&1 & jobs+=($!)
if finish "${jobs[@]}"; then result=0; else result=1; fi
cat "$out/1.txt" "$out/2.txt" "$out/3.txt"
if [ $result -ne 0 ]; then cat "$out/4.txt" "$out/5.txt"; echo "SOMETHING FAILED"; exit 1; fi
echo "Design data checks passed"
tail -n 1 "$out/5.txt"
echo "ALL PASSED"
