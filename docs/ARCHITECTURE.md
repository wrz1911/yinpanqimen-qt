# 架构设计

> 更新：2026-12-14
> 当前模块/文件职责看 [`CODE-MAP.md`](CODE-MAP.md)。

## 1. 分层

```
libqimen（纯 C++，零 Qt）
   engine / model / content / analysis
        │ 只读领域数据
        ▼
app（Qt Widgets）
   dialogs / panels / render / services / theme
        │
        ▼
Qt：窗口、事件、输入法、无障碍、QTextLayout、QPainter
```

- `libqimen` 负责排盘、命理、金口诀、内容数据；不出现 Qt/UI 类型；
- `app` 负责布局、颜色、字体、动画、链接导航与绘制；
- 前端可替换：CLI/其他 GUI 可以只依赖 `libqimen`。

## 2. app 目录

```
app/
├── main.cpp / win_main.cpp
├── main_window.{h,cpp}
├── assets/        qrc / 图标 / shader / 帮助文本
├── dialogs/       术语、宫位详解、帮助、心盘、穿壬
├── panels/        导航、信息栏、四柱、工具按钮、金口诀
├── render/        盘面、文本视图、命理表、排版
├── services/      历史、会话、单实例、路径
└── theme/         主题、NativeStyle、标签调色板
```

## 3. 渲染

### 文本

```
UiDocument -> UiBlock -> UiRun
   NativeTextView：QTextLayout + QPainter + 链接命中
   MingLiDelegate：逐单元格 QTextLayout
```

不加载 HTML，不使用 QTextDocument/QTextBrowser/QTextEdit。

### 盘面/面板

- `BoardWidget`：九宫、符号、选择与动画；
- `JinKouView`：4×4 宫格/中宫；
- `PillarStrip` / `InfoRows`：四柱/信息栏；
- `NavItemDelegate`、`ToolButton`、`NativeStyle`：控件外观。

## 4. 主题

- `Theme` 维护颜色/字体并写入 `QPalette`；
- `NativeStyle` 用 C++ 绘制按钮/ToolButton/Combo/Spin/LineEdit/Tab/滚动条；
- `LabelRoleFilter` 把 `QLabel[role]` 转为调色板；
- 主题切换时 `MainWindow` 重刷面板、导航、副盘、命理与详情；
- 没有 QSS/样式表。

## 5. 领域数据

- `ChartData`：盘型、时间、四柱、九宫、附加盘；
- `qimen::analysis::build_mingli_view`：大运/流年/流月/流日/流时选择；
- UI 只把领域数据映射为表格/颜色/链接。

## 6. 构建与验证

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
./tools/check_pure_cpp.sh
./tools/check_core_no_qt.sh
```

- GCC 16 / Clang 23 双编译器；
- 自带单测 + 六盘型 UI smoke；
- Linux 一级平台；Windows/macOS 发布前单独验证。

## 7. 文档

- [`CODE-MAP.md`](CODE-MAP.md)：模块/数据流
- [`PURE_CPP_UI.md`](PURE_CPP_UI.md)：无 HTML/QSS 约束
- [`CXX26-AUDIT.md`](CXX26-AUDIT.md)：C++26 特性矩阵
- [`LIBQIMEN-AUDIT.md`](LIBQIMEN-AUDIT.md)：领域层解耦
