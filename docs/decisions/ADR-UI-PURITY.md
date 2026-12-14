# ADR：UI 深度 C++ 纯化路线

> 日期：2026-12-14
> 状态：接受；L1 完成，L2 结论为保留 `QTextLayout`
> 关联：[`../ARCHITECTURE.md`](../ARCHITECTURE.md)、[`../../AGENTS.md`](../../AGENTS.md)

## 1. 背景

项目已完成 HTML/QSS/富文本迁移与原生消息框替换，Qt 当前承担：
窗口、事件循环、输入法、无障碍、滚动容器、`QTextLayout` 文本排版；
外观由 `QPainter`/`NativeStyle`/`QPalette` 完成。

仍留有三类"可继续纯化"的对象：

1. 非输入类标准控件：`QDialogButtonBox`、`QMenu`、`QListWidget`、`QTabWidget`、`QComboBox`；
2. 文本排版：`QTextLayout` + `QTextCharFormat`；
3. 输入类控件：`QLineEdit`、`QSpinBox`、`QPlainTextEdit`。

目标：在不牺牲中文输入法、无障碍与 Linux/Windows/macOS 可维护性的前提下，
提高"UI 实现纯度"。

## 2. 调研

按项目规矩先查同类项目经验，结论均对应本项目的具体现象：

| 来源 | 结论 | 对应本项目 |
|---|---|---|
| [Slint 架构](https://github.com/slint-ui/slint) / [架构摘记](https://raw.githubusercontent.com/intendednull/buiy/refs/heads/main/docs/prior-art/slint/architecture.md) | retained-mode 运行时（对象树/布局/渲染）与平台后端正交；immediate-mode 在文本编辑、IME、焦点与无障碍树上吃亏 | 支持"保留自绘控件树 + 平台层"的路线，而不是推倒重来 |
| [Flutter PlatformViews](https://main-api.flutter.dev/javadoc/io/flutter/plugin/platform/PlatformViewsController2.html) | 自绘 UI 需要显式的 `TextInputPlugin` 与无障碍桥 | 自绘输入框必须自接 IME/无障碍，成本极高 |
| [ImGui + Qt Vulkan 的 IME 问题](https://stackoverflow.com/feeds/question/78732195) | 自绘输入框在 Windows 上无法直接获得任务栏输入法 | 输入类控件不应轻易自绘 |
| [QProxyStyle 文档](https://www.riverbankcomputing.com/static/Docs/PyQt6/api/qtwidgets/qproxystyle.html) | `QProxyStyle` 只覆盖绘制，不能替换控件逻辑；与 QSS 不应共存 | 当前 `NativeStyle` 只解决外观，控件行为仍是 Qt |
| [HarfBuzz 字号/advance 约定](https://github.com/digitalsmile/goldberry/blob/cbd577aa60d65f817340556d410751574660e45f/book/src/adr/0034-one-size-and-the-design-unit-crossing.md) | advance 取决于 font scale（design units 或 26.6 定点） | L2 POC 必须固定 scale 约定，避免跨平台漂移 |
| [Qt Canvas Painter glyph cache](https://code-test.qt.io/cgit/qt/qtcanvaspainter.git/commit/src/canvaspainter/engine/qcrhicolorglyphcache.cpp) | RHI 字形缓存受 atlas 上限约束，SDF 缩放会降清晰度 | L3 全 GPU 文本渲染有明确成本 |

### 调研结论

- **可以继续纯化的**：非输入控件与文本排版；
- **不应轻易纯化的**：输入控件（IME/无障碍）、窗口/事件/文件对话框（平台集成）；
- **纯化收益递减点**：`QPainter` → 全 RHI、Qt 窗口 → 自研窗口。

## 3. 决策

### L1：自绘非输入控件（本轮实施）

替换：

| 现有 | 自绘替代 |
|---|---|
| `QDialogButtonBox` | `NativeButtonRow` |
| `QMenu` | `NativeMenu` |
| `QListWidget` | `NativeList` |
| `QTabWidget` | `NativeTabBar` |
| `QComboBox` | `NativeComboBox` |

保留并记录为例外：

- `QLineEdit`、`QSpinBox`、`QPlainTextEdit`：保留 Qt 输入法/无障碍，外观由
  `NativeStyle` 与 `QPalette` 统一；
- `QAbstractScrollArea`/`QScrollBar`/`QTableView`/`QDialog`：容器与表格，已自绘内容；
- `QLabel`：纯文本标签，不承载富文本；
- `QFileDialog`：系统原生文件对话框。

L1 完成后，`check_pure_cpp.sh` 增加上述五个类的禁令。

### L2：HarfBuzz/FreeType 文本栈 POC（先验证，不迁移主线）

- 独立原型 `tools/native_text_probe`，不在主程序运行时引入新依赖；
- HarfBuzz shaping + FreeType 光栅 + LRU 字形缓存；
- 固定 HarfBuzz scale（POC 内统一 26.6 或 design units，只选一种并记录）；
- 与现有 `QTextLayout` 渲染同一段中文/数字/符号，比较：
  - 截图清晰度（浅色/深色、100%/150% DPI）；
  - shaping/光栅/缓存命中耗时；
  - 内存与启动成本；
- 产出 [`../archive/NATIVE-TEXT-POC.md`](../archive/NATIVE-TEXT-POC.md)：数据 + 是否迁移的结论；
- 结论为"迁移"时，才另立目标改造 `NativeTextView`/`MingLiView`。

### L3：QRhi 全渲染（实验记录，不实施）

已有原生 Wayland Vulkan 子表面背景；全 UI 走 RHI 需要字形 atlas、SDF/九宫格、
动画帧时钟与跨后端验证；收益主要在视觉/性能，不在实现纯度。记录为将来实验，
本次不改主线。

### L4：自研窗口/输入法/无障碍（明确不做）

等于重写跨平台 UI 框架；中文 IME、Wayland text-input-v3、AT-SPI2/UIA/AX
会吃掉全部收益，且与项目"六盘算法 + 中文排版 + 桌面体验"的定位不符。

## 4. L1 实施顺序与验收

1. `NativeButtonRow`：替换全部对话框按钮行；
2. `NativeMenu`：替换"主题切换/关于"菜单；
3. `NativeList`：替换导航、历史列表、副盘列表；
4. `NativeTabBar`：替换右侧信息页签；
5. `NativeComboBox`：替换时间/盘型/筛选/金口诀下拉。

每个控件独立提交；每步要求：

```bash
cmake --build build -j8
ctest --test-dir build --output-on-failure
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
```

并生成浅色/深色截图核对焦点、悬停、键盘与主题切换。

## 5. 风险

| 风险 | 说明 | 缓解 |
|---|---|---|
| 键盘导航/焦点 | 自绘控件需自己处理 Tab/方向键/Esc | 先实现最小可用交互，截图+手测 |
| 无障碍 | 自绘控件默认无读屏信息 | 设置 `accessibleName/Role`，保留 Qt 接口 |
| 下拉弹层 | 屏幕边界、滚动、键盘选择 | 复用 `QWidget` 弹层 + 自绘行 |
| 截图回归 | 新控件无既有快照 | 每步生成并人工核对 |
| L2 质量差异 | FreeType hinting/DPI 与 Qt 不同 | POC 先量数据，不达标不迁移 |

## 6. 文档

- 项目记忆：[`../../AGENTS.md`](../../AGENTS.md)
- 架构与约束：[`../ARCHITECTURE.md`](../ARCHITECTURE.md)
- POC 报告（L2 产出）：[`../archive/NATIVE-TEXT-POC.md`](../archive/NATIVE-TEXT-POC.md)

## 7. 进度

- 2026-12-14：ADR 建立；调研完成。
- `NativeButtonRow`：完成，替换全部 `QDialogButtonBox`（9 处）。
- `NativeMenu`：完成，替换 `QMenu`（主题/关于菜单）。
- `NativeList`：完成；导航、历史、副盘（Grid 模式）均已迁移。
- `NativeTabBar` / `NativeTabView`：完成；右侧信息面板与宫位详解页签已迁移。
- `NativeComboBox`：完成；时间选择器、盘型选项、历史筛选、设置、穿壬参数全部迁移。
  L1 自绘控件替换完成。
- L2 原型完成：HarfBuzz/FreeType 热渲染 0.199 ms/iter（14 px），
  `QTextLayout` 重建布局 0.778 ms、复用布局仅 draw 0.338 ms；质量等价。
  结论：主线保留 `QTextLayout`，原型留作 GPU/RHI 基础。详见
  [`../archive/NATIVE-TEXT-POC.md`](../archive/NATIVE-TEXT-POC.md)。
