# 环境与版本基线

> 支持边界与硬约束见 [`../AGENTS.md`](../AGENTS.md)，入口见 [`../README.md`](../README.md)。
> 本文只维护版本基线、开发前检查与已知例外。

## 1. 当前快照（2026-12-14）

| 组件 | 本机 | 仓库最新 | 说明 |
|---|---|---|---|
| 系统 | Arch Linux rolling（CachyOS） | 滚动 | `pacman -Qu` 为 0 |
| glibc | 2.44 | core 2.44 | `_FORTIFY_SOURCE=3` |
| 内核 | 7.3.8-x64v3-xanmod-custom | 自定义 | 按项目内核方案构建 |
| systemd | 262.2-1 | core 262.2-1 | `sd-varlink` / `varlinkctl` |
| systemd-libs / libsystemd | 262.2-1 / 262 | 262 | 强制基线 |
| Qt / qt6-wayland | 6.12.1 / 6.12.1 | 6.12.1 | Qt 6 Widgets |
| KWin / Plasma | 6.8.4 | 6.8.4 | Wayland 会话 |
| Wayland / wayland-protocols | 1.26.0 / 1.50 | 同 | |
| Mesa / vulkan-radeon | 26.3.2 | 26.3.1+ | RADV |
| Vulkan loader | 1.4.363.0 | 1.4.363.0 | apiVersion 1.4.363 |
| GCC / Clang | 16.2.1 / 23.1.7 | 16.2.1 / 23.1.7 | C++26 |
| CMake / Ninja | 4.5.1 / 1.13.2 | 同 | |

## 2. 强制最低版本

| 组件 | 最低 |
|---|---|
| Qt（qt6-base / qt6-wayland） | 6.12 |
| glibc | 2.44 |
| CPU（x86） | x86-64-v3（AVX2/BMI1/BMI2/FMA/LZCNT/POPCNT） |
| CPU（ARM Linux/Windows） | ARMv9-A |
| CPU（Apple Silicon） | Xcode/Apple Clang 原生 ARM64 |
| systemd / systemd-libs / libsystemd | 262 |
| KWin / plasma-desktop | 6.8 |
| Wayland | 1.26 |
| wayland-protocols | 1.50 |
| Mesa / vulkan-radeon | 26.3 |
| Vulkan loader | 1.4 |
| GCC | 16 |
| Clang | 23 |
| CMake | 3.25 |
| Ninja | 1.13 |

Qt 6.12 起编译期设置 `QT_DISABLE_DEPRECATED_UP_TO=0x060c00`，
弃用声明视为错误；容器统一 `QList`。

## 3. 滚动策略

- 2026-12-14 当前状态即基线；只允许滚动升级，不允许降级；
- 低于基线不保证兼容；不增加旧版本兼容分支，遇到问题优先升级系统；
- 关键包必须为仓库最新；旧快照/LTS/stable 只能自行用虚拟机/容器运行。
- Linux 发行版只维护 Arch Linux rolling；其他 Linux 发行版不提供版本基线、打包
  或兼容兜底，用户需自行移植。

## 4. 开发前检查

```bash
./tools/check_versions.sh                  # 本地版本 + 更新状态
./tools/check_versions.sh --strict         # 有更新或低于最低版本即失败
./tools/check_versions.sh --strict --online # 额外对比 Arch 官方最新
```

脚本检查系统/内核、关键包、`pacman -Qu` 与在线仓库。落后先 `pacman -Syu`。

## 5. 已知例外

- `--screenshot` 固定软件背景；原生 Vulkan 验收用桌面截图；
- 分数缩放仅在本机 KWin 1.5× 验证；其它合成器/多 GPU 未验证；
- 无障碍/输入法仍需人工回归；
- Windows/macOS 当前未在本机验证，后续仍需制作预编译发布包；其他 Linux 发行版
  不提供兼容兜底；
- 原生渲染细节见 [`rendering/WAYLAND-VULKAN.md`](rendering/WAYLAND-VULKAN.md)；
- 历史审核/POC/开发笔记在项目外 data 归档，不进入仓库。
