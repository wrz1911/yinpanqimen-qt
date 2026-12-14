# 审核报告：Wayland / Vulkan / C++26 强制技术基线

> 日期：2026-12-14
> 范围：以“Wayland 第一优先、Vulkan 默认启用、C++26 强制”为目标的整个项目审核
> 结论：**符合**。C++26、Wayland、Wayland 默认 Vulkan 均已达成；P0 已由原生
> `WaylandVulkanBackdrop` 解决，剩余 P1/P2 为非阻塞改进。

## 1. 审核环境

| 项 | 值 |
|---|---|
| 桌面会话 | KDE Plasma，原生 Wayland（`wayland-1`） |
| Qt | 6.12.1 |
| GCC | 16.2.1（`-std=c++26`） |
| Clang | 23.1.7 |
| Vulkan | RADV（驱动提示 “radv is not a conformant Vulkan implementation”） |
| 构建 | CMake + Ninja，Debug |

### 版本调研（2026-12-14）

- 系统关键包与滚动仓库最新一致，`pacman -Qu` 为 0；版本清单见
  [`ENVIRONMENT.md`](ENVIRONMENT.md)；
- Qt 6.12.1 是 Arch 当前最新；**Qt 6.12.2 计划 2027-01-14**，Qt 6.13 计划
  2027-03-17；
- 因此 QRhiWidget 的修复不能靠升级 Qt；P0 已用原生子表面绕过（见 P0-1），
  Qt 6.12.2 发布后仍回归验证；
- 社区经验：`QRhiWidget` 没有原生窗口时会把整个顶层窗口提升为 RHI 合成
  （AetherSDR #4704/#3617），与本项目“整窗/盘面颜色异常”的现象一致；
  候选 workaround 是给 QRhiWidget 设置 `WA_NativeWindow`，需实测颜色与性能。

## 2. 方法

- 静态检查：C++ 标准、回退表述、Wayland/Vulkan/RHI 引用、CMake 强制项；
- 构建验证：GCC 主构建、Clang 23 单测构建；
- 运行验证：Wayland 默认路径、`QIMEN_VULKAN=1` 强制路径、离屏截图；
- 颜色对比：活动窗口截图采样、主题 token `--theme-dump`；
- 回归：`ctest`、`check_pure_cpp.sh`、`check_core_no_qt.sh`；
- 强制项验证：`-DQIMEN_VULKAN_BACKDROP=OFF` 是否仍能排除 Vulkan 路径。

## 3. 符合性矩阵

| 基线 | 状态 | 证据 |
|---|---|---|
| C++26 强制 | **PASS** | CMake `CXX_STANDARD 26` + `CXX_STANDARD_REQUIRED ON`；编译命令含 `-std=c++26`；GCC 16 与 Clang 23 均构建通过；实验特性按能力宏保留 |
| Wayland 一级 | **PASS（运行）/ PARTIAL（自动化）** | 原生 Wayland 默认运行、主题/DPI/截图正常；自动回归仍只有 offscreen，缺 Wayland 冒烟 |
| Vulkan/RHI 强制路径 | **PASS** | Wayland 默认 `WaylandVulkanBackdrop`（wl_subsurface + swapchain）；`QIMEN_VULKAN=1` 浅色/暗色正常；CMake 强制 ON（本轮已修） |
| 文档基线 | **PASS** | AGENTS 2.1、CXX26、README、CONTRIBUTING、ARCHITECTURE 已写入强制口径 |

## 4. 发现的问题

### P0-1：Wayland 下 QRhiWidget 背景不可用（已解决）

- 历史复现：`QIMEN_VULKAN=1` 在原生 Wayland 启动，活动窗口截图中心像素为
  `(0,0,0)`，盘面区黑屏、文字低对比；
- 根因：Qt 6.12 的 Wayland 后端下 `QRhiWidget` 与 QWidget 合成异常（整窗/盘面区
  颜色反相、黑屏）；`WA_NativeWindow` 隔离实测段错误，不可用；
- 解决：新增 `WaylandVulkanBackdrop`，在 Qt 顶层 `wl_surface` 下创建
  `wl_subsurface(place_below)`，Vulkan swapchain 呈现静态主题渐变；
- 证据：浅色中心 `#FDFDFB`、暗色中心 `#18181B`，完整窗口/小窗口/运行时 resize
  均正常；`QIMEN_VULKAN=1` 不再反相；`QIMEN_VULKAN=0` 软件回退正常；
- 状态：**已解决**；Wayland 默认原生 Vulkan，`SoftwareBackdrop` 仅回退/截图。

### P1-1：CMake 允许关闭 Vulkan 路径（本轮已修复）

- 审核时 `-DQIMEN_VULKAN_BACKDROP=OFF` 配置成功，Vulkan 代码/依赖被排除；
- 已改为 Linux 强制 `ON`（`FORCE`），验证 `-D...=OFF` 后 `CMakeCache.txt` 仍为 `ON`；
- 运行时 `QIMEN_VULKAN=0` 保留为诊断回退，不改变构建路径。

### P1-2：无 Wayland/Vulkan 自动回归（未修复）

- `ctest` 共 7 项：6 个离屏 UI smoke + 1 个单测；
- 没有 Wayland 会话冒烟，也没有 `QIMEN_VULKAN=1` 的颜色/启动检查；
  原生路径已用桌面截图手工验收，但仍缺自动化；
- 建议新增 `tools/check_wayland_smoke.sh`（固定主题/尺寸，采集盘面主色）并在有 Wayland runner 时纳入 CI。

### P1-3：无 CI（未修复）

- 仓库无 `.github/`；Clang 23 构建、Wayland 运行均为手工验证；
- 强制基线的守门依赖开发者本地执行，建议至少增加构建/单测/静态检查 CI。

### P2-1：Wayland 原生背景与 xcb shader 的颜色补偿不一致（未修复）

- `backdrop.frag` 对主题色做了 `-0.027` 的回退补偿（QRhi 合成会抬亮约 7 色阶）；
- Wayland 原生路径用 `render_backdrop_image`，不带该补偿；xcb（Vulkan shader）
  与 Wayland 背景仍可能存在约 7 色阶差；
- 建议统一两套渲染的颜色补偿，或移除 shader 补偿保持同色。

### P2-2：平台判断只认 `wayland` / `xcb`（未修复）

- `BackdropWidget::available()` 用 `QGuiApplication::platformName()` 精确匹配；
- 若出现 `wayland-egl` 等平台名会落入软件背景；
- 建议改为前缀判断并在 Wayland 变体下验证。

### P2-3：无障碍/输入法例外未纳入强制基线验证（未修复）

- 自绘列表/页签/下拉只有 `accessibleName`，没有逐项读屏；
- Wayland 下 fcitx5 输入法、窗口焦点/快捷键未做自动回归；
- ADR 已记录为已知例外，但强制基线应明确“这些例外仍需人工回归”。

## 5. 本轮已修复

- Linux 构建强制 Vulkan：`QIMEN_VULKAN_BACKDROP` 改为 `FORCE ON`，不能用 CMake OFF 排除；
- 更新 `backdrop_widget.cpp`、`board_widget.*` 注释：软件背景是回退路径，不再写“回退平涂”；
- 新增 `WaylandVulkanBackdrop`：Wayland 默认原生 Vulkan 子表面背景，绕过 QRhiWidget；
- 主窗口透明 + `SoftwareBackdrop` attach 成功后停绘，失败保留软件回退；
- 接入 `wp_viewporter`/`fractional-scale-v1`：buffer scale 1、viewport destination、
  `preferred_scale` 驱动重建；本机 1.5× 实测；
- 处理 `QPlatformSurfaceEvent`（AboutToBeDestroyed/SurfaceCreated），并加入
  frame callback、空输入区域/不透明区域、`oldSwapchain`/OUT_OF_DATE 重试；
- 生命周期路径已用合成 surface 事件验证：销毁/重建后背景保持、无崩溃；
- `--screenshot` 固定软件背景，UI smoke 仍可抓完整窗口；
- 文档补充：构建强制 ON、`QIMEN_VULKAN=0` 仅诊断、`--full` 完整窗口。

## 6. 后续优先级

1. **P1**：Wayland 冒烟脚本、CI、Clang 构建守门；
2. **P2**：颜色补偿统一、平台名判断、无障碍/输入法回归清单；
3. **P2**：多显示器输出迁移、其他合成器/GPU 的 fractional 子表面矩阵；
4. 跟踪 Qt 6.12.2（2027-01-14），回归 QRhiWidget 路径，但原生 Vulkan 路径不依赖它。

## 7. 证据命令

```bash
# 构建与回归
cmake --build build -j8
ctest --test-dir build --output-on-failure        # 7/7
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
./tools/check_versions.sh --strict --online   # 滚动版本基线，当前 OK

# 强制 Vulkan 构建（OFF 仍被 FORCE 为 ON）
cmake -S . -B /tmp/build-force -G Ninja -DQIMEN_VULKAN_BACKDROP=OFF
grep QIMEN_VULKAN_BACKDROP /tmp/build-force/CMakeCache.txt   # ON

# Wayland 默认（原生 Vulkan，中心 #FDFDFB）
WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/app/qimen_app

# 强制 Vulkan 与软件回退
QIMEN_VULKAN=1 WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/app/qimen_app
QIMEN_VULKAN=0 WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/app/qimen_app
```

## 8. 结论

强制技术基线已经达成：系统滚动最新，C++26 与 Wayland 运行符合；Wayland 默认
原生 Vulkan 背景（`wl_subsurface` + swapchain）已替换软件默认，`QIMEN_VULKAN=1`
不再反相，P0 关闭。剩余 P1（Wayland 自动回归/CI）与 P2（颜色补偿、平台名、
无障碍/输入法）为非阻塞改进；Qt 6.12.2 发布后回归 QRhiWidget 路径即可。
审核结论为“符合”。
