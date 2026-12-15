#!/usr/bin/env bash
# 按需测试入口：测试不再每次改动后全量回归，也绝不使用离屏 UI 测试。
#
# 用法：
#   ./tools/test_on_demand.sh abi [ctest 选项...]
#   ./tools/test_on_demand.sh core [ctest 选项...]
#   ./tools/test_on_demand.sh app [ctest 选项...]
#   ./tools/test_on_demand.sh headless [ctest 选项...]
#   ./tools/test_on_demand.sh desktop [desktop_test.py 选项...]
#
# scopes：
#   abi      仅当 libqimen 公共头/ABI 变化时运行（ABI 门禁 + core + app 回归）
#   core     libqimen 内部算法变化：核心单测 + 规则对拍
#   app      应用服务/持久化/会话状态变化：qimen_app_tests
#   headless 无头引擎调试：qimen_headless 与 qimen_app --headless 原始输出测试
#   desktop  UI/视觉/交互变化：在用户真实 KDE Plasma 6 Wayland 会话中运行
#            （KWin 窗口激活 + Spectacle 截图 + 私有 ydotoold 注入 + Qt UI 测试）
#
# 环境：QIMEN_TEST_BUILD_DIR 可覆盖默认 build 目录。
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${QIMEN_TEST_BUILD_DIR:-$root/build}"

usage() {
    sed -n '2,18p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
}

scope="${1:-}"
if [[ -z "$scope" || "$scope" == "-h" || "$scope" == "--help" ]]; then
    usage
    exit 0
fi
shift

case "$scope" in
    abi|core|app|headless)
        if [[ ! -f "$build_dir/CTestTestfile.cmake" ]]; then
            echo "test_on_demand: 构建目录未配置：$build_dir" >&2
            echo "先构建测试：cmake --build \"$build_dir\" -j$(nproc)" >&2
            exit 2
        fi
        case "$scope" in
            abi) label='abi|core|app|headless' ;;
            core) label='^core$' ;;
            app) label='^app$' ;;
            headless) label='^headless$' ;;
        esac
        exec ctest --test-dir "$build_dir" --output-on-failure \
            -L "$label" -j "$(nproc)" "$@"
        ;;
    desktop)
        if [[ -z "${WAYLAND_DISPLAY:-}" || -z "${XDG_RUNTIME_DIR:-}" ||
              -z "${DBUS_SESSION_BUS_ADDRESS:-}" ]]; then
            if [[ "${QIMEN_DESKTOP_SESSION:-}" == "1" ]]; then
                echo "test_on_demand: 进入用户会话后仍缺少 WAYLAND_DISPLAY / XDG_RUNTIME_DIR / DBUS_SESSION_BUS_ADDRESS" >&2
                exit 2
            fi
            # DSH 以系统服务运行时不在桌面会话内：显式连接用户管理器，
            # 让它把真实会话环境（wayland-1、KDE、DBus）带进测试进程。
            uid="$(id -u)"
            export XDG_RUNTIME_DIR="/run/user/$uid"
            export DBUS_SESSION_BUS_ADDRESS="unix:path=/run/user/$uid/bus"
            exec systemd-run --user --collect --wait --pipe --quiet \
                --setenv=QIMEN_DESKTOP_SESSION=1 \
                "$root/tools/test_on_demand.sh" desktop "$@"
        fi
        exec python3 "$root/tools/desktop_test.py" --build-dir "$build_dir" "$@"
        ;;
    *)
        echo "test_on_demand: 未知 scope：$scope" >&2
        usage >&2
        exit 2
        ;;
esac
