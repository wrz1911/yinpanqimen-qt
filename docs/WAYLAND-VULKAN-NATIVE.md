# 原生 Wayland/Vulkan 背景方案

> 日期：2026-12-14
> 状态：**已实现并默认启用**；P0 已关闭
> 关联：[`AUDIT-WAYLAND-VULKAN.md`](AUDIT-WAYLAND-VULKAN.md)

## 1. 为什么另起一路

- Qt 6.12.1 Wayland 下 `QRhiWidget` 与 QWidget 合成异常（盘面黑屏/颜色反相），
  `QIMEN_VULKAN=1` 可复现；
- `WA_NativeWindow` + `WA_DontCreateNativeAncestors` 隔离 QRhiWidget 直接段错误，
  该 workaround 在 Qt 6.12.1 不可用；
- Qt 6.12.2 计划 2027-01-14，当前 Arch 已是最新，无法靠升级绕过；
- 项目强制 Vulkan，因此改用**直接操作 Wayland 子表面 + Vulkan**，不经过 Qt RHI
  的 texture-backed widget 合成。

## 2. 已验证链路

探针：`tools/wayland_vulkan_probe.cpp`（默认不构建）。

实测（KWin Wayland，Qt 6.12.1，RADV）：

```
wl_display=... wl_compositor=...
parent wl_surface=... (QWindow::winId)
wl_subsurface=... 已 place_below 父表面
vkCreateWaylandSurfaceKHR: VK_SUCCESS
device: AMD Radeon RX 9070 XT (RADV GFX1201) present=1 caps=VK_SUCCESS extent=... formats=90
result: SUBSURFACE VULKAN OK
```

关键结论：

- `QNativeInterface::QWaylandApplication::display()/compositor()` 可用；
- `QWindow::winId()` 在 Wayland 下可直接作为 `wl_surface*`；
- `wl_subsurface` + `place_below(parent)` 可把自绘背景放到 Qt 内容下方；
- **Vulkan WSI 接受 wl_subsurface**：`vkCreateWaylandSurfaceKHR`、surface
  capabilities、present 队列均成功。

### 分层/透明度验证（wl_shm）

用 `tools/wayland_layering_probe` 进一步验证：

- 半透明 `QWidget` 顶层窗口 + `wl_subsurface(place_below)` + `wl_shm` 纯色缓冲；
- 截图中心像素为缓冲区颜色 `(32,32,255)`，背景确实能从 Qt 内容下方透出；
- 说明“原生子表面放 Qt 内容下方 + 顶层透明”这条分层路径成立，
  后续已把 wl_shm 换成 Vulkan swapchain。

### Vulkan swapchain 验证

`tools/wayland_vulkan_visual_probe` 把主题渐变上传到 Vulkan swapchain：

- extent `1280x960`、`VK_FORMAT_B8G8R8A8_UNORM`、buffer scale 2；
- 截图中心 `(253,253,251)`，与主题 `surface` 一致；
- 说明原生子表面上的 Vulkan present 颜色正确。

## 3. 实现（已完成）

```
QWidget 主窗口
  └─ board_host（SoftwareBackdrop，原生 attach 后停绘）
       ├─ BoardWidget（QWidget，透明，盘面符号/文字）
       └─ WaylandVulkanBackdrop（原生 wl_subsurface + Vulkan swapchain）
```

- `WaylandVulkanBackdrop`：
  - 从 `QWaylandApplication` 取 `wl_display`、`wl_compositor`；
  - 从顶层 `QWindow::winId()` 取父 `wl_surface`，创建 `wl_surface` +
    `wl_subsurface`，`place_below(parent)`，`set_desync`；
  - 创建 `VkInstance`（`VK_KHR_surface` + `VK_KHR_wayland_surface`）、物理设备、
    逻辑设备、swapchain（`VK_FORMAT_B8G8R8A8_UNORM`/`SRGB`，FIFO）；
  - 渲染静态渐变：复用 `render_backdrop_image`（QPainter，与软件背景同源），
    上传到 staging buffer 后复制到 swapchain；不依赖 shader/SPIR-V；
  - 仅在窗口 resize、主题变化、父 surface 重建时重绘；背景静态，不需要逐帧。
- 几何同步：
  - `board_host` 的 `mapTo(window, QPoint(0,0))`/`size()` 换算为父 surface 局部坐标；
  - 使用 `wl_subsurface_set_position`；swapchain extent 用物理像素（`size * dpr`）；
  - `wl_surface_set_buffer_scale` 处理整数 DPR；分数缩放需记录/验证。
- 生命周期：
  - 父 `QWindow` resize/show/hide、Qt Wayland 重建 surface 时重新绑定；
  - 窗口销毁前销毁 swapchain/subsurface/VkSurface/instance；
  - Wayland 协议错误/设备丢失时回退 `SoftwareBackdrop`。
- 回退：
  - `QIMEN_VULKAN=0`、非 Wayland、无 Vulkan loader/驱动 → `SoftwareBackdrop`；
  - Wayland 默认 `WaylandVulkanBackdrop`；attach 成功后 `SoftwareBackdrop` 停绘，
    失败则保留软件绘制。

## 4. 风险

| 风险 | 说明 | 缓解 |
|---|---|---|
| 父 surface 重建 | Qt 可能在 resize/隐藏时重建 wl_surface | 监听 QWindow 的 expose/resize，失败重建 |
| 分数缩放 | wl_surface 坐标/缓冲比例 | 先用整数 DPR + `set_buffer_scale`，记录分数缩放待验证 |
| 合成器差异 | KWin 验证通过；其他 compositor 未测 | 记录支持矩阵，失败回退软件背景 |
| Vulkan 子表面 present | 驱动/RADV 验证通过，未测其他 GPU | 启动时探测 capabilities，失败回退 |
| 性能 | 背景静态，重绘少 | 只增 dirty 标记，不逐帧 present |
| 截图 | `QWidget::grab` 抓不到原生子表面 | `--screenshot` 固定软件背景，原生用桌面截图 |

## 5. 验证与剩余

已验证：

- 默认 Wayland：浅色中心 `#FDFDFB`、暗色中心 `#18181B`；
- 完整窗口（`--full`）、小窗口、运行时 resize 背景同步；
- `QIMEN_VULKAN=1` 强制 Vulkan 正常，`QIMEN_VULKAN=0` 软件回退正常；
- `--screenshot` 软件背景截图完整；`ctest` 7/7。

剩余：

- 分数缩放/多合成器/多 GPU 矩阵验证；
- Wayland 自动冒烟与 CI；
- xcb Vulkan shader 与 Wayland 背景约 7 色阶补偿差异。

## 6. 复现

```bash
./tools/check_versions.sh --strict
cmake -S . -B build -G Ninja -DQIMEN_BUILD_WAYLAND_VULKAN_PROBE=ON
cmake --build build -j8 --target wayland_vulkan_probe wayland_vulkan_visual_probe
WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/tools/wayland_vulkan_probe
WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/tools/wayland_vulkan_visual_probe

# 正式程序（默认原生 Vulkan）
WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/app/qimen_app --full
```
