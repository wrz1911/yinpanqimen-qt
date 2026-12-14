# 架构与工程约束

> 更新：2026-12-14
> 项目完全独立；本文合并了原架构、代码地图、状态、纯 C++ UI 与领域层审核内容。

## 1. 定位

- `libqimen`：纯 C++ 领域核心，零 Qt，可被 CLI/WASM/其他 GUI 复用；
- `app`：Qt 6 Widgets 前端，纯 C++ 自绘，不使用 HTML/QSS/QML/WebEngine；
- 六盘型：时盘 / 刻盘 / 心盘 / 山向 / 穿壬 / 命理；
- **强制技术基线**：Arch 滚动最新、C++26（不降级）、Wayland 唯一、原生 Vulkan、
  systemd 262 / libsystemd 262；
- Qt 6.12 弃用 API 编译期禁用，弃用警告视为错误；容器统一 `QList`；
- **目标用户**：使用最新滚动 Arch + Wayland 的开发者，不是普通用户；
  X11/XWayland、旧图形栈与旧特性完全不支持；
- **CPU 基线**：x86-64-v3；Linux/Windows ARM64 为 ARMv9-A；Apple Silicon
  使用 Xcode/Apple Clang 原生 ARM64；启动时自检代表指令，不提供运行时回退；
- **发行版范围**：本项目纯属实验项目，不可能兼顾旧版本；只支持滚动发行版最新
  状态，**过旧发行版完全不支持**，任何代码/脚本都不为旧发行版准备；旧环境只能
  自行用虚拟机/容器运行受支持的滚动环境；
- Linux 一级平台（Wayland 为准）；Windows/macOS 共用同一套代码，发布前单独验证。

## 2. 分层

```
libqimen（零 Qt）
  engine / model / constants / content / analysis
        │ 只读领域数据
        ▼
app（Qt Widgets）
  dialogs / panels / render / services / theme
        │
        ▼
Qt：窗口、事件、输入法、无障碍、QTextLayout、QPainter
```

- `libqimen` 不知道颜色、字体、表格列宽、链接协议；
- `app` 不计算大运/流年/流月/流日/流时规则，只把它们映射成 `UiDocument`。

## 3. 目录与模块

```
libqimen/
├── include/qimen/  types/utf8/format/constants/model/time/engine/analysis/content
├── src/
└── third_party/tyme4cpp/   历法库（运行时依赖，保留许可）

app/
├── main.cpp / win_main.cpp
├── main_window.{h,cpp}     窗口组装、导航、信息栏、侧栏
├── assets/                 app.qrc、帮助文本、图标、shader
├── dialogs/                术语/详解/帮助/心盘/穿壬/消息框/文本输入
├── panels/                 导航/信息栏/四柱/工具按钮/金口诀
├── render/                 盘面/文本视图/命理表/排版
├── services/               历史/会话/单实例/路径
└── theme/                  主题/NativeStyle/标签调色板

tests/unit/                 核心单测
data/linux/                 桌面/AppStream/MIME 元数据
licenses/                   运行时许可
```

| 模块 | 职责 |
|---|---|
| `main_window.*` | 窗口组装、主题切换刷新 |
| `theme/theme.*` | 颜色/字体、`QPalette`、主题模式 |
| `theme/native_style.*` | QProxyStyle：按钮/Combo/Spin/LineEdit/Tab/滚动条 |
| `theme/label_role_filter.*` | `QLabel[role]` → `QPalette` |
| `render/native_document.h` | `UiRun/UiBlock/UiDocument` |
| `render/native_text_view.*` | 只读文本：QTextLayout 排版、滚动、链接 |
| `render/typography.h` | 弹窗/详情统一字号与段距 |
| `render/mingli_tables.*` | 命理表结构与配色 |
| `render/mingli_view.*` | QTableView + QTextLayout delegate |
| `render/board_widget.*` | 九宫盘面、选择与动画 |
| `panels/*` | 导航、信息栏、四柱、工具按钮、金口诀 |
| `dialogs/*` | 术语/详解/帮助/心盘/穿壬/消息框/文本输入 |
| `services/*` | 历史、会话、单实例、路径 |

详细渲染流：

```
UiDocument -> UiBlock -> UiRun
  ├─ NativeTextView：QTextLayout + QPainter + 链接命中
  └─ MingLiDelegate：逐单元格 QTextLayout
```

命理数据流：

```
ChartData.ming_li
  ├─ qimen::analysis::build_mingli_view（选择/年龄/流月起点/流日时）
  └─ build_mingli_tables（app：表格结构与颜色）
       └─ MingLiView（QTableView + delegate）
```

## 4. 纯 C++ UI 约束

- 不使用 HTML、QSS/CSS、`.ui`、`.html`、QML、WebEngine；
- 禁止 `setStyleSheet`、`setHtml`、HTML 字符串生成；
- 消息框、多行输入由 `MessageDialog`/`TextInputDialog` 自绘，不使用 Qt 原生对话框；
- 外观由 `QPainter`/`QTextLayout`、`NativeStyle`、`QPalette` 完成；
- 输入控件保留 Qt 输入法/无障碍行为，只自绘外观；
- 系统原生 `QFileDialog` 作为平台例外；
- 静态检查：`tools/check_pure_cpp.sh`。

## 5. libqimen 边界

- 不 include 任何 Qt 头文件；
- 不使用 `QString/QColor/UiDocument`；
- 年份/大运/流年/流月/流日/流时选择、十神/神煞分类等规则在领域层；
- UI 只做布局、颜色、字体、动画、链接导航；
- 静态检查：`tools/check_core_no_qt.sh`。

## 6. 主题与控件

- `Theme` 维护颜色/字体并写入 `QPalette`；
- `NativeStyle` 实时读 Theme；
- `LabelRoleFilter` 响应 `Theme::changed`；
- `MainWindow` 在主题切换时重刷面板背景、导航图标、副盘、命理/详情；
- 没有样式表；面板背景由调色板/自绘承担。

## 7. 当前状态

- 六盘型、八字/大运/神煞、心盘、金口诀、内容数据完成；
- 纯 C++ UI、C++26、领域解耦审核完成；
- 强制基线：C++26、Wayland 唯一、原生 Vulkan；
- systemd 262 / libsystemd 262 为强制基线；2026-12-14 当前快照即起点，
  单实例使用 `sd-varlink` + systemd user socket；项目不再直接链接 D-Bus
  （Qt6Gui 仍可能带入系统级 libQt6DBus）；
- Wayland 默认 `WaylandVulkanBackdrop`（原生 `wl_subsurface` + Vulkan swapchain），
  X11/xcb、QRhiWidget 与 `BackdropWidget` 已移除；`SoftwareBackdrop` 仅回退/截图；
- 自带核心单测 + 六盘型 UI smoke；
- 已知例外：Qt 输入控件/平台文件对话框、`NativeTextView` 只读、Windows/macOS 未在本机验证。
- 原生消息框与多行输入已替换为纯 C++ 对话框。

## 8. 构建与验证

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j8
ctest --test-dir build --output-on-failure
./tools/check_versions.sh --strict
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
```

- `ctest`：核心单测 + 6 个 UI smoke；
- GCC 16 / Clang 23；
- Linux 构建只包含原生 Wayland Vulkan 背景（无 RHI/xcb 开关）；
- 正常启动验收：原生 Wayland + 原生 Vulkan 成功；失败抛异常退出，不回退
  XWayland/软件背景；`--screenshot` 离屏开发模式固定软件背景；
- C++26 详见 [`CXX26.md`](CXX26.md)。

## 9. 文档

- 入口：[`../README.md`](../README.md)
- C++26：[`CXX26.md`](CXX26.md)
- 强制基线审核：[`AUDIT-WAYLAND-VULKAN.md`](AUDIT-WAYLAND-VULKAN.md)
- 环境与版本：[`ENVIRONMENT.md`](ENVIRONMENT.md)
- 原生 Wayland/Vulkan：[`WAYLAND-VULKAN-NATIVE.md`](WAYLAND-VULKAN-NATIVE.md)
- 贡献：[`../CONTRIBUTING.md`](../CONTRIBUTING.md)
- 项目记忆：[`../AGENTS.md`](../AGENTS.md)
