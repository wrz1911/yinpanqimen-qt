#!/usr/bin/env bash
# 开发前版本检查：Arch 滚动最新 + 关键包最低版本。
# 仅面向 Arch Linux 等滚动发行版最新状态；过旧发行版完全不支持。
# 本项目纯属实验项目，不兼顾旧版本；旧环境只能自行用虚拟机/容器运行。
# 用法：./tools/check_versions.sh [--strict] [--online]
#   --strict  有可更新包或本机低于 Arch 最新时以非零退出
#   --online  额外对比 Arch 官方仓库最新版本（需要网络）
set -uo pipefail
cd "$(dirname "$0")/.." || exit 2

strict=0
online=0
for arg in "$@"; do
    case "$arg" in
        --strict) strict=1 ;;
        --online) online=1 ;;
        -h|--help)
            sed -n '2,7p' "$0" | sed 's/^# //'
            exit 0
            ;;
        *)
            echo "未知参数：$arg" >&2
            exit 2
            ;;
    esac
done

fail=0
warn=0

version_ge() {
    [ "$(printf '%s\n%s\n' "$1" "$2" | sort -V | head -n1)" = "$2" ]
}

# 去掉 epoch、pkgrel 与 +r 构建后缀，只比较上游版本。
upstream_version() {
    local v="${1#*:}"
    v="${v%%-*}"
    v="${v%%+*}"
    printf '%s' "$v"
}

check_pkg() {
    local pkg="$1"
    local min="$2"
    local installed
    installed="$(pacman -Q "$pkg" 2>/dev/null | awk '{print $2}')"
    if [ -z "$installed" ]; then
        printf '  %-20s %-26s 未安装（要求 >= %s）\n' "$pkg" "-" "$min"
        fail=1
        return
    fi
    local ver
    ver="$(upstream_version "$installed")"
    if version_ge "$ver" "$min"; then
        printf '  %-20s %-26s >= %s\n' "$pkg" "$installed" "$min"
    else
        printf '  %-20s %-26s < %s  FAIL\n' "$pkg" "$installed" "$min"
        fail=1
    fi
}

check_pkgconfig() {
    local pkg="$1"
    local min="$2"
    local ver
    ver="$(pkg-config --modversion "$pkg" 2>/dev/null)"
    if [ -z "$ver" ]; then
        printf '  %-20s %-26s 未找到（pkg-config，要求 >= %s）\n' "$pkg" "-" "$min"
        fail=1
        return
    fi
    if version_ge "$ver" "$min"; then
        printf '  %-20s %-26s >= %s\n' "$pkg" "$ver" "$min"
    else
        printf '  %-20s %-26s < %s  FAIL\n' "$pkg" "$ver" "$min"
        fail=1
    fi
}

check_cmd() {
    local cmd="$1"
    local min="$2"
    if command -v "$cmd" >/dev/null 2>&1; then
        printf '  %-20s %-26s 存在（>= %s）\n' "$cmd" "$(command -v "$cmd")" "$min"
    else
        printf '  %-20s %-26s 未找到（要求 >= %s）\n' "$cmd" "-" "$min"
        fail=1
    fi
}

echo "== 系统 =="
if [ -r /etc/os-release ]; then
    # shellcheck disable=SC1091
    . /etc/os-release
    echo "  ${PRETTY_NAME:-unknown}"
fi
echo "  内核：$(uname -r)"
echo

echo "== 关键包（滚动最新基线） =="
check_pkg systemd 262
check_pkg systemd-libs 262
check_pkgconfig libsystemd 262
check_cmd varlinkctl 262
check_pkg qt6-base 6.12
check_pkg qt6-wayland 6.12
check_pkg qt6-shadertools 6.12
check_pkg kwin 6.8
check_pkg plasma-desktop 6.8
check_pkg wayland 1.26
check_pkg wayland-protocols 1.50
check_pkg mesa 26.3
check_pkg vulkan-radeon 26.3
check_pkg vulkan-icd-loader 1.4
check_pkg gcc 16
check_pkg clang 23
check_pkg cmake 3.25
check_pkg ninja 1.13
echo

echo "== 更新检查（本地同步库） =="
if command -v pacman >/dev/null 2>&1; then
    updates="$(pacman -Qu 2>/dev/null | wc -l | tr -d ' ')"
    if [ "$updates" = "0" ]; then
        echo "  pacman -Qu：无可用更新"
    else
        echo "  pacman -Qu：$updates 个包可更新（先 pacman -Syu 再开发）"
        pacman -Qu 2>/dev/null | head -10 | sed 's/^/    /'
        warn=1
        [ "$strict" -eq 1 ] && fail=1
    fi
else
    echo "  警告：未找到 pacman"
    warn=1
fi
echo

if [ "$online" -eq 1 ]; then
    echo "== Arch 官方最新（在线） =="
    declare -A repos=(
        [systemd]="core/x86_64"
        [systemd-libs]="core/x86_64"
        [qt6-base]="extra/x86_64"
        [qt6-wayland]="extra/x86_64"
        [qt6-shadertools]="extra/x86_64"
        [kwin]="extra/x86_64"
        [plasma-desktop]="extra/x86_64"
        [wayland]="extra/x86_64"
        [wayland-protocols]="extra/any"
        [mesa]="extra/x86_64"
        [vulkan-radeon]="extra/x86_64"
        [gcc]="core/x86_64"
        [clang]="extra/x86_64"
    )
    for pkg in "${!repos[@]}"; do
        installed="$(pacman -Q "$pkg" 2>/dev/null | awk '{print $2}')"
        [ -z "$installed" ] && continue
        json="$(curl -s --max-time 8 "https://archlinux.org/packages/${repos[$pkg]}/$pkg/json/")"
        arch_ver="$(printf '%s' "$json" | python3 -c \
            'import sys,json; d=json.load(sys.stdin); print("%s-%s" % (d.get("pkgver","?"), d.get("pkgrel","?")))' \
            2>/dev/null)"
        if [ -z "$arch_ver" ]; then
            printf '  %-20s 本机 %-24s Arch 查询失败\n' "$pkg" "$installed"
            warn=1
            continue
        fi
        iv="$(upstream_version "$installed")"
        av="$(upstream_version "$arch_ver")"
        if version_ge "$iv" "$av"; then
            printf '  %-20s 本机 %-24s Arch %-16s OK\n' "$pkg" "$installed" "$arch_ver"
        else
            printf '  %-20s 本机 %-24s Arch %-16s 低于仓库最新\n' "$pkg" "$installed" "$arch_ver"
            warn=1
            [ "$strict" -eq 1 ] && fail=1
        fi
    done
    echo
fi

if [ "$fail" -ne 0 ]; then
    echo "结果：FAIL（请滚动更新到最新并满足最低版本后再开发新特性）"
    exit 1
fi
if [ "$warn" -ne 0 ]; then
    echo "结果：WARN（存在可更新包或网络/同步库问题；--strict 会失败）"
    exit 0
fi
echo "结果：OK（系统与关键包满足滚动最新基线）"
