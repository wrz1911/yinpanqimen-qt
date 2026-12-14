# 环境与版本基线

> 日期：2026-12-14
> 本项目强制使用 **Arch Linux 等滚动发行版的最新版本**；每次新特性开发/审核前
> 必须运行 `./tools/check_versions.sh --strict`，版本落后不得开始开发。

## 1. 当前版本（2026-12-14 实测）

| 组件 | 本机 | 仓库最新 | 说明 |
|---|---|---|---|
| 系统 | Arch Linux rolling（CachyOS 仓库） | 滚动 | `pacman -Qu` 为 0 |
| 内核 | 7.3.8-x64v3-xanmod-custom | 自定义内核 | 按项目内核方案构建 |
| Qt | 6.12.1-2.1 | Arch extra 6.12.1-2 | CachyOS 重建，等价上游 |
| qt6-wayland | 6.12.1-1.1 | 6.12.1-1 | 等价 |
| qt6-shadertools | 6.12.1-1.1 | 6.12.1-1 | 等价 |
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
| Qt（qt6-base / qt6-wayland / qt6-shadertools） | 6.12 |
| KWin / plasma-desktop | 6.8 |
| Wayland | 1.26 |
| wayland-protocols | 1.50 |
| Mesa / vulkan-radeon | 26.3 |
| Vulkan loader | 1.4 |
| GCC | 16 |
| Clang | 23 |
| CMake | 3.25 |
| Ninja | 1.13 |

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

该时间线不再阻塞 P0：Wayland 已改用原生子表面，不依赖 QRhiWidget 合成修复；
Qt 6.12.2 发布后仍应回归验证。

## 5. 原生 Vulkan 背景（P0 已解决）

- Wayland 默认 `WaylandVulkanBackdrop`：`wl_subsurface` 放到 Qt 内容下方，
  Vulkan swapchain 呈现 `render_backdrop_image`；不再经过 QRhiWidget；
- 实测：浅色中心 `#FDFDFB`、暗色中心 `#18181B`，完整窗口/小窗口/resize 正常，
  `QIMEN_VULKAN=1` 不再黑屏或反相；
- `QIMEN_VULKAN=0` 回退 `SoftwareBackdrop`；`--screenshot` 也固定软件背景
  （`QWidget::grab` 抓不到原生子表面）；
- Qt 6.12.2（2027-01-14）发布后回归 QRhiWidget 路径，但原生路径不依赖它。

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
