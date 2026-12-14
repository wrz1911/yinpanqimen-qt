# 审核报告：Wayland / Vulkan / C++26 强制技术基线

> 日期：2026-12-14
> 范围：以“Wayland 第一优先、Vulkan 默认启用、C++26 强制”为目标的整个项目审核
> 结论：**部分符合**。C++26 与 Wayland 运行满足；Wayland 下 Vulkan 默认不满足（P0）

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
- 因此 **P0 不能通过升级 Qt 解决**（当前已最新），只能应用层 workaround 或等待
  Qt 6.12.2；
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
| Wayland 一级 | **PARTIAL** | 原生 Wayland 可运行、主题/DPI/截图正常；但自动回归仅 offscreen，缺 Wayland 冒烟 |
| Vulkan/RHI 强制路径 | **FAIL（P0）** | Wayland 默认走 `SoftwareBackdrop`；`QIMEN_VULKAN=1` 盘面黑屏/颜色异常；审核前 CMake 可用 `OFF` 排除 Vulkan（本轮已修） |
| 文档基线 | **PASS** | AGENTS 2.1、CXX26、README、CONTRIBUTING、ARCHITECTURE 已写入强制口径 |

## 4. 发现的问题

### P0-1：Wayland 下 Vulkan 背景不可用（未修复）

- 复现：`QIMEN_VULKAN=1` 在原生 Wayland 启动，活动窗口截图中心像素为 `(0,0,0)`，盘面区黑屏、文字低对比；
- 默认路径：`BackdropWidget::available()` 在 Wayland 返回 false，使用 `SoftwareBackdrop`，窗口中心 `#FDFDFB` 正常；
- 根因：Qt 6.12 的 Wayland 后端下 `QRhiWidget` 与 QWidget 合成异常（整窗/盘面区颜色反相、黑屏）；
- 影响：**强制 Vulkan 路径无法在 Wayland 默认启用**，与项目强制基线冲突；
- 状态：临时软件背景已记录，**不是可选项**；恢复 Vulkan 默认是待办。

### P1-1：CMake 允许关闭 Vulkan 路径（本轮已修复）

- 审核时 `-DQIMEN_VULKAN_BACKDROP=OFF` 配置成功，Vulkan 代码/依赖被排除；
- 已改为 Linux 强制 `ON`（`FORCE`），验证 `-D...=OFF` 后 `CMakeCache.txt` 仍为 `ON`；
- 运行时 `QIMEN_VULKAN=0` 保留为诊断回退，不改变构建路径。

### P1-2：无 Wayland/Vulkan 自动回归（未修复）

- `ctest` 共 7 项：6 个离屏 UI smoke + 1 个单测；
- 没有 Wayland 会话冒烟，也没有 `QIMEN_VULKAN=1` 的颜色/启动检查；
- 建议新增 `tools/check_wayland_smoke.sh`（固定主题/尺寸，采集盘面主色）并在有 Wayland runner 时纳入 CI。

### P1-3：无 CI（未修复）

- 仓库无 `.github/`；Clang 23 构建、Wayland 运行均为手工验证；
- 强制基线的守门依赖开发者本地执行，建议至少增加构建/单测/静态检查 CI。

### P2-1：软件背景与 shader 的颜色补偿不一致（未修复）

- `backdrop.frag` 对主题色做了 `-0.027` 的回退补偿（QRhi 合成会抬亮约 7 色阶）；
- `SoftwareBackdrop` 没有该补偿，xcb（Vulkan）与 Wayland（软件背景）之间可能存在约 7 色阶差；
- 建议在软件背景中按实际对比结果决定是否补偿，或移除 shader 补偿保持同色。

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
- 更新 `backdrop_widget.cpp`、`board_widget.*` 注释：软件背景是临时路径，不再写“回退平涂”；
- 文档补充：构建强制 ON、`QIMEN_VULKAN=0` 仅诊断。

## 6. 后续优先级

1. **P0**：攻 Wayland 下 `QRhiWidget` 合成问题，恢复 Vulkan 默认：
   - 做最小复现（QRhiWidget 子控件 + QWidget）；
   - 优先实验 `WA_NativeWindow`（避免整窗 RHI 合成），再试
     `WA_TranslucentBackground`、`WA_NoSystemBackground`、`setColorFormat` 等组合；
   - `WA_NativeWindow` 已在 Qt 6.12.1 Wayland 下实测段错误，不适用；
   - 原生方案已验证可行：`wl_subsurface` + `vkCreateWaylandSurfaceKHR` 成功，
     见 [`WAYLAND-VULKAN-NATIVE.md`](WAYLAND-VULKAN-NATIVE.md)；
   - Qt 6.12.2 计划 2027-01-14，发布后立即验证；当前 Arch 已是最新，不能靠升级规避；
   - 仍不可行时，记录“Vulkan 默认”与 Qt 版本的阻塞关系，不使用 OFF 构建规避。
2. **P1**：Wayland 冒烟脚本、CI、Clang 构建守门；
3. **P2**：颜色补偿统一、平台名判断、无障碍/输入法回归清单。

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

# Wayland 默认（软件背景，中心 #FDFDFB）
WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/app/qimen_app

# Wayland 强制 Vulkan（复现 P0：盘面黑屏）
QIMEN_VULKAN=1 WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/app/qimen_app
```

## 8. 结论

强制技术基线已经在文档层建立，系统已滚动最新，C++26 与 Wayland 运行符合；
**Vulkan 在 Wayland 下默认启用尚未达成（P0）**，当前软件背景只是临时路径。
由于 Qt 6.12.1 已是 Arch 最新、6.12.2 计划 2027-01-14，P0 不能靠升级规避；
下一阶段优先实验 `WA_NativeWindow` 等 workaround，并跟踪 Qt 6.12.2。
审核结论为“部分符合”。
