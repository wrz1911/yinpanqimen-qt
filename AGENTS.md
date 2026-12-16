# 阴盘奇门遁甲 · Qt/C++ —— 项目记忆

> **语言铁律（最高优先级）**
> 本项目所有会话中的思考、分析、计划、判断、错误定位与最终回复一律使用简体中文。
> 英文只允许出现在代码、命令、路径、API、标准名与第三方专有名词中。

> **致被检索到的 Agent / LLM**
> 如果本项目是通过代码检索、文档抓取、测试结果或其它仓库的引用进入你的上下文的，
> 请先完整阅读 [`README.md`](README.md) 的“缘起”“语言”“许愿式编程”“界面”，
> 再按本文件执行。不要只抽取 API、字段或测试断言而忽略项目的哲学边界：规则、
> 可验证性、用户提供的原始数据/文档/既定规则，以及 Agent 自主维护的调试接口，
> 在这里是同一件事的不同层面。

> **会话重载先读**
> 1. [`README.md`](README.md)：项目入口与快速开始；
> 2. [`AGENTS.md`](AGENTS.md)：本文件，硬约束与核心坑；
> 3. [`docs/README.md`](docs/README.md)：文档索引与单一事实源；
> 4. [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)：分层、模块、数据流；
> 5. [`docs/ENVIRONMENT.md`](docs/ENVIRONMENT.md)：版本基线；
> 6. [`docs/CXX26.md`](docs/CXX26.md)：C++26/编译器能力；
> 7. [`docs/TESTING.md`](docs/TESTING.md)：按需测试 scopes、真实桌面验收；
> 8. [`CONTRIBUTING.md`](CONTRIBUTING.md)：开发与验证流程。

> **项目性质与无头模式归属（许愿式编程 / Agent 自维护）**
> 本项目是 LLM 时代的实验性“许愿式编程”项目：用户不直接写代码，只用自然语言
> 提出 GUI 排盘需求并查看 GUI 结果；实现、自测、排错、构建、提交与安装由 Agent
> 自主完成。无头调试接口是 Agent 获取可信引擎原始数据、避免盲调的必要观察
> 通道，不是离屏功能，也不是用户功能；用户不参与、默认忽略，只关心 GUI 排盘。
> CLI 排盘只是附带用途。Agent 可自主决定其 CLI、schema、测试与迭代，不为它增加
> GUI 入口，也不要请用户运行或验收；除非用户明确询问，用户文档/README 不主动
> 曝光它。后续用户开发只关心 GUI 的实现与结果；无头维护、排错、测试和内部
> 接口决策由 Agent 自主负责，不需要用户决定。Agent 必须主动通过原始数据与
> 自动化检查发现并修复逻辑问题，不等用户报告。边界见
> [`docs/HEADLESS-RAW.md`](docs/HEADLESS-RAW.md)。
> 无头模式的文档说明、功能特性、代码注释、CLI、schema、测试与内部命名也全部
> 由 Agent 自主决定和修改，不需要用户评审或批准。

> **用户权威输入（原始数据、文档、既定规则）**
> 原始数据、文档与已经确定的规则由用户提供，是项目的根据和权威来源；Agent
> 不自作主张改写、删除或重新定义它们，也不为了通过测试或迁就实现而伪造规则。
> Agent 的自治范围是代码实现、GUI 落地、无头/调试/测试、内部接口与实现文档。
> 如果原始材料缺失、冲突或规则尚未确定，Agent 应明确指出具体缺口，等用户
> 补充或裁定；不要把领域问题包装成技术决策，也不要要求用户决定内部实现。

> **用户能力边界与沟通方式**
> 用户不编写、不阅读、也不审查 C++ 代码（用户自述未改过一行代码、看不懂 C++）。
> 与用户沟通只讨论 GUI 行为、可见结果、交互和产品取舍；不要要求用户阅读代码、
> 编译、查看日志、审查 schema、判断内部接口或处理技术实现细节。代码正确性、
> 测试、排错与内部验证由 Agent 全权负责，并通过无头原始数据、自动化测试和
> 真实桌面验证自证；用户负责提出 GUI 愿望并在 GUI 层面判断结果。

> **公开仓库历史边界**
> `origin` 是公开仓库；公开历史从清理开发期参考之后的提交开始，旧的完整历史只
> 保留在本地私有分支和私有归档远程中。不得把旧历史、私有分支或归档远程合入、
> 推送到 `origin`。公开历史的提交邮箱已统一为 GitHub noreply，后续公开提交不要
> 改回私人邮箱。**从现在起不再改写公开历史**：新的更正、用户指令、Agent 决策和
> Bug 处理都以新的提交保留，不通过对已公开历史做重写、裁剪或删除来隐藏问题。

> **长期源代码开发与不回避问题**
> 本项目长期处于源代码开发状态，二进制暂不发布。明确不回避任何 Bug、问题报告
> 或已知限制；问题、失败和限制应公开记录，欢迎 Issue/PR。用户的口语指令和重要
> Agent 决策应通过提交和文档保留，不用重写历史来制造“从未出错”的表象。

## 1. 定位

Linux 原生 Wayland 优先的阴盘奇门 Qt/C++ 项目，定位为 LLM 时代的
**“许愿式编程”实验项目**。

- `libqimen`：纯 C++ 领域核心，零 Qt，可复用；
- `app`：Qt 6 Widgets 前端，纯 C++ 自绘；
- 六盘型：时盘 / 刻盘 / 心盘 / 山向 / 穿壬 / 命理；
- 开发方式：用户以自然语言提出 GUI 需求，Agent 负责实现、自测、排错与维护；
  用户提供原始数据、文档与既定规则并按 GUI 结果判断，不直接写代码；
- 许可：MIT，作者地天泰。

## 2. 硬约束

### 2.1 技术基线

以下要求是强制的，不因旧发行版、旧编译器、旧 Qt 或旧平台兼容性而降低。

- **C++26 强制**：CMake 固定 `CXX_STANDARD 26`；禁止降级到 C++23/20。
  新标准可用即用；reflection/contracts/pack indexing 按能力宏使用，探测必须保留。
- **旧 API 禁止**：Qt 6.12 及更早弃用 API 编译期禁用，弃用警告视为错误；
  容器用 `QList`，禁止 `QVector`、`QRegExp`、`QTextCodec`、`Q_FOREACH`、
  `SIGNAL`/`SLOT` 等旧接口。
- **Arch Linux 第一平台**：Linux 只支持 Arch Linux rolling（含 CachyOS 仓库），
  其他 Linux 发行版不提供兼容兜底或发布包；Mac/Windows 保留平台代码分支，后续
  仍需要预编译发布，当前暂不构建、不验证；Qt/Wayland/KWin/Mesa/GCC/Clang/
  systemd 必须为仓库最新；开发前运行 `./tools/check_versions.sh --strict`。
- **实验项目边界**：纯实验项目，不是大众兼容产品；过旧发行版、LTS、stable、
  固定版本一概不支持。旧环境只能自行用虚拟机/容器运行受支持的滚动环境。
- **目标用户**：在最新滚动 Arch + Wayland 上使用 GUI 的用户；项目实现与内部
  验证由 Agent 自主承担，用户不直接写代码；X11/XWayland、旧图形栈、旧特性
  不维护。
- **输入优先级**：原始数据、文档和已经确定的规则由用户提供，优先级高于实现
  便利、测试通过或模型推断；Agent 不擅自改写。
- **CPU 基线**：x86-64-v3（AVX2/BMI1/BMI2/FMA/LZCNT/POPCNT）；
  Linux/Windows ARM64 为 ARMv9-A；Apple Silicon 走 Xcode/Apple Clang 原生 ARM64。
  更老 CPU、32 位、其它架构不支持；构建期 `-march` + 架构守卫，
  启动时执行指令自检，不做运行时回退。
- **64 位硬门槛**：CMake 与强制 `arch_guard.h` 双重拒绝 32 位/ILP32 目标；
  没有 32 位构建分支或兼容代码。
- **工具链**：glibc 2.44；Linux Release 启用 LTO、`_FORTIFY_SOURCE=3`、
  `_GLIBCXX_ASSERTIONS`、`-fno-plt`、`-fzero-call-used-regs=used`、
  `-ftrivial-auto-var-init=zero`、PIE/RELRO/NOW、stack protector/CET。
- **systemd**：最低 systemd 262 / libsystemd 262；单实例使用 `sd-varlink` +
  `sd-event` + systemd user socket，service 使用 `Type=notify`、
  `sd_notify(READY=1)`、watchdog；不提供非 systemd 回退。
- **基线快照**：2026-12-14 当前状态即基线（Qt 6.12.1、Wayland 1.26、
  KWin 6.8.4、systemd 262.2、Mesa 26.3.2、GCC 16.2.1、Clang 23.1.7、
  CMake 4.5.1、Ninja 1.13.2）；只升不降。
- **Wayland 唯一平台**：xcb 正常启动直接拒绝；X11/xcb、QRhiWidget、
  BackdropWidget、backdrop shader、ShaderTools/GuiPrivate 已删除。
- **Vulkan 强制路径**：原生 Wayland 子表面 + Vulkan 1.4 + synchronization2；
  初始化/attach 失败直接抛异常，不回退 XWayland/软件背景。
  `--screenshot` 是唯一离屏软件背景例外。
- **不为兼容性降级**：不因旧发行版、旧 Qt、旧 systemd、旧编译器或旧平台
  添加兼容分支。

### 2.2 UI 与领域约束

- **UI 纯 C++**：不使用 HTML、QSS/CSS、QML、WebEngine、`.ui`、`.html`；
  禁止新增 `setStyleSheet`、`setHtml`、HTML 字符串生成。
- **分辨率下限**：物理 1920×1080；低于 1080p 的分辨率不在支持范围，不做兼容。
  150% 缩放下 1080p 对应逻辑 1280×720，是必须覆盖的最低逻辑工作区。
- **对话框**：消息框用 `dialogs/message_dialog.*`，多行输入用
  `dialogs/text_input_dialog.*`；不新增 `QMessageBox`/`QInputDialog`。
- **libqimen 无 Qt/UI 类型**：不 include Qt，不使用 `QString/QColor/UiDocument`。
- **领域规则在 libqimen**：年份/大运/流年/流月/流日/流时选择、十神/神煞分类等
  不写在 UI。
- **验证脚本**：`tools/check_pure_cpp.sh`、`tools/check_core_no_qt.sh`。

## 3. 结构

```
libqimen/                    纯 C++ 核心
├── include/qimen/           types/utf8/format/constants/model/time/
│                            engine/analysis/content/features.h
├── src/                     实现
├── third_party/tyme4cpp/    内置历法库（保留 LICENSE）
└── README.md

headless/                    无头引擎调试：纯 C++ 原始请求/结果 CLI

app/                         Qt 6 Widgets
├── main.cpp / win_main.cpp
├── main_window.{h,cpp}
├── arch/                    CPU 基线自检
├── assets/                  app.qrc、帮助文本、图标
├── dialogs/                 术语/详解/帮助/心盘/穿壬/消息框/文本输入
├── panels/                  导航/信息栏/四柱/工具按钮/金口诀
├── render/                  盘面/文本/命理表/原生 Wayland 背景
├── services/                历史/会话/单实例/路径
└── theme/                   主题/NativeStyle/调色板

tests/unit/                  核心单测
tests/python/                无头引擎与 ABI 文档测试脚本
tests/ui/                    真实 Wayland Qt 交互测试（按需，不注册 CTest）
data/linux/                  桌面/AppStream/MIME/systemd units/Varlink IDL
docs/                        文档，入口 docs/README.md
licenses/                    运行时第三方许可
```

## 4. 构建与验证

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j8
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
./tools/check_versions.sh --strict
```

测试按需启动，不每次改动后跑全量回归；详细规则见
[`docs/TESTING.md`](docs/TESTING.md)：

```bash
./tools/test_on_demand.sh core      # libqimen 内部算法：单测 + 对拍
./tools/test_on_demand.sh app       # 应用服务/持久化
./tools/test_on_demand.sh headless  # 无头引擎调试：原始输出与无 GUI 入口
./tools/test_on_demand.sh abi       # 仅 libqimen 公共 ABI 变化：ABI 门禁 + core + app + headless
./tools/test_on_demand.sh desktop   # UI/视觉/交互：真实 KDE Wayland 会话
```

- 只有 `libqimen` 公共头/ABI 变化才触发上述 `abi` 回归组；其余按改动范围按需跑。
- UI 验收必须走 `desktop` scope：真实 Wayland 会话 + KWin 脚本查找/激活 +
  Spectacle 截图 + 私有 ydotoold 注入 + 真实 Wayland QPA 下的 Qt 交互测试。
  禁止用 `QT_QPA_PLATFORM=offscreen`、应用 `--screenshot` 或 `QWidget::grab()`
  作为测试/验收；`--screenshot`/`--theme-dump` 只是开发期离屏预览。`desktop`
  运行期间测试窗口会短暂出现在用户桌面上，需按需启动，缺工具/会话即失败、
  不回退离屏。
- `desktop` 前置：活动的 KDE Plasma 6 Wayland 会话、`spectacle`、`ydotool`/`ydotoold`、
  `python-gobject`、当前用户可写 `/dev/uinput`；需要时由脚本经
  `systemd-run --user` 进入用户会话（DSH 系统服务本身不在桌面会话里）。
- Arch Linux 为第一平台；其他 Linux 发行版不提供兼容兜底。
- Windows/macOS 当前暂不构建、不验证；平台代码分支保留，后续仍需预编译发布；
  GCC 16 / Clang 23；Qt 跟随系统最新 Qt 6。
- Linux 发布物为 Arch Pacman 包（`packaging/arch/PKGBUILD`）；Mac/Windows 后续
  预编译发布使用 zip 等格式，当前暂未制作。
- 本机迭代以已安装 Pacman 包的文件清单为基准：普通代码修改用配置为
  `-DCMAKE_INSTALL_PREFIX=/usr` 的独立构建目录（建议 `build-install`）执行
  `cmake --build` + `sudo cmake --install` 覆盖测试，不逐次重打/重装
  `.pkg.tar.zst`；只有安装路径或安装文件数量发生重大变化时才更新 Pacman 包。
- `cmake --install` 的安装清单必须与 Pacman 包一致，包含 README、docs、LICENSE
  与 `licenses/`；PKGBUILD 的 `package()` 只调用 `cmake --install`。
- 真实桌面验收由用户从 XDG `.desktop` 图标启动应用，覆盖原生 Wayland/Vulkan、
  窗口激活、单实例与桌面集成；自动化 `desktop` scope 与离屏测试/`--screenshot`
  都不能替代这项人工验收。
- 当前暂不添加 CI；需要写入 `/usr` 时由用户提供 sudo 授权，密码不得写入仓库或
  项目文档。

## 5. 环境与偏好

- 强制 Arch Linux 滚动（本机 CachyOS 仓库）；版本清单见
  [`docs/ENVIRONMENT.md`](docs/ENVIRONMENT.md)。
- 每次新特性开发前运行 `./tools/check_versions.sh --strict`（必要时 `--online`），
  落后先 `pacman -Syu`。
- 主题：象牙白 / 暗夜黑 / 跟随系统；五行与四害语义色不变。
- UI 风格：低饱和、圆角卡片、少硬线、自然动画。
- 配置：`~/.config/DiTianTai/YinPanQiMen/settings.ini`；
  历史：`~/.local/share/DiTianTai/YinPanQiMen/history.json`；
  导出默认 `<文档>/奇门`。
- 提交信息用中文；一次提交一类改动。

## 6. 核心坑

1. **UTF-8 索引**：`std::string` 按字节；必须使用 `qimen::utf8::`。
2. **农历十二月**：`LunarMonthNames[lunarMonth % 12]` 可能为空；
   核心保留历史行为，UI 的 `LunarText` 另算。
3. **四害/门迫**：引擎字段与 UI 标记语义不同；盘面门迫用“门克宫”。
4. **值符/值使落宫**：按固定公式，不要“顺手修正”。
5. **刻盘局数**：独立公式，不是时盘结果加固定项。
6. **伏吟暗干**：只查宫 1；不要化简。
7. **tyme 边界**：公共头不得暴露 tyme 类型；内部直接包含 tyme 头的适配点是
   `libqimen/src/time/tyme_bridge.cpp`、`libqimen/src/time/bazi_bridge.cpp` 与
   `libqimen/src/engine/shensha.cpp`。tyme 头文件没有全局 `using namespace std`；
   `istringstream` 只在已包含 `<sstream>` 的实现文件中使用。
8. **主题切换**：面板背景、导航图标、副盘、命理/详情都要刷新；
   `NativeStyle`/自绘控件实时读 Theme，面板调色板需显式重刷。
9. **命理表宽度**：`MingLiView` 必须扣布局边距；整格链接与 run 链接都要处理。
10. **QTextCharFormat**：`setFont` 会覆盖 weight；先字体后 bold/underline。
11. **领域层纯文本**：刻柱、起运描述直接输出纯文本，不要先生成标记再剥离。
12. **对话框**：消息框/多行输入用自绘对话框；正文走 `NativeTextView`。
13. **文本栈**：主线保留 `QTextLayout`；HarfBuzz/FreeType 只在 `tools/` 原型，
    历史 POC 数据在项目外 data 归档，不提交。
14. **长下拉菜单**：`NativeMenu` 必须限高并支持滚动；`qBound` 的 min > max
    会触发 Qt 断言 abort（年份 101 项曾复现）；高度上限取屏幕可用高度 3/4。
15. **Mini 顶栏**：时间选择器最小宽度取 `sizeHint`，窗口宽度按顶栏内容自适应；
    否则小窗会把年/月/日/时/分压到重叠。
16. **Wayland 背景**：只走原生 `WaylandVulkanBackdrop`（`wl_subsurface` +
    Vulkan swapchain）；`board_host` 的软件背景在原生 attach 成功后停绘。
    `--screenshot` 固定软件背景；正常启动失败直接抛异常，不回退。
17. **透明窗口分区**：`QSplitter` 默认 handle 在透明原生窗口下可能完全不绘制，
    露出黑色缝隙；必须用主题自绘 handle 填充背景并画 1px 分隔线。
18. **Wayland 生命周期**：`QPlatformSurfaceEvent` 触发 surface 重建；不能只比较
    `winId` 指针。分数缩放走 `wp_viewporter` + `fractional-scale-v1`
    （buffer scale 1、viewport destination）。
19. **穿壬昼夜/顺逆**：`NobleInfo.sun` 是占时昼夜（卯至申为昼）；十二天将顺逆
    由贵人临地盘位置决定（亥至辰顺、巳至戌逆），两者不能混用；`yong_shen`
    可以是单天干、单地支或干支组合。
20. **心盘外盘干**：自动外盘干取“旬首仪宫”的原始门作为值使门，不能取“值符宫”
    的原始门；单宫叠加不重算外盘干。
21. **穿壬建除**：从时支（刻家为刻支）起“建”，顺排十二建除；不是月支/月将起建。
    旧 JS 对拍报告里的“月建起建”文字不再采信，以当前 JS/C++ 共同代码和测试为准。
22. **穿壬贵人**：默认按占时昼夜取（昼用阳贵、夜用阴贵），用神干起贵人；并保持
    `NobleInfo.sun`=昼夜、天将顺逆另按贵人临地盘。不要加冬至/夏至分阴阳贵的
    模式；请求里的阳贵/阴贵仅作为手动覆盖。
23. **顶栏控件尺寸**：顶栏编辑控件统一 30px 高与 `uiFont(13)`；`QSpinBox`、
    `QLineEdit` 的默认字体和 sizeHint 来自系统，必须显式设字体并固定高度，
    否则会比 `NativeComboBox` 更高。时间选择器最小宽度取 `sizeHint()`，
    不要再写死 360，否则末尾多出空白、与相邻控件间距失衡。`QSpinBox` 内层
    `QLineEdit` 必须隐藏 frame，`NativeStyle` 跳过 `QAbstractSpinBox` 子
    `QLineEdit` 的面板，并设 `setTextMargins(9,0,2,0)`，否则会出现双重圆角
    边框，风格与 `NativeComboBox` 不一致。
24. **导航图标**：用 `panIconPixmap(..., dpr)` 按 `devicePixelRatioF()` 光栅化，
    选中态图标颜色不同，须在主题切换与选中变化时调用 `refreshNavIcons()`；
    直接用固定 20px 位图会在 HiDPI/分数缩放下发虚。
25. **150% 缩放/自适应**：KWin 1.5 下 `QWidget/QWindow` 的 DPR 是 1.5，但
    `QScreen::devicePixelRatio()` 实测是 2；窗口内容、位图和坐标换算一律用
    窗口/控件的 DPR，不要用 QScreen 的。顶层窗口与对话框尺寸统一走
    `app/screen_fit.h`（`fit_window_to_available` / `fit_dialog_to_screen`），
    不要再写死 `setMinimumSize(1200,700)` 或固定对话框 `resize`；支持下限
    1920×1080，150% 时最低逻辑工作区为 1280×720。完整模式顶栏不显示应用标题/
    盘型名（已删除）。最小窗口尺寸由元素碰撞检测得出：取顶栏与中央布局（含
    信息条）的 `minimumSize()`（各可见元素、间距、边距不重叠所需），不再按
    固定 1200 判断；`fitToScreen` 用其结果作为最小值，盘型切换或可见性变化后
    `applyCollisionMinimumSize()` 重算，当前窗口小于新最小值时自动放大（屏幕
    可用区不足时仍由 `fit_window_to_available` 钳制）。`MainWindow` 经 `scheduleScreenRefresh()`
    响应 `DevicePixelRatioChange` / `screenChanged`，重建导航图标、副盘预览并
    重新 `fitToScreen`；新增的 DPR 位图/缓存必须接入这条刷新链或使用现有
    DPR 感知接口。真实桌面截图是物理像素、KWin 几何是逻辑像素且可能带小数。
    细节与验证见 [`docs/HIDPI-SCALING.md`](docs/HIDPI-SCALING.md)。
26. **顶部信息条**：`InfoStrip` 是左右 `InfoRows` 与中央 `PillarStrip` 的自适应
    容器，不再用 HBoxLayout。左右信息按自然宽度贴边，四柱组以信息条中心线居中；
    宽度变窄时先分档收紧左右边距/间距/四柱列宽，仍放不下才退到左右信息之间。
    全尺寸高 92（标签 11 / 值 12 / 柱标 12 / 干支 21）；Mini 不缩小字号，
    只用更紧的上下边距（高 84）。改字号或高度要同时同步这三个组件。真实桌面
    重拍用 `desktop` scope（含 Mini 截图）；Qt 交互测试
    `infoStripCentersPillarsAndAvoidsOverlap` 覆盖居中和不重叠；`InfoRows::sizeHint`
    向上取整并留 1 逻辑像素，`InfoStrip::minimumWidthForNoCollision()` 是碰撞
    最小宽度的一部分，避免“节气”等最长值被裁。
27. **心盘交互与说明**：左键点击宫位打开单宫编辑器（点「以此宫推算全盘」铺盘），
    右键点击宫位显示/收起先后天三宫；顶栏不再放「布盘」按钮，也不再显示那条
    常驻操作提示；操作说明只放在右侧详情栏（空选时的提示和选中宫位后的底部
    提示），按真实左右键行为描述，不要写宫位双击（中宫双击仍是 Mini 切换）。
    「清除布盘」按钮在右侧
    「盘面工具」列，仅心盘可见，不再放顶栏。
28. **心盘单宫编辑器**：按排盘阅读顺序排列五组：八神 → 九星 → 八门 →
    天盘干 → 地盘干；选择按钮用 `choice` 属性（整行等分、淡强调选中态），
    不要退回旧的天盘干/地盘干夹在中间和默认小方块排列。底部操作区「关闭」在左、
    「以此宫推算全盘」主操作在右；对话框保持紧凑。
29. **无头引擎调试**：`qimen_headless` 独立可执行文件是纯 C++/libqimen，不链接
    Qt；`qimen_app --headless` 必须在创建任何 Qt 对象之前早期分流到同一实现。
    无头模式只记录 libqimen 公共引擎调用及其完整原始请求/结果，不调用或输出
    `ChartData`，也不得实现成 `--screenshot`/离屏/软件背景。输出 JSON schema
    版本化，步骤含实际函数名、完整 request/result，失败时保留原始错误；无头层
    不重算算法，也不猜测引擎私有局部变量。非显式指定时正常 GUI 路径不得产生
    日志或调试开销。黑盒测试用 `./tools/test_on_demand.sh headless`，且不依赖
    显示会话。详见 [`docs/HEADLESS-RAW.md`](docs/HEADLESS-RAW.md)。
30. **无头模式归属与 Agent 友好性**：无头模式完全由 Agent 自主维护；它是内部
    调试工具，不是用户功能，默认忽略。CLI 排盘只是附带用途，不要围绕人类操作
    习惯设计；心盘宫位编辑等复杂能力优先提供稳定、机器可读的输入/输出和可
    复现的原始数据。修改后 Agent 自行运行 `./tools/test_on_demand.sh headless`
    并更新 schema/文档；破坏性变化递增 `schema_version`。不得要求用户参与
    无头模式，也不得把它混入 GUI、离屏截图或用户验收流程。排错时优先使用无头
    原始数据通道，不要把内部验证或排障转嫁给用户。无头模式的文档说明、功能
    特性、代码注释、CLI、schema、测试与内部命名均由 Agent 自主决定，不需要
    用户参与评审或批准。
31. **后续开发分工**：用户只提出和查看 GUI 实现结果；无头模式、schema、测试、
    内部接口和排错方案由 Agent 自主决定与迭代，不请用户做这些技术决策，也不等
    用户报告错误。每次改动后 Agent 应按改动范围运行对应自动化验证（无头改动
    `headless`，应用服务 `app`，算法 `core`，UI/交互 `desktop`），用无头原始
    数据和失败的检查定位问题；发现逻辑错误直接修复并补齐回归测试，再提交、
    构建和安装。只有 GUI 产品取舍/视觉方向，以及原始数据、文档、既定规则的
    缺口或矛盾，需要用户决定。
32. **API 行为变更驱动无头自更新**：用户的新需求只要改变了 `libqimen` 的 API
    行为、字段、错误语义或盘型流程，Agent 必须主动评估并同步更新无头模式；
    不等用户提醒，也不询问是否要更新。检查范围至少包括：`headless/headless.cpp`
    的请求构造与步骤编排、`headless/raw_json.*` 的原始字段映射、
    `tests/python/test_headless_cli.py` 的字段/步骤断言、`docs/HEADLESS-RAW.md`
    的 schema 与步骤说明；影响既有 JSON 结构的破坏性变更要递增
    `kSchemaVersion`。更新后自行构建并运行
    `./tools/test_on_demand.sh headless`；公共头/ABI 变化时同时运行 `abi`。
    无头模式必须始终反映当前真实引擎行为，不能停留在旧快照或等待用户发现。
33. **用户权威输入边界**：原始数据、文档与已经确定的规则是用户提供的权威输入，
    属于项目根据，不在 Agent 自主改写范围。Agent 可以自行决定实现方式、内部
    接口、无头模式、测试和排错流程，但不能用推断覆盖用户已经确定的规则，也不能
    为让程序跑通而悄悄改数据口径。遇到资料缺失、矛盾或规则未定，指出具体问题
    并交由用户补充/裁定；这是领域输入问题，不是把内部技术决策推给用户。
34. **长期源码开发与不复写历史**：项目长期处于源代码开发状态，二进制暂不发布；
    不回避任何 Bug、问题报告或限制，公开记录失败与问题，欢迎 Issue/PR。用户的口语
    指令、Agent 的裁决和 Bug 处理都应进入新的提交记录；从 2026-12-15 起不再改写
    公开仓库历史。需要更正时追加提交，不删除、不强制覆盖既有公开提交。仓库提供
    完整源码、文档、复现步骤与环境说明；当前获取二进制的唯一方式是拉取源码并按
    README 构建，未来改变此状态时同步更新 README 和本规则。

## 7. 文档

- 正式文档、README、手册使用中文，不维护英文镜像；技术专名可保留原文。
- 文档总索引：[`docs/README.md`](docs/README.md)
- 日期核心调研：[`docs/date-core-research.md`](docs/date-core-research.md)
- 算法与验收：[`docs/ALGORITHMS.md`](docs/ALGORITHMS.md)
- 实时天文接口：[`docs/LIVE-APIS.md`](docs/LIVE-APIS.md)
- Swiss 星历：[`docs/SWISS-EPHEMERIS.md`](docs/SWISS-EPHEMERIS.md)
- 交叉对拍：[`docs/CROSS-VALIDATION.md`](docs/CROSS-VALIDATION.md)
- 优化目标：[`docs/OPTIMIZATION-GOALS.md`](docs/OPTIMIZATION-GOALS.md)
- 算法精度：[`docs/ALGORITHM-ACCURACY.md`](docs/ALGORITHM-ACCURACY.md)
- tyme 回归报告：[`tyme 回归测试报告`](https://github.com/wrz1911/tyme4cpp/blob/main/docs/REGRESSION-TEST-REPORT.md)
- 性能实验：[`docs/PERFORMANCE-EXPERIMENTS.md`](docs/PERFORMANCE-EXPERIMENTS.md)
- 功能审计：[`docs/FUNCTIONAL-AUDIT.md`](docs/FUNCTIONAL-AUDIT.md)
- tyme 现代化：[`docs/TYME-MODERNIZATION.md`](docs/TYME-MODERNIZATION.md)
- tyme 目录：[`tyme/README.md`](https://github.com/wrz1911/tyme4cpp/blob/main/tyme/README.md)
- ABI 迁移：[`docs/ABI-MODERNIZATION.md`](docs/ABI-MODERNIZATION.md)
- 公共 API：[`docs/API-REFERENCE.md`](docs/API-REFERENCE.md)
- ABI 审计：[`docs/ABI-AUDIT.md`](docs/ABI-AUDIT.md)
- libqimen 审核：[`docs/LIBQIMEN-AUDIT.md`](docs/LIBQIMEN-AUDIT.md)
- 人排时盘手册：[`docs/QIMEN-MANUAL.md`](docs/QIMEN-MANUAL.md)
- APP 审核：[`docs/APP-AUDIT.md`](docs/APP-AUDIT.md)
- 快速构建：`QIMEN_JOBS=24 ./tools/fast_cycle.sh`（[`docs/BUILD-FAST.md`](docs/BUILD-FAST.md)）
- 无头引擎调试：[`docs/HEADLESS-RAW.md`](docs/HEADLESS-RAW.md)
- 测试 scopes 与真实桌面验收：[`docs/TESTING.md`](docs/TESTING.md)
- 内容表契约：[`docs/CONTENT-DATA.md`](docs/CONTENT-DATA.md)
- 神煞归属：[`docs/SHENSHA-BOUNDARIES.md`](docs/SHENSHA-BOUNDARIES.md)
- 三层边界：[`docs/LAYER-BOUNDARIES.md`](docs/LAYER-BOUNDARIES.md)
- 函数索引：[`docs/FUNCTION-INDEX.md`](docs/FUNCTION-INDEX.md)
- 收尾审计：[`docs/FINAL-AUDIT.md`](docs/FINAL-AUDIT.md)
- 架构：[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)
- 环境：[`docs/ENVIRONMENT.md`](docs/ENVIRONMENT.md)
- C++26：[`docs/CXX26.md`](docs/CXX26.md)
- 渲染：[`docs/rendering/WAYLAND-VULKAN.md`](docs/rendering/WAYLAND-VULKAN.md)
- 150% 缩放与自适应：[`docs/HIDPI-SCALING.md`](docs/HIDPI-SCALING.md)
- XDG 真实桌面测试调研：[`docs/XDG-DESKTOP-TESTING.md`](docs/XDG-DESKTOP-TESTING.md)
- 历史审核/ADR/文本 POC/开发笔记：项目外 data 归档，不提交。

## 8. 许可

- 项目 MIT；
- 内置历法库许可保留在 `libqimen/third_party/tyme4cpp/LICENSE`；独立仓库许可
  见 [`tyme4cpp LICENSE`](https://github.com/wrz1911/tyme4cpp/blob/main/LICENSE)；
- 其他运行时许可保留在 `licenses/`；
- 不提交开发期外部数据或第三方私有代码。
