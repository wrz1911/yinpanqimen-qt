# 环境与版本基线

> 日期：2026-12-14
> 本项目强制使用 **Arch Linux 等滚动发行版的最新版本**；每次新特性开发/审核前
> 必须运行 `./tools/check_versions.sh --strict`，版本落后不得开始开发。
> **2026-12-14 当前系统状态即基线快照**：只允许滚动升级，不允许降级；低于该
> 快照的版本不保证兼容，也不写面向低版本的兼容分支。
> **支持范围**：只支持 Arch Linux 等滚动发行版的最新状态；**过旧发行版完全
> 不支持**。本项目任何代码、构建脚本、检查脚本与文档命令都不是为旧发行版准备
> 的，而是天生适合滚动更新；旧快照/LTS/stable/固定版本环境不在支持范围。
> **本项目纯属实验项目，不可能兼顾旧版本**；旧环境只能自行通过虚拟机/容器
> 运行受支持的滚动环境，项目不提供适配、安装脚本或支持。
> **目标用户是开发者**；X11/XWayland 与旧特性完全不支持。
> **CPU 最低基线：x86-64-v3；Linux/Windows ARM64 为 ARMv9-A**；
> Apple Silicon 走 Xcode/Apple Clang 原生 ARM64；更老硬件与其它架构不支持。
> 启动时执行基线指令自检，不使用运行时指令集回退。

## 1. 当前版本（2026-12-14 实测）

| 组件 | 本机 | 仓库最新 | 说明 |
|---|---|---|---|
| 系统 | Arch Linux rolling（CachyOS 仓库） | 滚动 | `pacman -Qu` 为 0 |
| glibc | 2.44 | Arch core 2.44 | `_FORTIFY_SOURCE=3` |
| 内核 | 7.3.8-x64v3-xanmod-custom | 自定义内核 | 按项目内核方案构建 |
| systemd | 262.2-1 | Arch core 262.2-1 | `sd-varlink` / `varlinkctl` |
| systemd-libs | 262.2-1 | Arch core 262.2-1 | libsystemd |
| libsystemd（pkg-config） | 262 | 262 | 强制基线 |
| Qt | 6.12.1-2.1 | Arch extra 6.12.1-2 | CachyOS 重建，等价上游 |
| qt6-wayland | 6.12.1-1.1 | 6.12.1-1 | 等价 |
| KWin / Plasma | 6.8.4 | 6.8.4 | KDE Plasma 6.8.4（2026-12-01） |
| Wayland | 1.26.0 | 1.26.0 | |
| wayland-protocols | 1.50 | 1.50 | |
| Mesa / vulkan-radeon | 26.3.2 | Arch extra 26.3.1 | CachyOS 仓库领先 |
| Vulkan loader | 1.4.363.0 | 1.4.363.0 | RADV，apiVersion 1.4.363 |
| GCC | 16.2.1+r501 | 16.2.1+r23 | 上游 16.2.1 |
| Clang | 23.1.7-2 | 23.1.7-1 | 等价 |
| CMake / Ninja | 4.5.1 / 1.13.2 | 4.5.1 / 1.13.2 | |

## 2. 强制最低版本

| 组件 | 最低 |
|---|---|
| Qt（qt6-base / qt6-wayland） | 6.12 |
| glibc | **2.44** |
| CPU（x86） | **x86-64-v3**（AVX2/BMI1/BMI2/FMA/LZCNT/POPCNT） |
| CPU（ARM Linux/Windows） | **ARMv9-A** |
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

Qt 6.12 起项目在编译期设置 `QT_DISABLE_DEPRECATED_UP_TO=0x060c00`，
并将弃用声明视为错误；容器统一使用 `QList`，不再使用 `QVector`。

## 2.1 基线快照与滚动策略

2026-12-14 的当前系统状态就是项目基线：

- Qt 6.12.1、Wayland 1.26、wayland-protocols 1.50、KWin/Plasma 6.8.4；
- systemd 262.2 / libsystemd 262（`sd-varlink`、`varlinkctl`）；
- Mesa/vulkan-radeon 26.3.2、Vulkan loader 1.4.363；
- GCC 16.2.1、Clang 23.1.7、CMake 4.5.1、Ninja 1.13.2。

策略：

- **只允许滚动更新**，以当前基线为起点；不允许锁定旧版本；
- 低于基线（尤其 systemd < 262、libsystemd < 262）不保证兼容，可能缺少
  `sd-varlink`/`varlinkctl` 行为；
- 不为旧版本增加兼容分支或回退实现；遇到兼容问题优先升级系统；
- **本项目纯属实验项目，不可能兼顾旧版本**；过旧发行版完全不支持。不要尝试在
  旧快照、LTS、stable 或固定版本环境中运行本项目代码/脚本，也不要求项目为这些
  环境做适配；旧环境只能自行用虚拟机/容器运行受支持的滚动环境；
- 目标用户是使用最新滚动 Arch + Wayland 的开发者；X11/XWayland、旧图形栈和
  旧特性不在支持范围；
- 单实例/进程间通信的 systemd 依赖使用 `sd-varlink` + `sd-event`；
  systemd user socket 是系统集成路径。

## 3. 开发前检查

```bash
# 本地版本 + 更新状态（CI/日常）
./tools/check_versions.sh

# 严格模式：有更新或低于最低版本即失败；需要新特性开发前通过
./tools/check_versions.sh --strict

# 额外对比 Arch 官方最新（需要网络）
./tools/check_versions.sh --strict --online
```

脚本会输出系统/内核、关键包版本、`pacman -Qu` 更新状态，并在 `--online` 时对比
Arch 官方仓库。版本落后时**先 `pacman -Syu`**，再开始新特性。

## 4. Qt 上游时间线（本机已是最新）

- Qt 6.12.0：2026-09-30；
- Qt 6.12.1：当前 Arch 最新（2026-11-25 进入 Arch）；
- **Qt 6.12.2 计划 2027-01-14**；
- Qt 6.13 最终版计划 2027-03-17。

该时间线不再阻塞 P0：Wayland 已改用原生子表面，QRhiWidget 路径已删除；
Qt 6.12.2 发布后仅需回归原生路径。

## 5. 原生 Vulkan 背景（P0 已解决）

- Wayland 只使用 `WaylandVulkanBackdrop`：`wl_subsurface` 放到 Qt 内容下方，
  Vulkan swapchain 呈现 `render_backdrop_image`；QRhiWidget 路径已删除；
- 实测：浅色中心 `#FDFDFB`、暗色中心 `#18181B`，完整窗口/小窗口/resize 正常，
  不再黑屏或反相；
- 正常启动失败直接抛异常，不回退 XWayland/软件背景；`--screenshot` 离屏开发
  模式固定软件背景（`QWidget::grab` 抓不到原生子表面）；
- Qt 6.12.2（2027-01-14）发布后回归原生路径；X11/xcb 不再支持。

参考：

- [Qt 6.12 Release plan](https://wiki.qt.io/Qt_6.12_Release)
- [Qt 6.13 Release plan](https://wiki.qt.io/Qt_6.13_Release)
- [AetherSDR #4704](https://github.com/aethersdr/AetherSDR/issues/4704)
- [AetherSDR #3617](https://github.com/aethersdr/AetherSDR/issues/3617)

## 6. 已知例外

- `--screenshot` 走软件背景；原生 Vulkan 验收需用桌面截图（如 spectacle）；
- 分数缩放已在本机 1.5×（`preferred_scale=180`）验证；其他比例、
  多合成器、多 GPU 的输出迁移矩阵尚未验证；
- 无障碍/输入法例外仍需人工回归，见 [`ADR-UI-PURITY.md`](ADR-UI-PURITY.md)。
