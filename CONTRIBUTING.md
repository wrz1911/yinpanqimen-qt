# 贡献指南

## 开发

- **支持范围**：本项目**纯属实验项目，不可能兼顾旧版本**；只支持 Arch Linux
  等滚动发行版的最新状态，**过旧发行版完全不支持**。任何代码、构建脚本、
  检查脚本与文档命令都不为旧发行版准备；旧快照/LTS/stable/固定版本不在支持
  范围，不提供兼容层。旧环境只能自行用虚拟机/容器运行受支持的滚动环境。
- **目标用户**：使用最新滚动 Arch + Wayland 的开发者；**X11/XWayland 与旧特性
  完全不支持**，正常 GUI 初始化失败直接抛异常，不回退。
- **CPU 基线**：x86-64-v3；Linux/Windows ARM64 为 ARMv9-A；Apple Silicon
  走 Xcode/Apple Clang 原生 ARM64。更老 CPU 与其它架构不保证可运行。
- 开发前先运行 `./tools/check_versions.sh --strict`：Arch 滚动最新、关键包版本
  必须满足 [`docs/ENVIRONMENT.md`](docs/ENVIRONMENT.md) 的最低要求；落后先
  `pacman -Syu`；
- 系统基线：**systemd 262 / libsystemd 262**（本机 262.2）；单实例/Varlink
  使用 `sd-varlink`/`sd-event`；低于 262 不保证兼容，不写非 systemd 回退；
- 语言：**C++26 强制**；构建：CMake ≥ 3.25 + Ninja；禁止降级到 C++23/20；
- Qt：只维护 6.12 基线；编译期禁用 6.12 及更早弃用 API，
  弃用警告视为错误；禁止 `QVector`/`QRegExp`/`QTextCodec`/`Q_FOREACH` 等旧接口；
- 平台：**Wayland 唯一**；**X11/XWayland 支持已移除**，xcb 正常启动直接拒绝；
- 渲染：**原生 Wayland Vulkan 是唯一路径**；`WaylandVulkanBackdrop`
  （`wl_subsurface` + Vulkan swapchain）；`QRhiWidget`/`BackdropWidget`/
  backdrop shader/ShaderTools/GuiPrivate 已删除，不得重新引入；
  `SoftwareBackdrop` 仅回退/截图；
- 核心：`libqimen` 不依赖 Qt/UI 类型；
- 前端：Qt 6 Widgets，不使用 HTML/QSS/QML/WebEngine；
- 领域规则放 `libqimen`，UI 只做布局、颜色、字体、动画与绘制；
- 新增运行时依赖、改变算法口径：先写清理由与影响，再改代码。

### 强制技术基线

这是最新技术实验项目，不面向旧发行版/旧编译器做兼容：

- 系统：Arch Linux 或等价滚动发行版；关键包必须为仓库最新；
- systemd：262 / libsystemd 262 为强制最低版本；2026-12-14 当前状态即基线，
  只允许滚动升级，低于基线不保证兼容；
- 不得降低 CMake 的 C++ 标准或删除 C++26 特性探测；
- 不得因旧平台或旧 Qt 删除 Wayland/Vulkan 路径；
- 正常 Wayland 必须原生 Vulkan 成功；失败直接抛异常，不回退；
- `--screenshot` 固定走软件背景（`QWidget::grab` 抓不到原生子表面），
  原生路径验收用桌面截图（spectacle/grim）。

## 代码结构

- 架构、模块与约束：[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)
- C++26/编译器：[`docs/CXX26.md`](docs/CXX26.md)

## 测试

```bash
cmake -S . -B build -G Ninja
cmake --build build -j8
ctest --test-dir build --output-on-failure
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
./tools/check_versions.sh --strict
```

- `tests/unit`：核心单测；
- `qimen_ui_smoke_*`：六盘型离屏截图 smoke；
- Wayland 验收：在原生 Wayland 会话运行主程序；xcb 启动必须失败；
  颜色验收用活动窗口截图采样，不用 `--screenshot` 代替原生路径；
- 不把开发期外部数据、测试快照或第三方私有代码提交到仓库。

## 提交

- 一次提交只做一类改动；
- UI/领域层边界变化要同步文档；
- 项目 MIT；内置历法库与 Qt 的许可文件保留。

## 文档

- 项目入口：[`README.md`](README.md)
- 不提交开发期外部数据、截图或测试快照。
