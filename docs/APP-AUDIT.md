# APP 顶层审核

> 目标：库完成 ABI/历法重构后，确认 Qt Widgets 前端只保留 UI 职责，并补齐 APP 层的状态、错误与持久化边界。
> 库边界见 [`LIBQIMEN-AUDIT.md`](LIBQIMEN-AUDIT.md)，模块职责见 [`ARCHITECTURE.md`](ARCHITECTURE.md)。

## 1. 分层结论

```text
libqimen：排盘、历法、心盘 overlay、四害/神煞/命理选择
app：
  services/session_controller   会话状态与唯一重排入口
  services/history_store        历史 JSON 序列化/校验/迁移
  render/panels/dialogs         只读 ChartData、排版、绘制、输入
  theme                         主题、颜色、字体
```

APP 中不再手写宫位 overlays、四害状态或十神/命理选择规则。

## 2. 本轮修正

### 2.1 心盘 overlay 下沉

原来的 `SessionController::rebuild()` 手写：

- 九宫八神/九星/八门/天地盘干；
- 暗干；
- 天盘/地盘四害状态；
- 单宫手动编辑的同样字段。

现改由 libqimen 提供：

```cpp
bool qimen::apply_xinpan_fill(ChartData&, const XinPanFillResult&);
bool qimen::apply_xinpan_cell(ChartData&, int palace, const XinPanCell&);
```

`SessionController` 只负责保存 `XinPanFillResult` / 单宫选择状态并调用库函数。

### 2.2 排盘错误不再静默丢失

`SessionController` 现在保存 `chartError()`，通过已有 `notice` 信号显示；成功重建时清空。`create_chart_data` / `create_jinkou_panel` 返回的 `expected` 错误不再被折叠成空盘。

### 2.3 历史恢复一致性

- `HistoryEntry::fromJson` 校验版本、盘型、时间、自选局、向角度、山向参数；
- `applyOptions` 恢复派生状态 `customJuIndex_`；
- 历史迁移复制失败时保留旧文件，不再出现“找不到目标却删除源文件”的数据丢失路径；
- `MainWindow` 历史恢复不再重复计算自选局索引；
- 心盘 `XinPanFillResult` / 单宫 `XinPanCell` 写入历史 JSON，恢复时通过
  `SessionController::restoreXinPan` 整体应用；
- 历史去重签名 `signature()` 包含心盘 overlay，避免不同手工布局被误合并。

### 2.4 APP 服务层测试

新增 `qimen_app_tests`（QtCore，不引入 QtTest）：

- 历史 JSON round-trip；
- 非法盘型/时间/版本拒绝；
- 会话错误传播；
- 自选局索引恢复；
- 心盘 fill / 单宫 overlay 历史持久化与恢复；
- APP 年份范围边界校验。
- 单实例：`qimen_ui_interaction_tests` 在隔离 `XDG_RUNTIME_DIR` 下启动真实
  sd-varlink 服务并调用 `activateExisting()`，验证隐藏窗口被激活；同时修复了
  缺少 `SD_VARLINK_SERVER_INHERIT_USERDATA` 导致激活回调拿不到窗口的缺陷。

### 2.5 时间范围统一

APP 对外时间范围统一为 1900–2200（`app::limits`），覆盖时间选择器、
山向年份、历史校验与会话 setter；核心历法表格/天文回退支持更宽，
但 UI 只承诺这一产品范围。

### 2.6 文档构建抽离

宫位详情与四害图例已从 `MainWindow` 抽到
`app/render/detail_documents.*`，只依赖 `ChartData` 与 `Theme`。

## 3. 当前仍需人工/后续关注

1. 宫位详情/图例已抽离；`MainWindow` 仍负责窗口组装、历史/设置/导出，可继续拆历史协调器；
2. 颜色/字体/动画仍需真实 Wayland/KWin 环境人工回归；
3. 无障碍/输入法需人工回归。

## 4. 验证

```text
ctest -j24               全量通过
  qimen_app_tests        APP 服务状态/持久化
  qimen_abi_docs         ABI 门禁
  qimen_abi_docs_selftest ABI 生成器解析自测
  qimen_unit_tests       核心 + golden
  qimen_ui_interaction_tests UI 交互回归（离屏 QtTest）
  qimen_rule_oracle_tests 独立 JS 规则样例对拍
  6 × UI smoke           六盘
  mini/full smoke
HKO / Zenodo             日期级 0 差异
ASan/UBSan               全日期 + 全功能矩阵
GCC/Clang                构建通过
check_pure_cpp / NoQt    通过
```

> 上面的 ASan/UBSan 全日期/全功能矩阵为历史快照；当前验证结果见
> [`FUNCTIONAL-AUDIT.md`](FUNCTIONAL-AUDIT.md)。
