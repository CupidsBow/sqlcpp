#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/../.."

CXX="${CXX:-g++}"
CXXFLAGS="-std=c++20 -Wall -Wextra -Wpedantic -Werror -Iinclude -Iexample -Itest/cpp"
OUT_DIR="build/tests"
mkdir -p "$OUT_DIR"

./test/scripts/run_ddl2cpp.sh

for src in $(find test/cpp -name '*.cpp' | sort); do
  name="$(basename "$src" .cpp)"
  echo "==== $name ===="
  "$CXX" $CXXFLAGS "$src" -o "$OUT_DIR/$name"
  "$OUT_DIR/$name"
done
