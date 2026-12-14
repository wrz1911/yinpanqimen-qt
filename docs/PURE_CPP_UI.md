# 纯 C++ UI：项目定义与迁移计划

> 日期：2026-12-14
> 状态：目标已建立，按阶段自动推进
> 关联：[`CODE-MAP.md`](CODE-MAP.md)、[`ARCHITECTURE.md`](ARCHITECTURE.md)、[`../AGENTS.md`](../AGENTS.md)

## 1. 项目定义

**本项目是一个“纯 C++ UI”的 Qt Widgets 桌面应用。**

- Qt 6 只作为**窗口、事件循环、输入法、无障碍、滚动容器、文本排版引擎**的基础；
- 所有界面外观——布局、背景、边框、圆角、按钮、列表、表格、文字、图标、动画——
  由 **C++ 数据模型 + `QPainter` / `QTextLayout`** 绘制；
- **不使用 HTML、不使用 QSS/CSS、不使用 `.ui` 文件、不使用 `.html` 资源作为 UI**；
- UI 的外观必须能从 C++ 源码追溯，主题切换不依赖 `setStyleSheet`。

### 允许的 Qt 能力（不是 HTML/CSS）

- `QPainter`、`QTextLayout`、`QTextDocument`（只作为 C++ 文本布局引擎，不调用 `setHtml`）；
- `QAbstractScrollArea`、`QWidget`、`QWindow`、事件、焦点、输入法、无障碍接口；
- **系统原生文件选择对话框**（`QFileDialog` 原生实现）可作为平台例外，不参与应用外观。

### 禁止项

- `setStyleSheet(...)`、任何 QSS 字符串；
- `setHtml(...)`、任何 HTML 字符串生成（`html += "<table..."` 等）；
- 用 `QTextBrowser` 展示 HTML；
- `.html` / `.qss` 资源；
- 用 `QLabel` 富文本作为主要布局手段。

## 2. 现状盘点（2026-12-14）

| 类别 | 现状 | 规模 |
|---|---|---|
| HTML 生成/使用 | `mingLiPanelHtml`、`palaceDetailHtml`、`legendHtml`、金口诀/穿壬、详情对话框、术语对话框、帮助资源 | 约 60 处引用；命理 HTML 单函数约 561 行 |
| QSS | `theme.cpp` 整段 QSS + 各控件 `setStyleSheet` | 约 100 行 QSS；22 处 `setStyleSheet` 调用 |
| 富文本视图 | `RichTextView`（QTextBrowser 子类）、`QTextBrowser` 共约 10 个 | 仍依赖 HTML |
| 命理表 | `MingLiView` 已用 QTableView + delegate 自绘，但 delegate 仍用 HTML 片段 | 阶段 2 的混合方案 |
| 标准控件 | QComboBox 57、QPushButton 54、QToolButton 20、QLabel 49、QDialog 38、QListWidget 15、QTextBrowser 22、QLineEdit 9、QSpinBox 12（引用计数，含重复） | 外观仍受 QSS/平台样式影响 |
| 已自绘基础 | `BoardWidget`、`ToolButton`、`NavItemDelegate`、`PillarStrip`、`InfoRows`、`NavIndicator`、`MingLiView` | 可作为纯 C++ 控件模板 |

## 3. 目标架构

```
libqimen（无 Qt 核心）
        │
        ├── UiModel：纯 C++ 数据结构
        │     ├── UiDocument / UiParagraph / UiRun / UiLink
        │     ├── UiTable / UiCell / UiSpan
        │     └── Theme tokens（颜色、字体、圆角、间距）
        │
        ├── NativeTextView : QAbstractScrollArea
        │     └── QTextLayout 排版 + QPainter 绘制 + 链接命中
        │
        ├── NativeTable : QAbstractScrollArea
        │     └── 行列/跨行/选中/链接/滚动，纯 C++ 数据
        │
        └── NativeWidgets（无 QSS）
              ├── NativeButton（已有 ToolButton 扩展）
              ├── NativeList / NativeNav
              ├── NativeScrollBar / NativeTabBar
              ├── NativeComboBox / NativeSpinBox / NativeLineEdit
              └── NativeDialog（无边框窗口 + 自绘标题/按钮）
```

### 3.1 文本模型

```cpp
struct UiRun {
    QString text;
    QColor color;
    QFont font;
    bool bold = false;
    bool underline = false;
    QString link;   // 空 = 普通文本
};

struct UiParagraph {
    QVector<UiRun> runs;
    int indent = 0;
    qreal spacing = 0;
    Qt::Alignment align = Qt::AlignLeft;
};

struct UiDocument {
    QVector<UiParagraph> blocks;   // 将来扩展 UiTable
};
```

渲染：`QTextLayout` 逐段排版，`QPainter` 绘制；链接用布局的 `anchorAt()` 命中。

### 3.2 表格模型

```cpp
struct UiCell {
    UiDocument content;  // 或 QVector<UiRun>
    int row_span = 1;
    int col_span = 1;
    QColor background;
};

struct UiTable {
    QVector<QVector<UiCell>> cells;
    QVector<qreal> column_ratios;
    int selected_column = -1;
};
```

## 4. 迁移阶段

### P0 文档与规则（本轮）

- 新增本文档；
- `README`、`AGENTS` 写入“纯 C++ UI”定义与禁止项；
- 建立静态检查约定（见第 6 节）。

### P1 NativeTextView（替换所有 HTML 富文本）

- 新增 `UiDocument` 与 `NativeTextView`；
- 迁移：
  - 宫位详情 / 图例；
  - 金口诀 / 穿壬详情 / 命理说明；
  - 详情对话框、术语对话框、帮助；
- 删除 `RichTextView` 的 QTextBrowser 依赖与所有 `setHtml`；
- 保留 Qt 的 `QTextLayout`（不是 HTML）。

### P2 命理表去 HTML

- `MingLiView` 不再解析 HTML；
- 新增 `MingLiTableModel`，直接从 `qimen::MingLi` / `ChartData` 构建 `UiTable`；
- delegate 用 `QTextLayout` 绘制，不再 `QTextDocument::setHtml`；
- 删除 `mingLiPanelHtml()`（约 561 行）与 `wuxingHtml` 的 HTML 拼接；
- 链接/选中列/跨行由模型与绘制逻辑提供。

### P3 去 QSS

- `Theme` 删除 QSS 字符串与 `qApp->setStyleSheet`；
- 用 `QPalette`（基础色） + 自绘控件实现外观；
- 替换：
  - `QPushButton` / `QToolButton` → `NativeButton`；
  - `QListWidget` → `NativeList`（导航可直接用已有 delegate 逻辑）；
  - `QScrollBar` → `NativeScrollBar`；
  - `QTabBar` → `NativeTabBar`；
  - `QLabel` 作为纯文本标签可保留（不带样式表），或改 `NativeLabel`。

### P4 自绘输入控件与对话框

- `NativeComboBox`：自绘弹层、键盘、焦点；
- `NativeSpinBox`：数字/步进/输入；
- `NativeLineEdit`：`QTextLayout` + `QInputMethod`，保留输入法；
- `NativeDialog`：无边框窗口、自绘标题/按钮/阴影；
- `QMessageBox` → `NativeMessageBox`；
- **系统原生 `QFileDialog` 保留为例外**。

### P5 验收

- 静态检查零命中（第 6 节）；
- Linux 构建、`ctest` 单测 + UI smoke；
- 浅色/暗夜/Mini/命理/对话框截图回归；
- 输入法、复制、无障碍手工回归。

## 5. 例外

| 例外 | 原因 |
|---|---|
| `QFileDialog` 原生文件选择 | 系统集成、权限、路径；不是应用绘制 |
| `QTextLayout` / `QTextDocument`（不调用 `setHtml`） | 文本排版引擎；不是 HTML/CSS |
| 系统标题栏 | 当前使用原生窗口 chrome |
| 平台输入法/无障碍接口 | 必须保留才能输入中文/读屏 |

## 6. 静态检查

目标：UI 代码中零命中。

```bash
# 禁止 HTML / QSS
rg -n "setStyleSheet|setHtml|QSS|<table|<span|\.html" app/
# 禁止 QTextBrowser 作为 HTML 容器
rg -n "QTextBrowser" app/
```

允许命中：注释、文档、平台例外说明。

## 7. 风险

| 风险 | 说明 | 缓解 |
|---|---|---|
| 文本选择/复制 | 自绘文本默认失去 QTextBrowser 的选择/复制 | `NativeTextView` 自行实现选择/复制，或保留只读 |
| 输入法 | 自绘 LineEdit 需处理 `QInputMethodEvent`/候选窗 | 复用 Qt 输入法接口，先做输入框原型 |
| 无障碍 | 自绘控件默认无读屏信息 | 实现 `QAccessibleInterface` 或暴露 accessibleName/role |
| 长文本性能 | QTextLayout 每次重建 | 缓存布局，只重排可见区 |
| 工作量大 | 输入控件/对话框是数周级 | 分阶段、可回退，先文本/表格后输入 |

## 8. 当前进度

- P1：`UiDocument` + `NativeTextView`；详情/图例/穿壬/金口诀/术语/详情对话框/帮助全部迁移；
- P2：命理表 `MingLiTableModel` + `QTextLayout` delegate，删除 HTML/QTextDocument；
- P3：`NativeStyle`（QProxyStyle）+ `QPalette` + 自绘面板/卡片/列表，删除全部 QSS；
- P4：输入控件/对话框外观由 NativeStyle/调色板统一；历史备注改 `QPlainTextEdit`；
  Qt 的输入法/无障碍/文本编辑逻辑保留，不重写输入法；
- 静态检查：`tools/check_pure_cpp.sh`，app/ 中
  `QTextBrowser/QTextDocument/QTextDocumentFragment/QTextEdit/QWebEngine/WebKit/setHtml/setStyleSheet/QSS/.html`
  归零；
- 例外：系统原生 `QFileDialog`；`QPlainTextEdit`（纯文本，无 HTML）；
  Qt 输入控件（QLineEdit/QComboBox/QSpinBox）保留输入法/无障碍，外观由 C++ 绘制。
