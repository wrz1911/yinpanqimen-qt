#!/usr/bin/env bash
# 生成默认 Linux 发布 zip（不使用 CI；在本机执行）。
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
build_dir="${QIMEN_ZIP_BUILD_DIR:-$root/build-release}"
dist_dir="${QIMEN_DIST_DIR:-$root/dist}"
jobs="${QIMEN_JOBS:-$(nproc)}"
run_tests="${QIMEN_RUN_TESTS:-0}"

version="${QIMEN_VERSION:-}"
if [[ -z "$version" ]]; then
    version="$(awk '/^[[:space:]]*VERSION[[:space:]]+[0-9]/{print $2; exit}' \
        "$root/CMakeLists.txt")"
fi
if [[ -z "$version" ]]; then
    echo "无法从 CMakeLists.txt 读取版本；可用 QIMEN_VERSION 指定。" >&2
    exit 1
fi
arch="${QIMEN_ARCH:-$(uname -m)}"
bundle_name="yinpanqimen-qt-${version}-linux-${arch}"

for tool in cmake ninja c++ zip sha256sum timeout; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "缺少命令：$tool" >&2
        exit 1
    fi
done

build_tests=OFF
if [[ "$run_tests" == 1 ]]; then
    build_tests=ON
fi

echo "== configure/build: $build_tests tests =="
cmake -S "$root" -B "$build_dir" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DCMAKE_INSTALL_LIBDIR=lib \
    -DQIMEN_BUILD_APP=ON \
    -DQIMEN_BUILD_TESTS="$build_tests"
cmake --build "$build_dir" -j "$jobs"

if [[ "$run_tests" == 1 ]]; then
    echo "== test =="
    ctest --test-dir "$build_dir" --output-on-failure -j "$jobs"
fi

stage_root="$(mktemp -d "${TMPDIR:-/tmp}/yinpanqimen-qt-release.XXXXXX")"
cleanup() {
    rm -rf "$stage_root"
}
trap cleanup EXIT

bundle_dir="$stage_root/$bundle_name"
mkdir -p "$bundle_dir"
cmake --install "$build_dir" --prefix "$bundle_dir" >/dev/null

# CMake 安装规则尚未覆盖的发布法务/文档文件。
doc_dir="$bundle_dir/share/doc/yinpanqimen-qt"
license_dir="$bundle_dir/share/licenses/yinpanqimen-qt"
install -Dm644 "$root/README.md" "$doc_dir/README.md"
install -d "$license_dir"
install -m644 "$root/LICENSE" "$license_dir/LICENSE"
cp -a "$root/licenses/." "$license_dir/"
cp -a "$root/docs" "$doc_dir/docs"

commit="$(git -C "$root" rev-parse --short=12 HEAD 2>/dev/null || echo unknown)"
dirty=""
if [[ -n "$(git -C "$root" status --porcelain 2>/dev/null)" ]]; then
    dirty="（工作树含未提交改动）"
fi

cat >"$bundle_dir/RELEASE.txt" <<EOF
YinPanQiMen ${version}（Linux ${arch}）
提交：${commit}${dirty}

运行：
  ./bin/qimen_app

运行依赖：
  qt6-base、qt6-wayland、wayland、vulkan-icd-loader、systemd-libs，
  以及可用的 Vulkan 驱动（例如 vulkan-radeon / vulkan-intel）。
  本包不内置 Qt 或 Vulkan 驱动。

安装到 /usr（systemd 单元按 /usr/bin/qimen_app 生成）：
  sudo cp -a bin share lib /usr/
  systemctl --user daemon-reload
  systemctl --user enable --now qimen-app.socket

文档：share/doc/yinpanqimen-qt/README.md
许可：share/licenses/yinpanqimen-qt/
EOF

echo "== smoke test =="
smoke_image="$stage_root/qimen-release-smoke.png"
if ! timeout 60 env QT_QPA_PLATFORM=offscreen \
    "$bundle_dir/bin/qimen_app" --pan 1 --screenshot "$smoke_image" \
    >/dev/null 2>&1; then
    echo "打包后的 qimen_app 离屏 smoke 失败。" >&2
    exit 1
fi
if [[ ! -s "$smoke_image" ]]; then
    echo "打包后的 qimen_app 未生成截图。" >&2
    exit 1
fi

mkdir -p "$dist_dir"
dist_dir="$(cd "$dist_dir" && pwd)"
artifact="$dist_dir/$bundle_name.zip"
rm -f "$artifact" "$artifact.sha256"
(cd "$stage_root" && zip -qr "$artifact" "$bundle_name")
(cd "$dist_dir" && sha256sum "$bundle_name.zip" >"$bundle_name.zip.sha256")

echo "生成：$artifact"
echo "校验：$artifact.sha256"
