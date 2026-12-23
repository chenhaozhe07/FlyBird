#!/usr/bin/env bash
# FlyBird —— Linux / macOS 一键构建脚本（qmake + make）
# 用法：
#   bash build_unix.sh              # 仅构建主程序（Release）
#   bash build_unix.sh --with-tests # 同时构建 selftest / uitest
set -euo pipefail
cd "$(dirname "$0")"

QMAKE="${QMAKE:-}"
if [ -z "$QMAKE" ]; then
  if [ -n "${QTDIR:-}" ] && [ -x "$QTDIR/bin/qmake" ]; then QMAKE="$QTDIR/bin/qmake"
  elif [ -n "${QT_DIR:-}" ] && [ -x "$QT_DIR/bin/qmake" ]; then QMAKE="$QT_DIR/bin/qmake"
  else QMAKE="$(command -v qmake || command -v qmake6 || true)"; fi
fi
if [ -z "$QMAKE" ]; then
  echo "[错误] 找不到 qmake。请先安装 Qt 6（Widgets + Multimedia），或通过 QMAKE=/path/to/qmake 指定。" >&2
  exit 1
fi
echo "[1/3] qmake: $QMAKE"
"$QMAKE" -v

JOBS="$(sysctl -n hw.ncpu 2>/dev/null || nproc 2>/dev/null || echo 4)"

mkdir -p build-unix
(cd build-unix && "$QMAKE" ../flyBrid.pro CONFIG+=release && make -j"$JOBS")
echo "[2/3] 主程序构建完成："
if [ -d "build-unix/flyBrid.app" ]; then
  echo "      $PWD/build-unix/flyBrid.app/Contents/MacOS/flyBrid"
else
  echo "      $PWD/build-unix/flyBrid"
fi

if [ "${1:-}" = "--with-tests" ]; then
  (mkdir -p build-selftest && cd build-selftest && "$QMAKE" ../tests/selftest.pro CONFIG+=release && make -j"$JOBS")
  (mkdir -p build-uitest && cd build-uitest && "$QMAKE" ../tests/uitest.pro CONFIG+=release && make -j"$JOBS")
  echo "[3/3] 测试程序构建完成：src/build-selftest/selftest、src/build-uitest/uitest"
else
  echo "[3/3] 跳过测试程序（如需构建测试可加 --with-tests）"
fi
