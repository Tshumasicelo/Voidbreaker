#!/usr/bin/env bash
# The rules with a computer player inside, for tests only.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p test/build
em++ -std=c++20 -O2 -DVB_TEST -fno-exceptions -fno-rtti bridge.cpp ../Source/Voidbreaker/Core/*.cpp -o test/build/rules.js -s MODULARIZE=1 -s EXPORT_NAME=VoidRules -s ENVIRONMENT=web -s ALLOW_MEMORY_GROWTH=1 -s FILESYSTEM=0 -s EXPORTED_RUNTIME_METHODS=ccall,cwrap,HEAPF32,UTF8ToString
