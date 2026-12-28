#!/usr/bin/env bash
# Builds every PC test at once, then runs them. Stops at the first failure.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/test
pids=()
for source in test/test_*.cpp; do
  g++ -std=c++17 -Wall -Wextra -Werror -Isrc -Itest -Itest/stubs "$source" -o "build/test/$(basename "$source" .cpp)" &
  pids+=($!)
done
for pid in "${pids[@]}"; do wait "$pid"; done
for source in test/test_*.cpp; do
  name=$(basename "$source" .cpp)
  echo "== $name"
  "./build/test/$name"
done
echo "All tests passed"
