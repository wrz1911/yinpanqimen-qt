# 代码地图（重构后）

> 日期：2026-12-14
> 用途：重构后代码怎么分层、谁负责什么、数据怎么流动。
> 现行 UI 约束见 [`PURE_CPP_UI.md`](PURE_CPP_UI.md)；C++26 见
> [`CXX26-AUDIT.md`](CXX26-AUDIT.md)；领域审核见 [`LIBQIMEN-AUDIT.md`](LIBQIMEN-AUDIT.md)。

## 1. 分层

```
┌──────────────────────────────────────────────────────┐
│ app/：Qt 窗口、事件、布局、颜色、动画、输入法/无障碍 │
│  UiDocument ──> QTextLayout/QPainter                 │
│  MingLiTableSet ──> QTableView + 自绘 delegate       │
│  NativeStyle / QPalette / Theme                      │
└──────────────────────────────┬───────────────────────┘
                               │ 只读领域数据
┌──────────────────────────────▼───────────────────────┐
│ libqimen：纯 C++，零 Qt/UI 类型                      │
│  engine/  chart_data_factory  analysis/  content/    │
└──────────────────────────────────────────────────────┘
```

- `libqimen` 不知道颜色、字体、表格列宽、链接协议。
- `app/` 不计算大运/流年/流月/流日/流时规则，只把它们映射成 `UiDocument`。

## 2. app 文件职责

| 文件 | 职责 |
|---|---|
| `main_window.*` | 组装窗口、导航、盘面、信息栏、侧栏；主题切换刷新 |
| `theme/theme.*` | 唯一颜色/字体来源；`QPalette` 应用；主题模式 |
| `theme/native_style.*` | `QProxyStyle`：按钮/ToolButton/Combo/Spin/LineEdit/Tab/滚动条 |
| `theme/label_role_filter.*` | 把 `QLabel[role]` 转成 `QPalette` 颜色 |
| `render/native_document.h` | `UiRun/UiBlock/UiDocument`，`NativeTextView` 与命理表共用 |
| `render/typography.h` | 弹窗/详情统一排版：标题/副标题/正文/引用/注释间距 |
| `dialogs/help_dialog.*` / `dialogs/term_dialog.*` / `dialogs/detail_dialog.*` | 说明、术语、宫位详解弹窗（UiDocument） |
| `render/native_text_view.*` | 只读短文本视图：QTextLayout 排版、滚动、链接命中 |
| `render/mingli_tables.*` | 领域视图 → `MingLiTableSet`（表格结构/配色，不含领域计算） |
| `render/mingli_view.*` | QTableView + `QTextLayout` delegate，只读命理表 |
| `panels/jinkou_view.*` | 金口诀 4×4 宫格自绘，点击下钻 |
| `render/board_widget.*` | 九宫盘面自绘、选择/动画 |
| `panels/nav_item_delegate.*` | 导航条目自绘；QListWidget 只做容器 |
| `panels/pillar_strip.*` / `panels/info_rows.*` | 四柱与信息栏自绘 |
| `panels/tool_button.*` / `panels/nav_indicator.*` | 工具按钮/导航指示器自绘 |
| `services/history_store.*` / `services/session_controller.*` | 本地历史/会话状态，非领域规则 |
| `analysis`（libqimen） | 大运/流年/流月/流日/流时选择与默认值 |

## 3. 文本渲染管线

```
UiDocument
  └─ UiBlock（段间距/缩进）
       └─ UiRun（文本/颜色/粗体/下划线/链接/字号）
            │
            ├─ NativeTextView：逐段 QTextLayout，滚动 + anchorAt 命中
            └─ MingLiDelegate：逐单元格 QTextLayout，选中顶线/整格链接
```

- 不使用 `QTextDocument`/`QTextBrowser`/HTML；
- 字体来自 `Theme::uiFont`；颜色由调用方或语义色决定；
- `NativeTextView` 只读，不实现选择/复制；命理表同样只读。

## 4. 主题切换顺序

1. `Theme::apply()` 重建 `QPalette`，`QApplication::setPalette`；
2. `NativeStyle` 绘制时实时读 `Theme`；
3. `LabelRoleFilter` 监听 `Theme::changed`，刷新所有 QLabel role 颜色；
4. `MainWindow` 的 `Theme::changed` 合并到下一轮事件循环：
   - 重新设置 topBar/infoStrip/navPanel/sidePanel/boardHost 的 Window 色；
   - `refreshInfoStrip`、`refreshPanPanel`、`updateDetailHtml`；
5. `NativeTextView`/`JinKouView`/`BoardWidget` 等自绘控件直接 `update()`。

> 面板背景不能只依赖构造时的调色板；QSS 删除后必须在上面的第 4 步重刷。

## 5. 命理数据流

```
ChartData.ming_li
   │
   ├─ qimen::analysis::build_mingli_view（选择/年龄/流月起点/流日时）
   │        └─ MingLiViewData（纯字符串/结构）
   │
   └─ build_mingli_tables（app，映射成 UiDocument/颜色/表格）
            └─ MingLiTableSet
                 └─ MingLiView（QTableView + delegate）
```

## 6. 检查与例外

```bash
./tools/check_pure_cpp.sh       # app 无 HTML/QSS/WebKit/Qt 富文本
./tools/check_core_no_qt.sh     # libqimen 无 Qt/UI 类型
ctest --test-dir build           # 单测 + UI smoke
```

例外：系统原生 `QFileDialog`；Qt 输入控件保留输入法/无障碍行为，外观由
`NativeStyle`/调色板绘制；`QPlainTextEdit` 为纯文本编辑，不是 HTML 容器。

## 7. 本轮审查修复

- 主题切换后 topBar/infoStrip/navPanel/sidePanel/boardHost 背景色不刷新；
- `MingLiView` 表格宽度未扣布局边距，最后一列可能被裁切；
- `MingLiCell::link` 未被 delegate 读取，流月/大运整格链接点不到；
- 删除未使用字段 `UiBlock::align`、`MingLiCell::label`；
- 修复 `QTextCharFormat::setFont` 覆盖粗体：先字体后权重；
- 命理表 model 补 `DisplayRole/AccessibleTextRole` 与 accessibleName；
- 玄女说明合并到“玄女十六诀”按钮右键；左键保持外圈切换；
- 宫位详情/术语/详情/帮助统一字号层级、段距与内容边距。
- 清理 app/libqimen 未使用变量/死函数/符号比较警告。

## 8. 验证记录

- GCC 16.2.1 全量重建：app/ 与 libqimen/src 无警告；残留警告只在
  `libqimen/third_party/tyme4cpp`；
- `ctest` 单测 + 六盘型 UI smoke；
- Clang 23.1.7 构建 `qimen_unit_tests` 通过；
- `tools/check_pure_cpp.sh`、`tools/check_core_no_qt.sh` 通过；
- 亮/暗主题、命理、金口诀截图正常。

## 9. 未消除的例外

| 项 | 原因 | 后续 |
|---|---|---|
| Qt 输入控件（QLineEdit/QComboBox/QSpinBox/QPlainTextEdit） | 保留输入法、无障碍、文本编辑行为；外观由 NativeStyle 绘制 | 若坚持从零自绘输入引擎，需单独设计输入法/候选窗 |
| 系统 `QFileDialog` | 平台原生文件选择 | 作为平台例外 |
| `NativeTextView` 不支持选择/复制 | 只读短文本视图，避免重造文本选择 | 需要时增加只读选择层 |
| MSVC 未实测 | 本机无工具链 | 发布环境单独验证 |
| 主题切换未做 GUI 自动点击 | 以代码路径 + 亮暗启动截图验证 | 可补 GUI 自动化测试 |
