#!/bin/bash
set -e
cd "$(dirname "$0")"
CM=$(command -v cmake || ls "/c/Program Files"*"/Microsoft Visual Studio/2022/"*/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe 2>/dev/null | head -1)
[ -d build/cm ] || "$CM" -B build/cm -A x64
"$CM" --build build/cm --config Release -- -m:4 -v:m -nologo
"$(dirname "$CM")/ctest" --test-dir build/cm -C Release -j4 --output-on-failure
