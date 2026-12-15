#!/usr/bin/env bash
# 快速构建；不修改默认 build 目录。测试按需启动：
#   ./tools/test_on_demand.sh abi|core|app|desktop
# 用法：./tools/fast_cycle.sh [--configure]
# 环境：QIMEN_JOBS（默认 nproc）、QIMEN_FAST_BUILD_DIR（默认 build-fast）
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${QIMEN_FAST_BUILD_DIR:-$root/build-fast}"
jobs="${QIMEN_JOBS:-$(nproc)}"

if [[ ! -f "$build_dir/CMakeCache.txt" || "${1:-}" == "--configure" ]]; then
    args=(-S "$root" -B "$build_dir" -G Ninja
          -DCMAKE_BUILD_TYPE=RelWithDebInfo
          -DQIMEN_BUILD_APP=ON
          -DQIMEN_BUILD_TESTS=ON)
    if command -v ccache >/dev/null 2>&1; then
        args+=(-DCMAKE_CXX_COMPILER_LAUNCHER=ccache
               -DCMAKE_C_COMPILER_LAUNCHER=ccache)
    fi
    if command -v mold >/dev/null 2>&1; then
        args+=(-DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=mold
               -DCMAKE_SHARED_LINKER_FLAGS=-fuse-ld=mold)
    fi
    cmake "${args[@]}"
fi

echo "== build: $jobs jobs =="
cmake --build "$build_dir" -j "$jobs"
echo "== 构建完成；测试按需运行：./tools/test_on_demand.sh <abi|core|app|desktop> =="
