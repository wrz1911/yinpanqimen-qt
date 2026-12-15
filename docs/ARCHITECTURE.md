# 架构与工程约束

> 本文只描述当前架构、模块边界和数据流。
> 硬约束见 [`../AGENTS.md`](../AGENTS.md)，版本基线见 [`ENVIRONMENT.md`](ENVIRONMENT.md)，
> 构建流程见 [`../CONTRIBUTING.md`](../CONTRIBUTING.md)。

## 1. 分层

```
libqimen（零 Qt）
  engine / model / constants / content / analysis
        │ 只读领域数据
        ▼
app（Qt 6 Widgets）
  arch / dialogs / panels / render / services / theme
        │
        ▼
Qt：窗口、事件、输入法、无障碍、QTextLayout、QPainter
```

- `libqimen` 不知道颜色、字体、表格列宽、链接协议；
- `app` 不计算大运/流年/流月/流日/流时规则，只把它们映射成 `UiDocument`。

## 2. 目录

```
libqimen/
├── include/qimen/  types/utf8/format/constants/model/time/engine/analysis/content
├── src/
└── third_party/tyme4cpp/   历法库（运行时依赖，保留许可）

app/
├── main.cpp / win_main.cpp
├── main_window.{h,cpp}     窗口组装、导航、信息栏、侧栏
├── arch/                   CPU 基线指令自检
├── assets/                 app.qrc、帮助文本、图标
├── dialogs/                术语/详解/帮助/心盘/穿壬/消息框/文本输入
├── panels/                 导航/信息栏/四柱/工具按钮/金口诀
├── render/                 盘面/文本视图/命理表/原生 Wayland 背景
├── services/               历史/会话/单实例/路径
└── theme/                  主题/NativeStyle/标签调色板

tests/unit/                 核心单测
tests/ui/                   真实 Wayland Qt 交互测试（按需，不注册 CTest）
data/linux/                 桌面/AppStream/MIME/systemd units/Varlink IDL
licenses/                   运行时许可
```

## 3. 模块职责

| 模块 | 职责 |
|---|---|
| `main_window.*` | 窗口组装、Mini/完整切换、主题切换刷新 |
| `arch/cpu_features.*` | 启动时执行 CPU 基线指令自检 |
| `theme/theme.*` | 颜色/字体、`QPalette`、主题模式 |
| `theme/native_style.*` | QProxyStyle：按钮/Combo/Spin/LineEdit/Tab/滚动条 |
| `theme/label_role_filter.*` | `QLabel[role]` → `QPalette` |
| `render/native_document.h` | `UiRun/UiBlock/UiDocument` |
| `render/native_text_view.*` | 只读文本：QTextLayout 排版、滚动、链接 |
| `render/typography.h` | 弹窗/详情统一字号与段距 |
| `render/mingli_tables.*` | 命理表结构与配色 |
| `render/detail_documents.*` | 宫位详情与四害图例的 UiDocument 构建 |
| `render/mingli_view.*` | QTableView + QTextLayout delegate |
| `render/board_widget.*` | 九宫盘面、选择与动画 |
| `render/wayland_vulkan_backdrop.*` | 原生 Wayland/Vulkan 背景 |
| `render/software_backdrop.*` | 离屏截图/开发用软件背景 |
| `panels/*` | 导航、信息栏、四柱、工具按钮、金口诀 |
| `dialogs/*` | 术语/详解/帮助/心盘/穿壬/消息框/文本输入 |
| `services/*` | 历史、会话、单实例、路径 |
| `services/instance_server.*` | sd-varlink 单实例与 systemd socket |

## 4. 数据流

文本：

```
UiDocument -> UiBlock -> UiRun
  ├─ NativeTextView：QTextLayout + QPainter + 链接命中
  └─ MingLiDelegate：逐单元格 QTextLayout
```

命理：

```
ChartData.ming_li
  ├─ qimen::analysis::build_mingli_view（选择/年龄/流月起点/流日时）
  └─ build_mingli_tables（app：表格结构与颜色）
       └─ MingLiView（QTableView + delegate）
```

心盘：

```
XinPanFillResult / XinPanCell
  ├─ compute_xinpan_fill（libqimen）
  └─ apply_xinpan_fill / apply_xinpan_cell（libqimen）
       └─ ChartData（app 只渲染，不再手写宫位/四害）
```

会话错误：

```
create_chart_data / create_jinkou_panel
  └─ SessionController::chartError -> notice -> 窗口状态栏
```

单实例：

```
普通启动 -> activateExisting()
  ├─ 已有实例：Activate 后退出
  └─ 无实例：自建 socket / systemd socket activation
        -> sd-varlink READY -> 窗口
```

## 5. UI 纯化边界

- 不使用 HTML、QSS/CSS、`.ui`、`.html`、QML、WebEngine；
- 禁止 `setStyleSheet`、`setHtml`、HTML 字符串生成；
- 消息框、多行输入由 `MessageDialog`/`TextInputDialog` 自绘；
- 外观由 `QPainter`/`QTextLayout`、`NativeStyle`、`QPalette` 完成；
- 输入控件保留 Qt 输入法/无障碍行为，只自绘外观；
- 系统原生 `QFileDialog` 作为平台例外；
- 静态检查：`tools/check_pure_cpp.sh`。

UI 纯化决策与 L1/L2 历史记录在项目外 data 归档，不提交。

## 6. libqimen 边界

> 模块职责以本文为准；跨层归属规则另见
> [`LAYER-BOUNDARIES.md`](LAYER-BOUNDARIES.md)。

- 不 include 任何 Qt 头文件；
- 不使用 `QString/QColor/UiDocument`；
- 年份/大运/流年/流月/流日/流时选择、十神/神煞分类等规则在领域层；
- UI 只做布局、颜色、字体、动画、链接导航；
- 静态检查：`tools/check_core_no_qt.sh`。
- 内置 tyme fork 的边界、融合与性能说明见
  [`../libqimen/third_party/tyme4cpp/FORK.md`](../libqimen/third_party/tyme4cpp/FORK.md)。

## 7. 主题与原生渲染

- `Theme` 维护颜色/字体并写入 `QPalette`；
- `NativeStyle` 实时读 Theme；
- `LabelRoleFilter` 响应 `Theme::changed`；
- `MainWindow` 在主题切换时重刷面板背景、导航图标、副盘、命理/详情；
- `QSplitter` handle 由主题自绘，避免透明原生窗口下露黑缝；
- 原生 Wayland/Vulkan 架构、缩放、生命周期与失败策略见
  [`rendering/WAYLAND-VULKAN.md`](rendering/WAYLAND-VULKAN.md)。

## 8. 已知例外

- Qt 输入控件（`QLineEdit`/`QSpinBox`/`QPlainTextEdit`）与平台文件对话框；
- `NativeTextView` 只读；
- Windows/macOS 未在本机验证；
- 无障碍/输入法仍需人工回归；
- 分数缩放仅在本机 KWin 1.5× 验证，其他合成器/多 GPU 未验证。

## 9. 文档

- 文档索引：[`README.md`](README.md)
- 环境基线：[`ENVIRONMENT.md`](ENVIRONMENT.md)
- C++26/工具链：[`CXX26.md`](CXX26.md)
- 渲染：[`rendering/WAYLAND-VULKAN.md`](rendering/WAYLAND-VULKAN.md)
