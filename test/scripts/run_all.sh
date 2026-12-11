#!/usr/bin/env bash

# 文件：run_all.sh
#
# 内容：
#   - 运行 compile_fail 测试
#   - 编译并运行 test/cpp 下的全部 golden SQL 测试
#
# 作用：
#   项目统一测试入口。

set -euo pipefail

cd "$(dirname "$0")/../.."

CXX="${CXX:-g++}"
CXXFLAGS="-std=c++20 -Wall -Wextra -Wpedantic -Werror -Iinclude -Iexample -Itest/cpp"
OUT_DIR="build/tests"
mkdir -p "$OUT_DIR"

for src in $(find test/compile_fail -name '*.cpp' | sort); do
  echo "==== $(basename "$src") ===="
  if "$CXX" $CXXFLAGS -fsyntax-only "$src" >/dev/null 2>&1; then
    echo "[FAIL] expected compile error: $src"
    exit 1
  fi
  echo "OK (compile error as expected)"
done
echo "compile_fail: OK"

for src in $(find test/cpp -name '*.cpp' | sort); do
  name="$(basename "$src" .cpp)"
  echo "==== $name ===="
  "$CXX" $CXXFLAGS "$src" -o "$OUT_DIR/$name"
  "$OUT_DIR/$name"
done
