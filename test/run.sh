#!/usr/bin/env bash
# Builds and runs every PC test. Stops at the first failure.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/test
for source in test/test_*.cpp; do
  name=$(basename "$source" .cpp)
  echo "== $name"
  g++ -std=c++17 -Wall -Wextra -Werror -Isrc -Itest "$source" -o "build/test/$name"
  "./build/test/$name"
done
echo "All tests passed"
