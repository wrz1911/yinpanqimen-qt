# Wayland / Vulkan 原生背景

> 状态：已实现并默认启用；当前原生渲染规范。
> 历史 QRhiWidget 问题与审核过程在项目外 data 归档，不提交。

## 1. 目标

Linux 只支持原生 Wayland；正常 GUI 必须使用原生 Vulkan 背景，失败直接抛异常，
不回退 XWayland，也不回退软件背景。

- 顶层 Qt 窗口透明；
- 在 Qt 顶层 `wl_surface` 下创建 `wl_subsurface`，`place_below`；
- 子表面用 Vulkan swapchain 呈现静态主题渐变；
- `SoftwareBackdrop` 只用于 `--screenshot` 离屏开发工具。

## 2. 架构

```
QWidget 主窗口（透明）
  └─ board_host（SoftwareBackdrop，原生 attach 后停绘）
       ├─ BoardWidget（透明，盘面符号/文字）
       └─ WaylandVulkanBackdrop
            └─ wl_subsurface + VkSurfaceKHR + swapchain
```

- `WaylandVulkanBackdrop` 从 `QWaylandApplication` 取 `wl_display`/`wl_compositor`；
- 从顶层 `QWindow::winId()` 取父 `wl_surface`；
- 背景图复用 `render_backdrop_image`（QPainter），上传 staging buffer 后
  `vkCmdCopyBufferToImage` 到 swapchain；
- 不依赖 shader / SPIR-V；
- Vulkan 1.4 + `synchronization2`：`vkCmdPipelineBarrier2`、`vkQueueSubmit2`；
- 静态背景只在 resize、主题变化、父 surface 重建时重绘。

## 3. 几何与缩放

- `board_host->mapTo(window, ...)` + `size()` 换算为父 surface 局部坐标；
- `wl_subsurface_set_position` 同步位置；
- 分数缩放：
  - `preferred_scale`（分母 120）→ buffer 尺寸
    `round(logical * scale120 / 120)`；
  - `wl_surface_set_buffer_scale(1)`；
  - `wp_viewport_set_destination(logical_w, logical_h)`；
- 无 fractional/viewporter 时回退整数 `wl_surface_set_buffer_scale`；
- 子表面设置空输入区域与不透明区域，避免拦截 Qt 输入。

## 4. 生命周期

- 监听 `QPlatformSurfaceEvent`：
  - `SurfaceAboutToBeDestroyed` 释放 swapchain/VkSurface/子表面；
  - `SurfaceCreated` 重建；
- 父 `QWindow` resize/show/hide、Qt Wayland 重建 surface 时重新绑定；
- 每次成功 present 后请求 `wl_surface.frame` 回调，避免重复提交；
- 交换链：`oldSwapchain` 链式重建，`minImageCount >= 3`，
  `OUT_OF_DATE`/`SUBOPTIMAL` 后重建并重试一次；
- 窗口销毁前释放 swapchain/subsurface/VkSurface/instance；
- 协议错误/设备丢失记录并终止，不回退 `SoftwareBackdrop`。

## 5. 失败策略

- 非 Wayland / xcb 启动：直接拒绝；
- Vulkan 不可用或 attach 失败：抛异常退出；
- 不自动选择 XWayland、不自动回退软件背景；
- `--screenshot` 是唯一软件背景例外。

## 6. 验证

```bash
QT_QPA_PLATFORM=xcb ./build/app/qimen_app          # 必须失败
WAYLAND_DISPLAY=wayland-1 ./build/app/qimen_app    # 原生 Vulkan
```

已验证：

- 浅色中心 `#FDFDFB`、暗色中心 `#18181B`；
- 完整窗口、Mini、运行时 resize 背景同步；
- `WAYLAND_DEBUG=1` 下 1.5×：`preferred_scale(180)`、
  `wp_viewport.set_destination`、`buffer_scale=1`；
- present 后出现 `wl_surface.frame` / `wl_callback.done`；
- `QPlatformSurfaceEvent` 销毁/重建后背景保持；
- 真实桌面验收通过：`./tools/test_on_demand.sh desktop`（含 mini→full 与真实
  Wayland/Vulkan 背景截图；测试窗口显示在用户会话中）；
- 原生验收用桌面截图，不用 `--screenshot` 代替。

## 7. 风险

| 风险 | 缓解 |
|---|---|
| 父 surface 重建 | `QPlatformSurfaceEvent` 重建 |
| 分数缩放 | viewporter + fractional-scale；本机 1.5× |
| 合成器/GPU 差异 | 启动探测 capabilities，失败抛异常 |
| `winId` 契约 | 集中封装，Qt 升级重点回归 |
| 截图 | `QWidget::grab` 抓不到子表面；原生用桌面截图 |

## 8. 不采用

| 特性 | 原因 |
|---|---|
| `linux-dmabuf` / 显式同步 | 背景是静态 CPU 渐变，无收益 |
| `wp_fifo-v1` / presentation-time | 单帧静态背景，FIFO 足够 |
| `VK_KHR_present_wait` / present_id | 无帧节奏需求 |
| 颜色管理/HDR | 当前主题仅 sRGB |
| QML/Quickshell | 违反纯 C++ QWidget 约束 |

## 9. 复现

```bash
cmake -S . -B build -G Ninja -DQIMEN_BUILD_WAYLAND_VULKAN_PROBE=ON
cmake --build build -j8 --target wayland_vulkan_probe wayland_vulkan_visual_probe
WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/tools/wayland_vulkan_probe
WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/tools/wayland_vulkan_visual_probe
WAYLAND_DISPLAY=wayland-1 ./build/app/qimen_app --full
```
