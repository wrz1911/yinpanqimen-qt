<div align="center">

# 阴盘奇门遁甲 · Qt/C++

**道家阴盘 · 六盘同参 · 纯 C++ 自绘的桌面应用**

时盘、刻盘、心盘、山向、穿壬、命理——六种盘型各臻其用；<br>
Linux 原生优先，Windows / macOS 共用同一套 C++ 核心与排版语言。

![platform](https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-0078D4?style=flat-square)
![framework](https://img.shields.io/badge/Qt-6%20Widgets-41CD52?style=flat-square)
![language](https://img.shields.io/badge/C%2B%2B-26-00599C?style=flat-square)
![license](https://img.shields.io/badge/license-MIT-blue?style=flat-square)

</div>

---

## 项目定位

一个**完全独立**的 C++ 项目：

- `libqimen` 是不依赖 Qt 的纯 C++ 领域核心，可被 CLI、WebAssembly、其他 GUI 复用；
- `app` 是 Qt Widgets 前端，界面不使用 HTML、QSS、QML 或 WebEngine；
- 盘面、文本、表格、按钮、信息栏全部由 C++ 数据模型 + `QPainter`/`QTextLayout` 绘制；
- 算法、数据与 UI 均在本仓库内维护，不再依赖任何外部参考实现。

## 支持范围

**本项目纯属实验项目**，不是面向大众的兼容性产品，**不可能兼顾旧版本**：

- 目标用户是使用最新滚动 Arch + Wayland 的**开发者**，不是普通用户；
- **CPU 最低基线：x86-64-v3；Linux/Windows ARM64 为 ARMv9-A**；
  Apple Silicon 使用 Xcode/Apple Clang 原生 ARM64 基线；更老 CPU、32 位
  与其它架构一律不支持；启动时执行基线指令自检，不做运行时回退；
- 只支持 Arch Linux 等滚动发行版的最新状态；
- **过旧发行版完全不支持**；任何代码、构建脚本、检查脚本与文档命令都不是为
  旧发行版准备的，而是天生适合滚动更新；
- 旧 Arch 快照、LTS、stable、固定版本环境不在支持范围，不提供兼容层；
- 如果非要在旧环境使用，只能**自行通过虚拟机/容器运行受支持的滚动环境**；
  项目不为此提供适配、安装脚本或支持。
- **X11/XWayland 完全不支持，旧特性不维护**；正常启动只接受原生 Wayland +
  原生 Vulkan，初始化失败直接抛异常退出，不回退任何旧图形路径。

## 当前状态

- `libqimen`：六盘型、八字、大运、神煞、心盘、金口诀全部打通；
- Qt Widgets 六盘型界面完成，纯 C++ UI 迁移与 C++26 审核已完成；
- 强制基线：C++26、Wayland 唯一、原生 Vulkan、systemd 262；
- Vulkan 1.4 + `synchronization2`/`vkQueueSubmit2`；systemd `Type=notify`
  + watchdog；C++23 `std::stacktrace` 致命错误回溯；Linux 工具链加固；
- glibc 2.44 + `_FORTIFY_SOURCE=3`、libstdc++ `_GLIBCXX_ASSERTIONS`、
  Release LTO、`-fno-plt`、调用寄存器清零、自动变量零初始化；
- Qt 6.12 弃用 API 在编译期禁用，弃用警告视为错误；容器统一使用 `QList`；
  C++ 侧使用 `std::expected`/`std::format`/`std::to_underlying`/`std::ranges`；
- Wayland 只启用原生 Vulkan 背景（`wl_subsurface` + swapchain）；
  `QRhiWidget`/`BackdropWidget`/X11/xcb 路径已删除；
- 原生背景支持 `fractional-scale-v1`/`viewporter` 分数缩放与
  `QPlatformSurfaceEvent` 生命周期重建；
- 单实例已迁移到 `sd-varlink` + systemd user socket；项目代码与链接不再直接
  依赖 D-Bus（Qt6Gui 自身仍会带入 `libQt6DBus`，属 Qt 内部依赖）；
- 自带单测与六盘型 UI smoke；Linux 为一级平台；
- Windows / macOS 共用同一套代码，发布前需各自验证。

## 六盘

| 盘型 | 取义 |
|---|---|
| **时盘** | 按时辰起局。阴阳遁、局数、旬首、值符值使、驿马空亡，一眼俱全 |
| **刻盘** | 一刻一盘，以刻柱干支起局。择时而动，细入毫芒 |
| **心盘** | 以心意起局：亲手布置宫位符号，自动推演全盘 |
| **山向** | 24 山 360°，按向角度逐度排盘，13 副盘同屏纵览 |
| **穿壬** | 奇门穿大六壬，两式合参 |
| **命理** | 以出生时间起盘，四柱十神、大运流年一应俱全 |

## 界面

![当前界面（浅色）](docs/screenshots/widgets-light.png)

> 截图由离屏渲染生成；深色版见
> [`docs/screenshots/widgets-dark.png`](docs/screenshots/widgets-dark.png)。

设计约束：

- **四区布局**：左导航 · 顶部时间/盘型输入 · 中央九宫盘面 · 右侧信息面板；
- **纯 C++ 外观**：无 QSS/HTML；主题由 `Theme` + `NativeStyle` + `QPalette` 驱动；
- **盘面语言**：五行着色、四害标记（击刑/入墓/门迫/空亡）、三宫通气；
- **键盘优先**：`1`–`6` 切换盘型，`←`/`→` 时间步进，`Esc` 取消选中；
- **不打断阅读**：宫位详情常驻右侧；双击才打开完整详解。

## 结构

```
libqimen/         纯 C++ 领域核心（零 Qt）
  include/qimen/  engine / model / content / analysis
  src/            实现与内部单测
app/              Qt Widgets 前端
  assets/         qrc / 图标 / shader / 帮助文本
  dialogs/        术语、宫位详解、帮助、心盘、穿壬、消息框、文本输入
  panels/         导航、信息栏、四柱、工具按钮、金口诀
  render/         盘面、文本视图、命理表、排版
  services/       历史、会话、单实例、路径
  theme/          主题、NativeStyle、标签调色板
  main_window.*   窗口组装
tests/            自带单测与 UI smoke
docs/             架构与 C++26
```

详细模块职责、数据流与工程约束见 [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)。

## 技术栈

**强制技术基线**：本项目是最新技术实验项目，不面向旧发行版/旧编译器做兼容。

- **发行版范围**：本项目**纯属实验项目，不可能兼顾旧版本**；只支持 Arch Linux
  等滚动发行版的最新状态，**过旧发行版完全不支持**。任何代码、构建脚本、检查
  脚本与文档命令都不是为旧发行版准备的，而是天生适合滚动更新；旧快照、LTS、
  stable、固定版本环境不在支持范围，不提供兼容层；旧环境只能自行用虚拟机/
  容器运行受支持的滚动环境；
- **C++26 强制**：CMake 固定 C++26，禁止降级到 C++23/20；
- **滚动系统强制**：Arch Linux 或等价滚动发行版；关键包必须最新，开发前运行
  `./tools/check_versions.sh --strict`；
- **systemd 强制基线**：systemd 262 / libsystemd 262（本机 262.2），单实例/
  Varlink 使用 `sd-varlink` + `sd-event`；低于 262 不保证兼容，不提供非 systemd
  回退；
- **基线快照**：2026-12-14 当前系统状态即开发基线，只允许滚动升级，不允许降级；
  低于该快照的版本不保证兼容；
- **Wayland 唯一平台**：主题、DPI、输入法与截图验收只支持原生 Wayland；
  **X11/XWayland 支持已移除**，xcb 正常启动直接拒绝；
- **Vulkan 强制路径**：Linux 仅使用 `WaylandVulkanBackdrop` 原生 Vulkan 子表面；
  `QRhiWidget`/`BackdropWidget`/backdrop shader/ShaderTools/GuiPrivate 已删除；
  原生初始化失败直接抛异常退出，不回退 XWayland/软件背景；`--screenshot`
  离屏开发模式是唯一软件背景例外。

| 项 | 选择 |
|---|---|
| 语言 | **C++26（强制基线，不降级）**；GCC 16 / Clang 23 / MSVC `/std:c++latest` |
| UI | Qt 6 Widgets；`QPainter` / `QTextLayout` 自绘，不使用 HTML/QSS/QML |
| 构建 | CMake ≥ 3.25，Ninja |
| Qt | 跟随系统最新 Qt 6（本机验证 6.12.1） |
| 历法 | [tyme4cpp](https://github.com/6tail/tyme4cpp)（MIT，内置） |
| 测试 | CTest、单测、六盘型 UI smoke、截图回归 |
| 平台 | **Arch Linux 滚动最新 + Wayland 唯一**；**x86-64-v3 / ARMv9-A 最低**；Apple Silicon 原生支持；X11/XWayland 已移除；Windows x64/ARM64、macOS 二级 |
| 渲染 | Wayland 原生 Vulkan 子表面（分数缩放/生命周期）；`SoftwareBackdrop` 仅离屏截图 |
| 系统集成 | **systemd 262 强制基线**；单实例使用 sd-varlink + systemd user socket |

C++26 实践与编译器矩阵见
[`docs/CXX26.md`](docs/CXX26.md)：C++26 是强制基线，不维护 C++23/20 回退；
实验特性按能力宏启用但代码与探测保留；`std::expected`/`std::format` 等按实际标准标注。

## 构建与运行

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./tools/check_versions.sh --strict   # 开发前检查滚动版本
./build/app/qimen_app
```

- 默认 Mini 窗口；`--full` 打开完整窗口；
- `--screenshot out.png` 为开发截图（软件背景，便于 `QWidget::grab`）；
- 正常启动必须原生 Wayland + Vulkan；失败抛异常退出，**不回退 XWayland**。
- 单实例：直接运行会在 `$XDG_RUNTIME_DIR/yinpanqimen/instance.varlink`
  自行监听；安装并启用 systemd user socket 后可由 socket 按需启动：

```bash
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
sudo cmake --install build
systemctl --user daemon-reload
systemctl --user enable --now qimen-app.socket
varlinkctl info "$XDG_RUNTIME_DIR/yinpanqimen/instance.varlink"
```

- 项目代码/链接不再直接依赖 D-Bus；Qt6Gui 自身仍会带入 `libQt6DBus`，
  这是 Qt 内部依赖，不是本项目的单实例通道。

回归：

```bash
ctest --test-dir build --output-on-failure
# 单测 + 六盘型 UI smoke
```

纯 C++/解耦检查：

```bash
./tools/check_pure_cpp.sh      # app 无 HTML/QSS/WebKit/Qt 富文本依赖
./tools/check_core_no_qt.sh    # libqimen 无 Qt/UI 类型
```

## 文档

- 架构与工程约束：[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)
- C++26 与编译器：[`docs/CXX26.md`](docs/CXX26.md)
- 环境与版本基线：[`docs/ENVIRONMENT.md`](docs/ENVIRONMENT.md)
- 贡献指南：[`CONTRIBUTING.md`](CONTRIBUTING.md)

## 许可

项目以 MIT 发布，作者地天泰。

运行所需第三方组件的许可文件保留在 `licenses/` 与
`libqimen/third_party/tyme4cpp/LICENSE`；这些文件不参与构建逻辑，只用于合规。

---

MIT License · 作者：地天泰
