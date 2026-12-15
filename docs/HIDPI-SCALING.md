# 150% 缩放（Wayland 分数缩放）分析

> 记录日期：2026-12-15。环境：Arch Linux、KWin 6.8.4、Qt 6.12.1、真实 Wayland
> 会话，输出 DP-3 2560×1440、缩放 1.5。本文发现的问题已在 2026-12-15 修复，
> 风险条目保留作回归说明；实施与验证见第 5 节。
>
> 分辨率口径：只考虑物理 1920×1080 及以上，低于 1080p 不在支持范围。150% 下
> 1080p = 1280×720 逻辑像素（支持范围内最低的逻辑工作区），1440p = 1707×960。

## 1. 坐标模型

Qt 6 在 Wayland 分数缩放下使用**逻辑坐标**：`QWidget` 的尺寸/布局、`QPainter`
的坐标、字体度量都在逻辑像素里；Qt 在最终合成前按窗口的
`devicePixelRatioF()`（本机 1.5）放大到物理像素。因此：

- 1 个逻辑像素 = 1.5 个物理像素；`setFixedWidth(76)` 在 1.5 下占 114 个物理像素，
  逻辑布局本身不变。
- 逻辑屏幕空间缩小：2560×1440 在 150% 下是 1707×960 逻辑像素，不是 2560×1440。
- 位图必须按 DPR 生成并标记 DPR；否则会被放大约 1.5 倍而发虚。
- 1 物理像素的线在 1.5 下不存在整数对应关系，1 逻辑像素的线与抗锯齿结合后，
  会落在约 1.5 个物理像素上。

## 2. 本机实测（2026-12-15）

- `QWidget::devicePixelRatioF()` / `QWindow::devicePixelRatio()` = **1.5**；
  `QScreen::devicePixelRatio()` = **2**（Qt 6.12.1 + KWin 6.8.4 实测，二者不一致）。
  `QScreen::geometry()` / `availableGeometry()` = 1707×960 逻辑像素，
  `logicalDotsPerInch` = 96。
- 字体：`Theme::uiFont(13)` 用 `setPixelSize(13)`。同一字体在 100% 下
  `QFontMetricsF::height()=18.0`，在 150% 下为 18.172；`ascent` 13.766；
  `horizontalAdvance("时盘")` 两种 DPR 下都是 26.0。字体尺寸是逻辑像素，
  并没有因为 1.5 而变小；只有 hinting/取整导致度量轻微变化。
- 应用窗口：KWin 报告窗口几何 1444×925.333（含窗口装饰/边框，逻辑坐标）；
  Spectacle 抓到内容为 2160×1340 物理像素，对应内容约 1440×893.333 逻辑像素。
  即默认的 1440×920 窗口在当前 150% 桌面上已被可用空间约束压缩了高度。
  窗口几何出现小数、截图物理像素与逻辑像素不是整数倍，都是分数缩放的正常结果。
- 真实 150% 截图：六盘型、深色、mini→full 均无重叠/截断/缺字；导航图标、副盘
  缩略图、文字阴影使用 DPR 生成，清晰；Vulkan 子表面背景无缝。修复后 Qt UI
  交互测试 19 项在真实 Wayland 通过。
- 把真实窗口用 KWin 脚本压到内容宽 1200（窗口 1204×732 逻辑边框，1.5 下截图
  1800×1050）：顶栏会挤掉「分钟」下拉，「:」与「自动」附近出现重叠。压到
  内容宽 1252（窗口 1256×760）时顶栏正常；临界值在两者之间。
- 真实捕获与离屏捕获的字体族也不同：离屏为 `Sans Serif`，真实会话使用 KDE
  系统字体（本机 `苹方-港`）。离屏 1x 产物无法代表真实观感。

## 3. 已确认安全的部分

- Qt 逻辑坐标 → 物理像素的统一缩放；固定逻辑尺寸的控件/布局没有二次缩放。
- 位图缓存按 DPR 生成：导航图标（`panIconPixmap`，按控件的
  `devicePixelRatioF()` 绘制）、副盘缩略图（`refreshSubcharts` 用
  `subcharts_->devicePixelRatioF()`，并在 `NativeList` 中按 pixmap DPR 绘制）、
  文字阴影（缓存 key 含 DPR，`painter.device()` 取 DPR）。
- 原生 Wayland/Vulkan 背景：使用 `wp_fractional_scale_v1` +
  `wp_viewport`（buffer scale 1、viewport destination 为逻辑尺寸），并处理
  `QEvent::DevicePixelRatioChange` 重新同步；此前文档已验证 1.5× 的
  `preferred_scale(180)` 路径，本次真实截图无接缝。
- 窗口自适应：`fitToScreen()` 用逻辑 `availableGeometry()` 收紧最小尺寸并给
  标题栏/面板预留 24/48 逻辑像素余量，注释已考虑 125%/150%。
- 普通文本/表格/列表/自绘盘面在 1.5 下未见错位或截断；100% 与 150% 的逻辑字体
  度量基本一致（宽度相同，高度差 0.17 逻辑像素）。

## 4. 风险清单（按优先级）

### R1 运行时 DPR 变化/多屏混合缩放（已修复，待跨屏实跑）

修复前只有 Vulkan 背景在 eventFilter 里响应 `QEvent::DevicePixelRatioChange`；
导航图标、副盘缩略图和 `fitToScreen()` 都不会随 DPR/屏幕变化刷新。若窗口从
100% 屏拖到 150% 屏、或运行中修改显示缩放：旧 DPR 位图被放大发虚；逻辑屏幕
变小后窗口没有重新 fit。

**已实施**：`MainWindow::showEvent()` 在 `QWindow` 上装事件过滤器并连接
`QWindow::screenChanged`；`DevicePixelRatioChange` / `ScreenChangeInternal`
统一调度 `scheduleScreenRefresh()`，下一轮事件循环里依次执行
`refreshNavIcons()`、`refreshSubcharts()`、`fitToScreen()`、
`updateResponsiveNav()`。Vulkan 背景继续由自己的 eventFilter 处理
`DevicePixelRatioChange`；软件背景缓存按实际分数 DPR 重建。

尚未在真实双屏混合缩放或运行中改显示缩放下验证（会改动用户桌面会话，列为
按需人工验证项）。

### R2 逻辑屏幕空间变小 + 固定逻辑尺寸（已修复，1080p@150% 用等效尺寸验证）

150% 把可用逻辑空间缩小为原来的 2/3。按支持的 1080p 下限，最低逻辑工作区是
1280×720。当前 2560×1440@150%（1707×960 逻辑）实测正常；1920×1080@100%
是 1920×1080 逻辑，现有固定尺寸都在范围内。修复前 **1080p@150%** 有三处
空间不足（数字来自代码与 KWin 实测，KWin 窗口帧比内容约多 32 逻辑像素高、
4 逻辑像素宽）：

- 主窗口最小内容 1200×700。逻辑高 720 时，内容 700 + 标题栏/边框约 732 >
  720；`fitToScreen()` 的 cap 是 `available.height() - 48`，但随后
  `target.expandedTo(minimumSize())` 会把高度抬回最小 700，所以全窗模式在
  1080p@150% 下放不下（标题栏或底部被裁/被面板遮）；
- 默认启动是 Mini（`applyMiniMode`，内容 680 高 + 标题栏约 712），720 高且
  面板自动隐藏时才勉强放下；面板占用可用高时同样紧张；
- 固定尺寸对话框：帮助 920×820、详解 960×800、心盘 640×590、历史 560×600
  等没有按可用逻辑屏高钳制或滚动；720 逻辑高下帮助/详解会超出屏幕。

顶栏宽度：修复前实测内容宽 1200 时挤掉分钟下拉、内容宽 1252 正常。

**已实施**：

- `app/screen_fit.h/.cpp` 提供 `fit_window_to_available`、
  `fit_dialog_size`、`fit_dialog_to_screen`；预留 24 逻辑像素宽、48 逻辑像素高。
  `fitToScreen()` 用其计算 min 和 target（1080p@150%：可用 1280×720 →
  目标 1256×672；最小由元素碰撞检测得出后再按可用逻辑区域钳制）；
  `applyMiniMode` 不再写死 1200×700/680 高；
- 所有固定尺寸对话框（帮助 920×820、详解 960×800、术语、心盘、穿壬、文本输入、
  消息框、历史、设置）在布局完成后调用 `fit_dialog_to_screen` 钳制到可用逻辑屏；
- 完整模式顶栏不再显示应用标题/盘型名（已删除）；窗口最小尺寸改为**元素碰撞
  检测**：取顶栏与中央布局（含信息条）的 `minimumSize()`，即可见元素、间距、
  边距互不重叠所需尺寸，不再写死 1200×700。盘型切换后重新计算，当前窗口小于
  新最小值时自动放大；`fitToScreen` 仍按屏幕可用区钳制。本机 1.5 实测最小内容
  宽度随时盘 1081、命理 1199、山向 976 等变化（字体不变时为常数）。命理页
  1200 宽不再出现时间选择器/性别框重叠；
- `MainWindow` 处理 `DevicePixelRatioChange`/`screenChanged`，见 R1。

**验证**：真实 1.5 会话里用 KWin 脚本强制窗口内容 1200×700、1256×672、1256×728
等尺寸截图检查（等效 1080p@150% 的最低逻辑工作区）；`qimen_ui_interaction_tests`
新增 `uiGeometryFitsSupportedScreens`、`helpDialogFitsSmallLogicalScreen`、
`minimumWindowWidthFollowsCollisionFreeLayout`；
`./tools/test_on_demand.sh desktop --only layout` 常驻执行 1200×700（时盘与
命理）、1256×672 及 Mini 布局截图检查。未在真实 1920×1080 显示器上实跑
（用等效窗口尺寸验证）。

### R3 1px 线/描边的亚像素观感（较低，视觉层）

大量自绘边框/网格使用 1 逻辑像素 + AA + 0.5 逻辑偏移：
`NativeStyle::field_rect`、`NativeComboBox`、`ToolButton`、`NativeTabBar`、
`BoardWidget` 网格/边框、`MingLiView` 分隔线等。在 1.5 下 1 逻辑像素 = 1.5 物理
像素，抗锯齿会让一条线覆盖约 2 个带部分覆盖的物理像素，边框可能显得比 100%
更软、更淡。真实 1.5 截图中未看到错位/断裂，但放大到像素级可以看到这种过渡。
文本也有轻微 hinting 差异。若要追求 1x 那种锐利，需要按物理像素对齐（或在
1.5 下改用整数物理像素线宽），这是设计取舍，不是当前的功能缺陷。

### R4 `QScreen::devicePixelRatio()` = 2 的陷阱（当前未踩，未来风险）

实测 `QScreen::devicePixelRatio()` 是 2，而窗口/控件是 1.5。当前 APP 代码没有
用屏幕 DPR 来生成窗口内容（背景用 `window->devicePixelRatio()`，位图用控件的
`devicePixelRatioF()` 或 `painter.device()`），所以不受影响。但任何新代码如果用
`screen->devicePixelRatio()` 去生成 20×20 图标/缓存，会得到 2× 资源而不是 1.5×；
混合使用时可能出现尺寸或锐度不一致。规则：**窗口内容一律用
`QWidget/QWindow::devicePixelRatioF()` 或 `painter.device()`，不要用 QScreen 的
DPR。**

### R5 字体度量取整（低）

字体度量随 DPR 有亚像素级变化（本机 13px 高度 18.0 → 18.172，宽度不变）。
`ToolButton::sizeHint()` 已从整型 `QFontMetrics` 改为 `QFontMetricsF` + `qCeil`；
其余布局本来就用 `QFontMetricsF`。仍可能偶发 1 逻辑像素的取整差异；当前
1.5 的六盘型/命理截图中未观察到截断。

### R6 测试与基准（工程层）

- 离屏产物是逻辑 1x、软件背景、离屏字体；真实桌面是 1.5 物理像素、原生
  Vulkan 背景、KDE 系统字体，不能拿离屏图当视觉基线。真实桌面测试已改为
  Spectacle 抓活动窗口，本机产物为 2160×1340；不要断言 1440×920。
- KWin 窗口几何是逻辑坐标且可能是小数（如 925.333），截图是物理像素；
  以后若做截图裁剪或鼠标坐标注入，必须按 `window.devicePixelRatioF()` 在
  逻辑↔物理之间换算，KWin 几何与 Qt 控件几何也不是同一矩形（含边框/标题栏/
  取整）。
- 未在 1.5 下验证的路径：鼠标坐标注入（尚未实现）、IME 候选窗位置、
  拖拽/光标图形；键盘注入已验证。
- 1080p@150% 的验证是用 KWin 强制窗口到等效逻辑尺寸，而不是真实切换显示器；
  动态缩放测试见 R1。

### R7 性能/内存（低）

1.5 下像素数为 1x 的 2.25 倍：Qt backing store、Vulkan 背景 swapchain、
  文字阴影缓存、副盘缩略图都变大/变慢；副盘在命理/山向页有 13 张预览，
  刷新成本更高。当前机器上未见卡顿；如需优化，文字阴影缓存已有 800 项上限，
  副盘按需渲染。

### R8 少数未来路径

- `NativeStyle` 的 `QToolButton` 图标绘制已改为
  `QIcon::pixmap(QSize(20,20), painter->device()->devicePixelRatioF())`；
  当前没有带图标的 QToolButton。
- 软件背景（`--screenshot`/测试的 `MainWindow(true)`）已按实际分数 DPR
  （1.5 而不是取整 2）生成缓存并标记 DPR；这是开发预览路径，不属于正常 GUI。
- 应用图标资源是单张 256×256 PNG；窗口管理器/任务栏会缩放，目前没有观察到问题。

## 5. 修复实施（2026-12-15）

1. **运行时 DPR/屏幕变化**：`MainWindow::showEvent/eventFilter/
   scheduleScreenRefresh` 已实现；跨屏或改缩放后重建导航图标、副盘缩略图并
   重新 `fitToScreen`。
2. **1080p@150% 空间约束**：新增 `app/screen_fit.h/.cpp`，主窗口最小/目标尺寸
   都不再越过可用逻辑区域；Mini 同样自适应；对话框统一钳制；完整模式删除左上
   标题，最小窗口尺寸改为元素碰撞检测，命理页 1200 宽不再发生顶栏重叠。
3. **HiDPI 位图路径**：导航图标/副盘/文字阴影原有 DPR 生成；补上工具按钮图标
   DPR、`ToolButton` 字体度量取整、软件背景分数 DPR。
4. **按需验证**：`desktop --only layout` 在真实 1.5 会话强制 1200×700（时盘/
   命理）、1256×672 与 Mini 内容尺寸截图；`desktop --only qt` 覆盖几何、
   最小窗口碰撞、帮助窗口缩小与信息条测试；完整 `desktop` scope 通过
   （2026-12-15）。
5. **仍需人工/按需验证**：真实跨屏/改缩放切换、真实 1920×1080 显示器
   1080p@150%、1.5 下的鼠标坐标注入与 IME 候选窗；1px 描边锐度是否接受
   （R3，设计取舍，未做物理像素对齐）。
6. **文档截图**：README 的界面截图仍是离屏 1x；如要反映真实观感，应在
   150% 真实桌面重新采集（不要与测试基线混用）。

## 6. 相关代码

- 字体：`app/theme/theme.cpp` 的 `Theme::uiFont/titleFont`（`setPixelSize`）；
- 屏幕适配：`app/screen_fit.h/.cpp`，以及各对话框构造结尾的
  `fit_dialog_to_screen` 调用；
- 主窗口：`app/main_window.cpp` 的 `fitToScreen()`、`refreshNavIcons()`、
  `refreshSubcharts()`、`updateResponsiveNav()`、`scheduleScreenRefresh()`；
- 位图/阴影：`app/panels/native_list.cpp`、`app/render/text_shadow.h`；
- 原生背景：`app/render/wayland_vulkan_backdrop.cpp`（fractional scale /
  viewport / `DevicePixelRatioChange`）；
- 1px 绘制样式：`app/theme/native_style.cpp`、`app/render/board_widget.cpp`、
  `app/panels/native_combo_box.cpp`、`app/panels/tool_button.cpp`。
