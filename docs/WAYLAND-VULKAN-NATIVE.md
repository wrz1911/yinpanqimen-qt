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
- **后续激进清理**：X11/xcb、`QRhiWidget`/`BackdropWidget`、backdrop shader、
  ShaderTools/GuiPrivate 与 `QIMEN_VULKAN_BACKDROP` 已全部删除。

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
  - 绑定 `wp_viewporter` 与 `wp_fractional_scale_manager_v1`；为子 surface
    创建 `wp_viewport`/`wp_fractional_scale_v1`；
  - 创建 `VkInstance`（`VK_KHR_surface` + `VK_KHR_wayland_surface`）、物理设备、
    逻辑设备、swapchain（`VK_FORMAT_B8G8R8A8_UNORM`/`SRGB`，FIFO）；
  - 渲染静态渐变：复用 `render_backdrop_image`（QPainter，与软件背景同源），
    上传到 staging buffer 后复制到 swapchain；不依赖 shader/SPIR-V；
  - 仅在窗口 resize、主题变化、父 surface 重建时重绘；背景静态，不需要逐帧。
- 几何同步：
  - `board_host` 的 `mapTo(window, QPoint(0,0))`/`size()` 换算为父 surface 局部坐标；
  - 使用 `wl_subsurface_set_position`；
  - 分数缩放：`preferred_scale`（分母 120）→ buffer 尺寸
    `round(logical * scale120 / 120)`，`wl_surface.set_buffer_scale(1)`，
    `wp_viewport.set_destination(logical_w, logical_h)`；
  - 无 fractional/viewporter 时回退整数 `wl_surface_set_buffer_scale`；
  - 子表面设置空输入区域与不透明区域，避免拦截 Qt 输入并给合成器提示。
- 生命周期：
  - 监听 `QPlatformSurfaceEvent`：`SurfaceAboutToBeDestroyed` 时释放
    swapchain/VkSurface/子表面，`SurfaceCreated` 时重建；
  - 父 `QWindow` resize/show/hide、Qt Wayland 重建 surface 时重新绑定；
  - 每次成功 present 后请求 `wl_surface.frame` 回调，避免重复呈现；
  - 窗口销毁前销毁 swapchain/subsurface/VkSurface/instance；
  - Wayland 协议错误/设备丢失时回退 `SoftwareBackdrop`。
- 交换链：
  - `oldSwapchain` 链式重建；
  - `minImageCount >= 3`；
  - `OUT_OF_DATE`/`SUBOPTIMAL` 后重建并重试一次。
- 回退：
  - `QIMEN_VULKAN=0`、离屏截图、无 Vulkan loader/驱动 → `SoftwareBackdrop`；
  - Wayland 默认 `WaylandVulkanBackdrop`；attach 成功后 `SoftwareBackdrop` 停绘，
    失败则保留软件绘制。

## 4. 风险

| 风险 | 说明 | 缓解 |
|---|---|---|
| 父 surface 重建 | Qt 可能在 resize/隐藏/输出迁移时重建 wl_surface | 监听 `QPlatformSurfaceEvent`，失败重建 |
| 分数缩放 | 协议要求 buffer scale 1 + viewport destination | 已实现；本机 1.5× 实测 |
| 合成器差异 | KWin 验证通过；其他 compositor 未测 | 记录支持矩阵，失败回退软件背景 |
| Vulkan 子表面 present | 驱动/RADV 验证通过，未测其他 GPU | 启动时探测 capabilities，失败回退 |
| 性能 | 背景静态，重绘少 | dirty + frame callback，不逐帧 present |
| 截图 | `QWidget::grab` 抓不到原生子表面 | `--screenshot` 固定软件背景，原生用桌面截图 |
| `winId` 契约 | Qt 文档未承诺 Wayland 下为 `wl_surface*` | 集中封装，Qt 升级重点回归 |

## 5. 验证与剩余

已验证：

- 默认 Wayland：浅色中心 `#FDFDFB`、暗色中心 `#18181B`；
- 完整窗口（`--full`）、小窗口、运行时 resize 背景同步；
- `QIMEN_VULKAN=1` 强制 Vulkan 正常，`QIMEN_VULKAN=0` 软件回退正常；
- `--screenshot` 软件背景截图完整；`ctest` 7/7。

本次新增验证：

- `WAYLAND_DEBUG=1` 实测 `preferred_scale(180)`（1.5×）、
  `wp_viewport.set_destination(778,680)`、`wl_surface.set_buffer_scale(1)`；
- 1.5× 下 buffer 为 `1167x1020`（重新 resize 后 `1800x1038`），截图中心
  `#FDFDFB`，文字清晰；
- 每次 present 后出现 `wl_surface.frame`/`wl_callback.done`；
- resize 触发的 `oldSwapchain` 重建无验证错误/崩溃；
- hide/show 后背景仍在；
- 合成 `SurfaceAboutToBeDestroyed`/`SurfaceCreated` 后子表面与 swapchain
  正确销毁/重建，截图中心仍为 `#FDFDFB`，无崩溃。

剩余：

- 其他合成器/多 GPU 的 Vulkan 子表面矩阵验证；
- Wayland 自动冒烟与 CI；
- `QPlatformSurfaceEvent` 的真实输出迁移场景仍需多显示器回归。

## 6. 新特性采用清单

已采用（对项目有收益）：

| 特性 | 收益 |
|---|---|
| `wp_viewporter` | 分数缩放下解耦 buffer 与 surface 尺寸 |
| `fractional-scale-v1` | 125%/150%/175% 等缩放清晰、无整数取整误差 |
| `QPlatformSurfaceEvent` | 输出迁移/重建时安全释放 Vulkan surface |
| `wl_surface.frame` | 呈现生命周期/避免重复提交 |
| 空输入区域 + 不透明区域 | 背景不拦截 Qt 输入，合成器可优化 |
| `oldSwapchain`/`minImageCount`/OUT_OF_DATE 重试 | resize/缩放切换更稳 |
| `QIMEN_VULKAN=0`/软件回退 | 驱动/合成器异常时的可用性 |

未采用（记录理由）：

| 特性 | 不采用原因 |
|---|---|
| `linux-dmabuf`/显式同步 | 背景是静态 CPU 渐变，上传一次；引入 dmabuf 无收益 |
| `wp_fifo-v1`/presentation-time | 单帧静态背景，Vulkan FIFO 已足够 |
| `ext-background-effect-v1` | 自绘渐变，不需要合成器模糊；且属 staging/KWin 扩展 |
| `kos_surface_shape_v1` | KWin 专属圆角/毛玻璃协议，不可移植 |
| QML/Quickshell 方案 | 违反项目纯 C++ QWidget 约束 |
| `VK_KHR_present_wait`/present_id | 无帧节奏需求，静态背景不需要 |
| 颜色管理/HDR | 当前主题仅 sRGB，未进入 HDR 需求 |

## 7. 复现

```bash
./tools/check_versions.sh --strict
cmake -S . -B build -G Ninja -DQIMEN_BUILD_WAYLAND_VULKAN_PROBE=ON
cmake --build build -j8 --target wayland_vulkan_probe wayland_vulkan_visual_probe
WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/tools/wayland_vulkan_probe
WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/tools/wayland_vulkan_visual_probe

# 正式程序（默认原生 Vulkan）
WAYLAND_DISPLAY=wayland-1 QT_QPA_PLATFORM=wayland ./build/app/qimen_app --full
```
