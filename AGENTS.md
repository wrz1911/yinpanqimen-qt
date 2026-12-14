# 阴盘奇门遁甲 · Qt/C++ —— 项目记忆

> **语言铁律（最高优先级）**
> 本项目所有会话中的思考、分析、计划、判断、错误定位与最终回复一律使用简体中文。
> 英文只允许出现在代码、命令、路径、API、标准名与第三方专有名词中。

> **会话重载先读这里**
> 1. [`README.md`](README.md)：项目入口；
> 2. [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)：架构、模块、约束、状态；
> 3. [`docs/CXX26.md`](docs/CXX26.md)：C++26/编译器矩阵；
> 4. [`CONTRIBUTING.md`](CONTRIBUTING.md)：开发与验证。
> 5. [`docs/ADR-UI-PURITY.md`](docs/ADR-UI-PURITY.md)：UI 纯化路线与边界。
> 6. [`docs/NATIVE-TEXT-POC.md`](docs/NATIVE-TEXT-POC.md)：文本栈原型数据与结论。
> 7. [`docs/AUDIT-WAYLAND-VULKAN.md`](docs/AUDIT-WAYLAND-VULKAN.md)：强制基线审核与 P0。
> 8. [`docs/ENVIRONMENT.md`](docs/ENVIRONMENT.md)：滚动版本基线与开发前检查。
> 9. [`docs/WAYLAND-VULKAN-NATIVE.md`](docs/WAYLAND-VULKAN-NATIVE.md)：原生 Wayland/Vulkan 背景方案。

> 当前阶段：最新技术实验项目；六盘型、纯 C++ UI、C++26、领域解耦均完成；
> 持续跟进 Wayland/Vulkan/Qt/C++ 新特性，不以旧平台兼容为目标。
> 已清除早期 Web 实现遗留：刻柱/起运描述纯文本化，注释与命名收敛。
> 原生消息框与多行输入已由纯 C++ 对话框替换。
> L1 自绘控件替换完成；L2 文本栈 POC 结论为保留 QTextLayout。
> 项目完全独立，运行时不依赖任何外部实现或开发期数据。

---

## 1. 项目定位

`/home/wrz/Src/yinpanqimen-qt`：Linux Wayland 原生优先的阴盘奇门 Qt/C++ 项目，
定位为最新技术实验项目（C++26 / Wayland / Vulkan）。

- `libqimen`：纯 C++ 领域核心，零 Qt，可被 CLI/WASM/其他 GUI 复用；
- `app`：Qt 6 Widgets 参考前端，纯 C++ 自绘；
- 六盘型：时盘 / 刻盘 / 心盘 / 山向 / 穿壬 / 命理；
- 私有仓库：`github.com/wrz1911/yinpanqimen-qt`；
- 许可：MIT，作者地天泰。

## 2. 硬约束

### 2.1 强制技术基线（本项目是新技术实验项目）

> 以下要求是强制的，不因旧发行版、旧编译器、旧 Qt 或旧平台兼容性而降低。

- **C++26 强制**：CMake 固定 `CXX_STANDARD 26`、`CXX_STANDARD_REQUIRED ON`；
  编译器必须支持 C++26。禁止降级到 C++23/20，禁止为兼容旧编译器删除新标准用法。
  reflection/contracts/pack indexing 等实验特性按能力宏使用，但代码、构建选项与
  能力探测必须保留；新标准特性可用即用。当前统一使用
  `std::expected`/`std::format`/`std::to_underlying`/`std::ranges`/`std::optional`。
- **旧 API 禁止**：Qt 6.12 的弃用 API 在编译期禁用
  （`QT_DISABLE_DEPRECATED_UP_TO=0x060c00`，弃用警告视为错误）；
  容器使用 `QList`，不再使用 Qt 5 名称 `QVector`；禁止重新引入
  `QRegExp`/`QTextCodec`/`QSignalMapper`/`Q_FOREACH`/`SIGNAL`/`SLOT` 等旧接口。
- **滚动系统强制**：Arch Linux 或等价滚动发行版；Qt/Wayland/KWin/Mesa/GCC/Clang
  等关键包必须为仓库最新。每次新特性开发/审核前运行
  `./tools/check_versions.sh --strict`（需要在线对比时加 `--online`），
  版本落后不得开始新特性。
- **实验项目与发行版范围**：本项目**纯属实验项目**，不是面向大众的兼容性产品，
  **不可能兼顾旧版本**。过旧发行版完全不支持；任何代码、构建脚本、检查脚本与
  文档命令都不是为旧发行版准备的，而是天生面向滚动更新发行版的最新状态。旧
  Arch 快照、LTS、stable、固定版本等落后环境不在支持范围，不提供旧版本兼容层。
  如果非要在旧环境使用，只能自行通过虚拟机/容器运行受支持的滚动环境；项目不
  为此提供适配、脚本或支持。
- **目标用户**：面向使用最新滚动 Arch + Wayland 的**开发者**，不是普通用户产品；
  不提供 X11/XWayland 兼容，不维护旧特性、旧图形栈或旧桌面回退。
- **CPU 基线**：**x86-64-v3**（AVX2/BMI1/BMI2/FMA/LZCNT/POPCNT）；
  Linux/Windows ARM64 为 **ARMv9-A**；Apple Silicon 使用 Xcode/Apple Clang
  原生 ARM64 基线。更老 CPU、32 位与其它架构一律不支持。
  构建期用 `-march=x86-64-v3`/`-march=armv9-a` 与架构守卫强制，不提供运行时回退；
  启动时还会执行 AVX2/FMA/BMI1/BMI2 或 ARM NEON/FMA 基线指令自检，
  旧硬件即使能启动也不在支持范围。
- **工具链基线**：glibc 2.44；Linux Release 启用 LTO、
  `_FORTIFY_SOURCE=3`、`_GLIBCXX_ASSERTIONS`、`-fno-plt`、
  `-fzero-call-used-regs=used`、`-ftrivial-auto-var-init=zero`、
  PIE/RELRO/NOW、stack protector/CET。
- **systemd 强制基线**：Linux 构建与桌面集成以 **systemd 262 / libsystemd 262**
  为最低基线（本机 262.2，`varlinkctl` 同版本）。单实例/进程间通信使用
  `sd-varlink` + `sd-event`，systemd user socket 是系统集成路径；
  service 使用 `Type=notify`、`sd_notify(READY=1)` 与 watchdog；低于 262
  不保证兼容，不提供非 systemd 回退，也不为旧版本写兼容层。
- **基线快照**：**2026-12-14 当前系统状态即基线**（Qt 6.12.1、Wayland 1.26、
  KWin 6.8.4、systemd 262.2、Mesa 26.3.2、GCC 16.2.1、Clang 23.1.7、
  CMake 4.5.1、Ninja 1.13.2）。从该快照开始开发，只允许滚动升级，不允许降级；
  低于该快照的版本不保证兼容。
- **Wayland 唯一平台**：Linux 桌面设计、主题、字体、DPI、输入法与截图验收
  全部以原生 Wayland 为准；**X11/XWayland 支持已移除**，xcb 正常启动直接拒绝。
- **Vulkan 强制路径**：Linux 仅使用原生 Wayland Vulkan 子表面
  （`WaylandVulkanBackdrop`）；`QRhiWidget`、`BackdropWidget`、backdrop shader、
  ShaderTools/GuiPrivate 与 `QIMEN_VULKAN_BACKDROP` 已删除。原生 Vulkan 初始化
  使用 Vulkan 1.4 core + `synchronization2`（`vkCmdPipelineBarrier2`/
  `vkQueueSubmit2`）；失败直接抛异常退出，**不回退 XWayland，也不回退软件背景**；`--screenshot`
 离屏开发模式是唯一软件背景例外。
- **Wayland 原生 Vulkan 背景**：Wayland 默认使用 `WaylandVulkanBackdrop`
  （`QWaylandApplication` + `wl_subsurface` + `VkSurfaceKHR/swapchain`），不再依赖
  `QRhiWidget` 的 texture-backed 合成（该路径已删除）；`SoftwareBackdrop`
  仅用于截图/离屏开发工具，不作为运行时回退。
- **不为兼容性降级**：不因旧发行版、旧 Qt、旧 systemd、旧编译器或旧平台而移除
  上述基线，也不添加面向更低版本的兼容分支。

### 2.2 UI 与领域约束

- **UI 纯 C++**：不使用 HTML、QSS/CSS、QML、WebEngine、`.ui`、`.html`；
- **禁止新增** `setStyleSheet`、`setHtml`、HTML 字符串生成；
- **禁止新增** `QMessageBox`、`QInputDialog`：消息框用 `dialogs/message_dialog.*`，
  多行输入用 `dialogs/text_input_dialog.*`；
- **libqimen 无 Qt/UI 类型**：不 include Qt，不使用 `QString/QColor/UiDocument`；
- **领域规则在 libqimen**：年份/大运/流年/流月/流日/流时选择、十神/神煞分类等
  不写在 UI；
- **验证脚本**：
  - `tools/check_pure_cpp.sh`：app 无 HTML/QSS/富文本控件；
  - `tools/check_core_no_qt.sh`：libqimen 无 Qt/UI 类型。

## 3. 结构

```
libqimen/                    纯 C++ 核心
├── include/qimen/           types/utf8/format/constants/model/time/
│                            engine/analysis/content/features.h
├── src/                     实现
├── third_party/tyme4cpp/    内置历法库（运行时依赖，保留 LICENSE）
└── README.md

app/                         Qt 6 Widgets
├── main.cpp / win_main.cpp
├── main_window.{h,cpp}
├── assets/                  app.qrc、帮助文本、图标、shader
├── dialogs/                 术语/详解/帮助/心盘/穿壬/消息框/文本输入
├── panels/                  导航/信息栏/四柱/工具按钮/金口诀
├── render/                  盘面/文本视图/命理表/排版
├── services/                历史/会话/单实例/路径
└── theme/                   主题/NativeStyle/标签调色板

tests/unit/                  核心单测
data/linux/                  桌面/AppStream/MIME 元数据
docs/                        ARCHITECTURE.md、CXX26.md、截图
licenses/                    运行时第三方许可
```

## 4. 构建与验证

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j8
ctest --test-dir build --output-on-failure      # 单测 + UI smoke
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
```

运行/截图：

```bash
./build/app/qimen_app
QT_QPA_PLATFORM=offscreen ./build/app/qimen_app --pan 1 --screenshot .tmp/ui.png
QT_QPA_PLATFORM=offscreen ./build/app/qimen_app --theme dark --screenshot .tmp/ui-dark.png
```

- Linux 一级平台；Windows/macOS 只在发布或用户明确要求时验证；
- 日常不构建 Windows/macOS；
- GCC 16 / Clang 23；C++26；Qt 跟随系统最新 Qt 6（本机 6.12.1）。

## 5. 环境与偏好

- 强制 Arch Linux 滚动（本机 CachyOS 仓库）；Qt/Wayland/KWin/Mesa/systemd/
  编译器必须为仓库最新，版本清单见 [`docs/ENVIRONMENT.md`](docs/ENVIRONMENT.md)；
- 每次新特性开发前运行 `./tools/check_versions.sh --strict`（必要时 `--online`），
  落后先 `pacman -Syu`；
- 基线快照（2026-12-14）：Qt 6.12.1、Wayland 1.26、KWin 6.8.4、systemd 262.2、
  CMake 4.5.1、Ninja 1.13.2、GCC 16.2.1 / Clang 23.1.7；只升不降；
- 主题：象牙白 / 暗夜黑 / 跟随系统；五行与四害语义色不变；
- UI 风格：低饱和、圆角卡片、少硬线、自然动画；
- 配置：`~/.config/DiTianTai/YinPanQiMen/settings.ini`；
- 历史：`~/.local/share/DiTianTai/YinPanQiMen/history.json`；
- 导出默认 `<文档>/奇门`；
- 提交信息用中文；一次提交一类改动。

## 6. 核心坑

1. **UTF-8 索引**：C++ `std::string` 按字节，汉字 3 字节；必须用 `qimen::utf8::`。
2. **农历十二月 bug**：`LunarMonthNames[lunarMonth % 12]` 可能为空；
   核心保留历史行为，UI 的 `LunarText` 另算。
3. **四害/门迫**：引擎字段与 UI 标记语义不同；盘面门迫用“门克宫”。
4. **值符/值使落宫**：按固定公式，不要“顺手修正”。
5. **刻盘局数**：独立公式，不是时盘结果加固定项。
6. **伏吟暗干**：只查宫 1；不要化简。
7. **tyme 头文件**：先 `#include <sstream>`；仅在 `libqimen/src/time/tyme_bridge.cpp`
   包含 `tyme/tyme.h`，避免全局 `using namespace std` 污染公开头。
8. **主题切换**：面板背景、导航图标、副盘、命理/详情都要刷新；
   `NativeStyle`/自绘控件实时读 Theme，面板调色板需显式重刷。
9. **命理表宽度**：`MingLiView` 必须扣布局边距；整格链接与 run 链接都要处理。
10. **QTextCharFormat**：`setFont` 会覆盖 weight，先字体后 bold/underline。
11. **领域层纯文本**：刻柱、起运描述直接输出纯文本，不要先生成标记再剥离；
    单测已锁定不含 `<`。
12. **对话框**：消息框/多行输入用 `dialogs/message_dialog.*`、`text_input_dialog.*`；
    不要新增 Qt 原生消息框，正文一律走 `NativeTextView`。
13. **文本栈**：主线保留 `QTextLayout`；自研 HarfBuzz/FreeType 只在 `tools/` 原型，
    数据与结论见 `docs/NATIVE-TEXT-POC.md`。
14. **长下拉菜单**：`NativeMenu` 必须限高并支持滚动；`qBound` 的 min > max 会触发
    Qt 断言 abort（年份 101 项曾复现）。菜单高度上限取屏幕可用高度的 3/4。
15. **Mini 顶栏**：时间选择器最小宽度取 `sizeHint`，窗口宽度按顶栏内容自适应；
    否则小窗会把年/月/日/时/分压到互相重叠。
16. **Wayland 背景**：Wayland 只走原生 `WaylandVulkanBackdrop`（`wl_subsurface`
    + Vulkan swapchain）；`QRhiWidget`/`BackdropWidget`/xcb 已删除。主窗口需透明，
    `board_host` 用 `SoftwareBackdrop` 并在原生 attach 成功后关闭绘制。`--screenshot` 固定软件背景
    （`QWidget::grab` 抓不到原生子表面）；正常启动失败直接抛异常，不回退。分数缩放
    走 `wp_viewporter` + `fractional-scale-v1`（buffer scale 1、viewport destination），
    父 surface 重建必须处理 `QPlatformSurfaceEvent`，不能只比较 `winId` 指针。

## 7. 许可

- 项目 MIT；
- 内置历法库许可保留在 `libqimen/third_party/tyme4cpp/LICENSE`；
- 其他运行时许可保留在 `licenses/`；
- 不把开发期外部数据或第三方私有代码提交到仓库。
