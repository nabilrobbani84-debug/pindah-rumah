#!/usr/bin/env bash
# Membangun dan menguji PRSimCore tanpa Unreal (Linux, macOS, atau WSL). Hasil build di out/core.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="${PR_BUILD_DIR:-$root/out/core}"
cmake -S "$root/Tests/Standalone" -B "$build" -DCMAKE_BUILD_TYPE=Release ${PR_CMAKE_ARGS:-}
cmake --build "$build" --parallel
ctest --test-dir "$build" --parallel "$(getconf _NPROCESSORS_ONLN)" --output-on-failure
python3 "$root/Tools/check_strings.py"
