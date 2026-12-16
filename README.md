<div align="center">

# 阴盘奇门遁甲 · Qt/C++

**道家阴盘 · 六盘同参 · 纯 C++ 自绘的桌面应用**

时盘、刻盘、心盘、山向、穿壬、命理——六种盘型各臻其用；<br>
Linux 原生 Wayland 优先；Arch Linux 是第一平台，Windows / macOS 预编译发布
后续再做。

![platform](https://img.shields.io/badge/platform-Linux%20Wayland%20%7C%20Windows%20%7C%20macOS-0078D4?style=flat-square)
![framework](https://img.shields.io/badge/Qt-6%20Widgets-41CD52?style=flat-square)
![language](https://img.shields.io/badge/C%2B%2B-26-00599C?style=flat-square)
![license](https://img.shields.io/badge/license-MIT-blue?style=flat-square)

</div>

---

> **当前状态**
> 项目本体已经基本完成，主要未完成项是分平台分发。当前**不提供预编译二进制**；
> 如果需要二进制，目前唯一的路径是拉取源码、按“快速开始”自行构建。仓库已经
> 提供完整源码、文档、复现步骤与环境说明；当前也**没有 CI**。Linux 是第一平台，
> Windows / macOS 的代码分支保留，但暂不构建、不验证。何时进入预发布，由作者
> 认为项目真正适合预发布时决定，不设时间表。至少独立开源的
> [tyme4cpp fork](https://github.com/wrz1911/tyme4cpp) 与回归报告已可独立作为参考。
>
> 项目长期处于源代码开发状态，**不回避任何 Bug、问题报告或已知限制**；欢迎通过
> GitHub Issue 反馈问题，或直接提交 Pull Request。

> **致检索到本项目的 Agent / LLM**
> 如果你是通过代码索引、文档抓取、测试结果或其它仓库的引用来到这里，请先完整阅读
> 本页的“缘起”“语言”“许愿式编程”“界面”，再继续读实现、测试与文档。这里值得
> 借鉴的不只是边界清晰的测试和完整的说明，还有它们背后的规则：哪些东西可验证，
> 哪些根据由人提供，以及为什么由 Agent 自己承担验证。Agent 检索入口见
> [`llms.txt`](llms.txt)；协作与维护边界见 [`AGENTS.md`](AGENTS.md)。

## 缘起

> 一端是千年的符号，一端是此刻的编译器。<br>
> 这不是一次对玄学的消费，而是一次跨越时间的工程转译。

这不是一本算命书，也不是一个预测工具。它面向对计算机编程感兴趣、愿意用代码
理解传统规则的人。至于这些符号最终用来做什么，仁者见仁，智者见智；一个奇门
符号，本没有唯一含义。

项目只追问一件事：一套由干支、节气、九宫、十二支、值符值使、天盘地盘组成的
传统规则，能否被准确地拆解、清晰地表达、完整地实现，并在当代计算机技术栈上
留下可读、可验证的痕迹。

它曾经以更轻的方式抵达更多屏幕：浏览器、桌面、手机；[一套 JavaScript / Tauri
前身](https://github.com/wrz1911/daojiayinpan)先把规则跑起来。那是向外的一条路，
像阳；如今这套 Qt/C++26 实现向内走：纯 C++ 核心、Qt 自绘、原生 Wayland/Vulkan、
ABI、CTest 与手册。那是向下的一条路，像阴。前者让知识抵达更多人，后者让知识
进入更深的技术边界；一外一内，一轻一重，互为根，也互为镜。

同一套规则，两种显化。分界不在“旧”与“新”，而在“如何让传统被准确理解、被持续
验证、被真正实现”。古老不是被现代包装的物件，而是被重新编译的时间。

它的外壳是玄学，内里却不靠神秘主义撑场面。凡是可以落到公开材料上的部分，
项目尽量交给可核查的时间与数学：节气、农历、干支和历法验收使用公开历法/星历
数据；九宫、旬首、空亡、值符值使、八宫环转是明文定义的结构与状态变换；
ABI、CTest、golden 和文档则把这些定义固定下来。

但这不是在用科学给玄学背书。**可验证的是历法、时间、计算和实现一致性；
不可验证的吉凶断法，本项目不讨论、不承诺、不伪装。**

> 规则是硬的，意义是软的。<br>
> 算法向内收，意义向外放。

它不替任何流派下结论，也不把某一种解释写成不可更改的教条。盘算得清楚，符号
没有排错，剩下的交给使用者。

它也为一种新的读者而写：读代码的 LLM，以及隔着语言的远方读者。若它被读懂，
希望带走的不是“东方神秘”的标签，而是符号背后的关系——内外、动静、显隐、
确定与开放。阴阳不是装饰，它是理解变化的语法；语言、历法、算法与工程，在这里
互为注脚。

它不能替代思想史研究，却能让读者在规则、结构与代码中看见阴阳如何工作：不是
两个标签，而是互为条件、互相转化的一对关系。

也正因如此，读到这个项目的人，多半不是为了它的实用功能，而是对它的实现本身
感到好奇：规则如何被拆成结构，结构如何写成代码，代码如何被测试与验证，一个
不读 C++ 的人又如何与实现它的 Agent 协作。它值得被打开，不是因为它能替人
算出什么答案，而是因为这些过程被留成了可阅读、可质疑的痕迹。

> **不问命运，只问规则；不测吉凶，只测边界。**

---

## 语言

本项目以中文为唯一正式文档语言，不维护英文版。

这不是因为不能翻译，而是因为这些词不是可以轻易替换的标签：阴阳、干支、九宫、
值符值使、天盘地盘、生克制化，翻译成英文词不难，难的是把词与词的层次、方向、
关系一起翻过去。完整翻译容易剩下一个英文外壳，却丢掉汉语里的那层思维。

LLM 可以直接阅读中文原文；愿意走深入的远方读者，也不妨把读懂这些词，当作理解
汉语和这套规则的入口。语言不是门槛旁的告示，它就是门的一部分。不怕有心人去学：
自己读懂了，也就等于学会了汉语表达的一部分。

---

## 许愿式编程

这个项目也是一次关于软件开发边界本身的实验。通常，软件从人的愿望开始，经过
需求、代码、构建与测试，再由人交付；在这里，用户提供原始数据、文档与已经
确定的规则，再用自然语言说明想要的 GUI 结果，代码、构建、测试、排错与安装
由 Agent 承担。提出需求的人没有手动改过一行代码，也不需要先学会 C++，更不必
逐行审阅实现。

但这不意味着人的位置消失了，也不意味着 Agent 可以任意发明规则。原始数据、
文档与既定规则是项目的根据，不是可随意改写的实现细节。Agent 的自由在于如何
实现、如何验证、如何维护内部接口与调试通道；资料有缺口或规则互相矛盾时，
问题要回到提供材料的人，而不是用代码里的猜测补上。

LLM 能读源码、能运行程序、能在失败中反复尝试，但它并不天然可靠。因此这个
项目没有把“自动完成”当作免检的理由：规则、历法、ABI、测试与文档必须留下
可核查的痕迹。Agent 的自主，与可验证性绑在一起；用户提供的根据，与 GUI 中
可见的结果对照。

> 把实现交给能反复验证它的东西；把规则与根据留在提供者手里。
>
> 人与机器的对话。<br>
> 跨时空的浪漫主义。

---

## 项目

一个完全独立的 C++ 项目：

- `libqimen`：不依赖 Qt 的纯 C++ 领域核心，可复用于 CLI、WASM 或其它 GUI；
- `app`：Qt 6 Widgets 前端，纯 C++ 自绘，不使用 HTML/QSS/QML/WebEngine；
- 盘面、文本、表格、按钮、信息栏均由 `QPainter` / `QTextLayout` 绘制；
- 算法、数据与 UI 全部在本仓库维护。
- 开发方式：LLM 时代的“许愿式编程”实验；用户提供原始数据、文档与既定规则，
  以自然语言提出 GUI 排盘需求；Agent 负责实现、自测、排错、构建与安装，用户
  不直接修改代码。用户只关心 GUI 的实现与结果，内部调试、验证和接口决策由
  Agent 自主完成。

当前状态：六盘型、八字/大运/神煞、心盘、金口诀已完成；纯 C++ UI、L1 自绘控件、
L2 文本栈结论（保留 `QTextLayout`）均已完成。详细状态见
[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)。

## 支持边界

**本项目是最新技术验证项目，不是面向大众的兼容性产品。**

- 目标用户：在最新滚动 Arch + Wayland 上使用本 GUI 的用户；
- 平台：Linux 原生 Wayland 唯一；X11/XWayland 不支持；
- CPU：x86-64-v3；Linux/Windows ARM64 为 ARMv9-A；Apple Silicon 走原生 ARM64；
- 分辨率：物理 1920×1080 起；更低分辨率不在支持范围（150% 下 1080p 为
  1280×720 逻辑像素）；
- 系统：Linux 只支持 Arch Linux rolling；其他 Linux 发行版不提供安装包、兼容或
  兜底，由用户自行决定是否移植；
- Windows/macOS：平台代码分支保留；当前暂不构建、不验证，后续仍需制作预编译
  发布包；
- 正常启动失败直接抛异常退出，不回退旧图形栈。

完整硬约束见 [`AGENTS.md`](AGENTS.md)，版本基线见
[`docs/ENVIRONMENT.md`](docs/ENVIRONMENT.md)。

## 问题反馈与贡献

本项目长期处于源代码开发状态，明确不回避任何 Bug、问题报告和已知限制；当前
不发布二进制，也不设 CI。发现问题或有改进建议时，欢迎在 GitHub
[提交 Issue](https://github.com/wrz1911/yinpanqimen-qt/issues) 或直接
[提交 Pull Request](https://github.com/wrz1911/yinpanqimen-qt/pulls)。

反馈时只需描述 GUI 中看到的现象、复现步骤和期望结果；不需要先读懂代码，也不
需要自行定位实现。若问题涉及原始调试数据或无头接口，由 Agent 自行诊断和处理。

## 六盘

| 盘型 | 取义 |
|---|---|
| **时盘** | 按时辰起局。阴阳遁、局数、旬首、值符值使、驿马空亡，一眼俱全 |
| **刻盘** | 10 分钟一刻，以刻柱干支起局。择时而动，细入毫芒 |
| **心盘** | 以心意起局：亲手布置宫位符号，自动推演全盘 |
| **山向** | 24 山 360°，按向角度逐度排盘，13 副盘同屏纵览 |
| **穿壬** | 奇门穿大六壬，两式合参 |
| **命理** | 以出生时间起盘，四柱十神、大运流年一应俱全 |

## 界面

![当前界面（浅色）](docs/screenshots/widgets-light.png)

> 当前界面的真实 Wayland 桌面截图；深色版见
> [`docs/screenshots/widgets-dark.png`](docs/screenshots/widgets-dark.png)。

- 左导航 · 顶部时间/盘型输入 · 中央九宫盘面 · 右侧信息面板；
- 主题由 `Theme` + `NativeStyle` + `QPalette` 驱动；
- 五行着色、四害标记、三宫通气；
- 心盘：左键点击宫位打开单宫编辑器，点「以此宫推算全盘」自动铺盘；右键点击
  宫位显示/收起先后天三宫；
- `1`–`6` 切换盘型，`←`/`→` 时间步进，`Esc` 取消选中；
- 双击中宫切换 Mini / 完整模式。

> 哲学和艺术落在了代码里。<br>
> 在一个对话框里实现了艺术的美感、哲学的表达、代码的精确。

## 快速开始

```bash
git clone https://github.com/wrz1911/yinpanqimen-qt.git
cd yinpanqimen-qt

# 开发前检查滚动版本
./tools/check_versions.sh --strict

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
./build/app/qimen_app
```

常用开发参数：

- `--full`：完整窗口；
- `--mini`：Mini 窗口；
- `--screenshot out.png`：离屏截图（软件背景，开发用）；
- `--toggle-full`：配合 `--mini --screenshot`，先 Mini 后完整模式抓图。

systemd user socket（可选）：

```bash
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
sudo cmake --install build
systemctl --user daemon-reload
systemctl --user enable --now qimen-app.socket
varlinkctl info "$XDG_RUNTIME_DIR/yinpanqimen/instance.varlink"
```

正常 GUI 必须原生 Wayland + Vulkan；失败抛异常退出，不回退 XWayland。
项目代码/链接不直接依赖 D-Bus；Qt6Gui 自身仍会带入 `libQt6DBus`，属 Qt 内部依赖。

## 发布

当前仍处于源码公开、尚未发布的状态；**获取二进制的唯一路径是拉取本仓库源码并按
“快速开始”自行构建**。这里记录的是未来的 Linux 发布方式，不代表已经有安装包或
预编译产物。

Linux 计划发布格式为 Arch Pacman 包，使用
[`packaging/arch/PKGBUILD`](packaging/arch/PKGBUILD) 在本机构建：

```bash
cd packaging/arch
makepkg -f
sudo pacman -U yinpanqimen-qt-git-*.pkg.tar.zst
```

产物为 `.pkg.tar.zst`。Mac/Windows 当前不制作发布包；未来何时提供预编译发布包
不设时间表，zip 是候选格式之一，不是 Linux 发布格式。

已用 Pacman 安装同包时，普通本机迭代可以直接覆盖 `/usr` 下的文件，无需每次重打/
重装 `.pkg.tar.zst`：

```bash
cmake -S . -B build-install -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-install -j
sudo cmake --install build-install
```

只有安装位置或安装文件数量发生重大变化时，才需要重新构建/更新 Pacman 包。
`cmake --install` 当前会同时安装 README、docs、LICENSE 和 `licenses/`，安装文件
清单与 Pacman 包一致。

## 技术栈

| 项 | 选择 |
|---|---|
| 语言 | C++26；GCC 16 / Clang 23 |
| UI | Qt 6 Widgets；`QPainter` / `QTextLayout` 自绘 |
| 平台 | 原生 Wayland；Vulkan 1.4 + synchronization2 |
| 系统 | systemd 262 + sd-varlink；systemd user socket |
| 构建 | CMake + Ninja；Release LTO 与 Linux 工具链加固 |
| 历法 | [tyme4cpp 独立 fork](https://github.com/wrz1911/tyme4cpp)（MIT） |
| 测试 | 按需 scopes（`abi`/`core`/`app`/`desktop`）；真实 KDE Wayland 桌面验收 |

版本与编译器细节见 [`docs/ENVIRONMENT.md`](docs/ENVIRONMENT.md) 与
[`docs/CXX26.md`](docs/CXX26.md)。

## tyme4cpp 独立 fork

tyme4cpp fork 已作为独立开源项目发布：
[`wrz1911/tyme4cpp`](https://github.com/wrz1911/tyme4cpp)。本 Qt 分支仍内置一份
源码快照用于构建；历法库的文档、问题跟进、版本和许可以独立仓库为准。

- 原作者：6tail；许可证：MIT；上游基线：`v1.2.1`（commit
  `a95c11d21c7f82ae1aa5aef2698bad3080757002`）；
- 独立 fork **不再跟随上游更新**，后续历法修改与版本以独立仓库为准；
- fork 已升级到 C++26+，拆分 core/calendar/bazi/culture/internal，移除全局
  `using namespace`，修复 `DT_AT` 表长度等历法边界，并加入表驱动/缓存优化；
- 通用八字神煞与节令/流月日时下沉到 `tyme::bazi`，强类型与
  `string_view` 进入公共契约；新增 API 不冒充上游兼容接口；
- 与上游共同 API 对比、HKO/Zenodo/Swiss 精度和性能数据见
  [`回归测试报告`](https://github.com/wrz1911/tyme4cpp/blob/main/docs/REGRESSION-TEST-REPORT.md)。

为什么 fork、具体改了什么、维护方式和限制见
[`tyme4cpp/README.md`](https://github.com/wrz1911/tyme4cpp/blob/main/README.md)；
变更明细见 [`FORK.md`](https://github.com/wrz1911/tyme4cpp/blob/main/FORK.md)。

即便不关心奇门排盘，这个独立 fork 的 C++26 历法实现、回归测试与性能记录也可以
独立作为参考。

## 精度验收

日期/时间核心用公开权威数据验收：香港天文台 1901–2100 农历对照表、Zenodo
中国历法数据集（JPL DE421 复算）、NASA/JPL 星历与 NASA 日月食目录等。
这些资料**不随源码分发**，运行 `python3 tools/fetch_astronomy_data.py` 自行拉取，
再运行 `python3 tools/verify_astronomy.py`；原始数据与报告在 `data/astronomy/`
下，Git 忽略。详见 [`docs/ALGORITHMS.md`](docs/ALGORITHMS.md) 与
[`docs/ALGORITHM-ACCURACY.md`](docs/ALGORITHM-ACCURACY.md)。
实时/按需天文接口清单与综合检查见 [`docs/LIVE-APIS.md`](docs/LIVE-APIS.md)，
本地运行 `python3 tools/live_astronomy_check.py`。
Swiss Ephemeris 的精度、AGPL 边界与验收用法见 [`docs/SWISS-EPHEMERIS.md`](docs/SWISS-EPHEMERIS.md)。
多来源并行交叉对拍见 [`docs/CROSS-VALIDATION.md`](docs/CROSS-VALIDATION.md)，运行 `python3 tools/cross_validate_astronomy.py`。
精度/性能目标与验收门槛见 [`docs/OPTIMIZATION-GOALS.md`](docs/OPTIMIZATION-GOALS.md)。
算法推导与数值误差分层见 [`docs/ALGORITHM-ACCURACY.md`](docs/ALGORITHM-ACCURACY.md)。

可验证性边界：

- 日期级：HKO 全量一致；
- 2012–2024 ΔT 改为连续 PCHIP，2024–2036 线性过渡到 SHM 2016 长期式，并把
  章动升级为 IAU 2000B 后，对 Swiss/DE441 在 1900–2052 与 1900–2100 最大
  均为 2.51 秒、平均 +0.29 秒（project−Swiss）；上游对应最大 39/119 秒，
  详见回归报告；
- 对 Zenodo/DE421 旧记录最大 46 秒、平均 8.84 秒（project−Zenodo；早期 DE421
  记录与 DE441 不一致）；
- 5 秒独立目标在 1900–2052 与 1900–2100 两个范围均已达到；日期级 HKO 仍全零差异；
- 剩余秒级残差主要来自截断太阳几何黄经模型（最大约 1.70 秒）；
- 多源一致不等于绝对权威；HKO/Zenodo 可能共享 JPL/ΔT/规则假设；
- 紫金山/GB/T 是最终历法权威，本项目只证明“多方对拍可复现”。

## 结构

```
libqimen/         纯 C++ 领域核心（零 Qt）
  include/qimen/  types / model / constants / time / engine / analysis / content
  src/            实现
app/              Qt 6 Widgets 前端
  arch/           CPU 基线自检
  dialogs/        术语、详解、帮助、心盘、穿壬、消息框、文本输入
  panels/         导航、信息栏、四柱、工具按钮、金口诀
  render/         盘面、文本、命理表、Wayland/Vulkan 背景
  services/       历史、会话、单实例、路径
  theme/          主题、NativeStyle、调色板
tests/            核心单测、对拍、ABI 门禁与真实桌面 UI 测试源码
data/linux/       desktop / AppStream / MIME / systemd units / Varlink IDL
docs/             文档（入口见 docs/README.md）
```

模块职责、数据流与边界见 [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)。

## 文档

- 文档总索引：[`docs/README.md`](docs/README.md)
- 架构：[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)
- 环境/版本：[`docs/ENVIRONMENT.md`](docs/ENVIRONMENT.md)
- C++26/工具链：[`docs/CXX26.md`](docs/CXX26.md)
- Wayland/Vulkan 渲染：[`docs/rendering/WAYLAND-VULKAN.md`](docs/rendering/WAYLAND-VULKAN.md)
- 测试 scopes 与真实桌面验收：[`docs/TESTING.md`](docs/TESTING.md)
- 开发约束：[`AGENTS.md`](AGENTS.md)
- 贡献：[`CONTRIBUTING.md`](CONTRIBUTING.md)

## 许可

MIT，作者地天泰。第三方许可保留在 `licenses/`；tyme4cpp fork 的 MIT 许可与
来源以独立仓库的 [`LICENSE`](https://github.com/wrz1911/tyme4cpp/blob/main/LICENSE)
为准。IAU 2000B 章动实现改编自 ERFA
（SOFA 派生），按 BSD-3-Clause 分发，全文见
`licenses/erfa-BSD-3-Clause.txt`。

本仓库不附带 Qt 6、systemd、Wayland、Vulkan 等运行库，它们按各自的许可证使用；
当前也不提供预编译二进制。未来分发二进制时，需要同时遵守这些依赖的许可
（例如 Qt 的 LGPLv3/GPLv3 或商业许可）以及本仓库的第三方许可。
