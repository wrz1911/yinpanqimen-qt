#!/usr/bin/env bash
# 用独立构建目录运行 sanitizer 检查。
# 用法：./tools/run_sanitizers.sh [asan|ubsan|asan-ubsan|tsan] [--full]
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
mode="${1:-asan}"
full=0
if [[ "${2:-}" == "--full" ]]; then
    full=1
fi
jobs="${QIMEN_JOBS:-$(nproc)}"

case "$mode" in
    asan)       sanitize="address";          default_dir="build-asan" ;;
    ubsan)      sanitize="undefined";        default_dir="build-ubsan" ;;
    asan-ubsan) sanitize="address,undefined"; default_dir="build-asan-ubsan" ;;
    tsan)       sanitize="thread";           default_dir="build-tsan" ;;
    *)
        echo "用法：$0 [asan|ubsan|asan-ubsan|tsan] [--full]" >&2
        exit 2
        ;;
esac

build_dir="${QIMEN_SANITIZER_BUILD_DIR:-$root/$default_dir}"
flags="-fsanitize=${sanitize} -fno-omit-frame-pointer"

echo "== $mode: configure $build_dir =="
cmake -S "$root" -B "$build_dir" -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_CXX_FLAGS="$flags" \
    -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=${sanitize}" \
    -DQIMEN_BUILD_APP=ON -DQIMEN_BUILD_TESTS=ON

echo "== $mode: build =="
if [[ "$full" == 1 ]]; then
    cmake --build "$build_dir" -j "$jobs"
    filter=""
else
    cmake --build "$build_dir" -j "$jobs" --target \
        qimen_unit_tests qimen_app_tests qimen_rule_oracle_tests
    filter='^(qimen_unit_tests|qimen_app_tests|qimen_rule_oracle_tests)$'
fi

echo "== $mode: test =="
if [[ "$mode" == "tsan" ]]; then
    export TSAN_OPTIONS="${TSAN_OPTIONS:-halt_on_error=1 second_deadlock_stack=1}"
    export QIMEN_STRESS_THREADS="${QIMEN_STRESS_THREADS:-8}"
    export QIMEN_STRESS_ITERS="${QIMEN_STRESS_ITERS:-200}"
else
    export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:halt_on_error=1}"
    export UBSAN_OPTIONS="${UBSAN_OPTIONS:-halt_on_error=1:print_stacktrace=1}"
fi

if [[ -n "$filter" ]]; then
    ctest --test-dir "$build_dir" --output-on-failure -j "$jobs" -R "$filter"
else
    ctest --test-dir "$build_dir" --output-on-failure -j "$jobs"
fi
