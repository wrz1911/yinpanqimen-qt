# ABI 文档自动审计

> 目标：让用户看到的 ABI 文档、公共头声明、字段注释三者一一对应。
> 唯一真源是 `libqimen/include/qimen/**`；文档不允许手写漂移。

## 1. 审计范围

`tools/check_abi_docs.py` 当前覆盖 **结果/领域 ABI**：

- 强类型枚举：`PanType`、`WuXing`、`SiHai`、`PalaceNumber`、
  `SolarTermIndex`、`PillarSlot`；
- 公共结构：`ChartResult`、`ChartData`、`PalaceData`、
  `ShanXiangItem`、`MingLiResult`、`ChuanRenResult`、`JinKouPan`、
  `XinPanFillResult` 及其组成结构；
- 33 个公共入口函数签名及声明上方 Doxygen 注释。

请求结构、Raw 桥接结构、content/analysis 展示结构不在本表；它们分别由
`API-REFERENCE.md`、头文件注释和对应模块文档说明，避免把实现细节伪装成 ABI。

## 2. 生成方式

```bash
python3 tools/check_abi_docs.py --write
```

生成：

```text
docs/ABI-SURFACE.md
```

不要手改这个文件。头文件字段/枚举/注释改动后，重新运行 `--write`，再检查
diff 是否只包含预期变化。

## 3. 自动门禁

```bash
python3 tools/check_abi_docs.py --check
```

该命令同时检查：

1. 每个纳入 ABI 的枚举值、结构字段都有注释；
2. 声明中的类型、默认值、数字枚举值没有丢失；
3. `docs/ABI-SURFACE.md` 与头文件生成结果逐字一致。

`ctest` 中的 `qimen_abi_docs` 会运行它；因此全量验收现在是：

```text
qimen_unit_tests
qimen_abi_docs
6 × UI smoke
qimen_ui_smoke_mini_full
```

## 4. 失败示例

例如把 `ChartResult::palaces` 从 `std::array<..., 10>` 改成 9，却没有同步
ABI 文档，`--check` 会输出：

```text
[ABI-DOC] docs/ABI-SURFACE.md 与头文件不一致；先确认改动，再运行 --write
[ABI-DOC] 首个差异在第 N 行:
  doc: | `palaces` | `std::array<std::optional<PalaceResult>, 10>` | — | 九宫结果...
  code: | `palaces` | `std::array<std::optional<PalaceResult>, 9>` | — | 九宫结果...
```

如果新增字段没有写注释，则直接报：

```text
[ABI-DOC] libqimen/include/qimen/model/chart_result.h: struct ChartResult::new_field 缺少注释
```

修复顺序：

1. 确认 ABI 改动是否真的需要；
2. 修改公共头声明和 Doxygen 注释；
3. 运行 `--write` 更新 `ABI-SURFACE.md`；
4. 在 `ABI-MODERNIZATION.md` 记录破坏性变更；
5. 跑完整验收。

## 5. 示范：一个字段的完整链路

```cpp
// 真源：chart_result.h
std::array<std::optional<PalaceResult>, 10> palaces{};  ///< 九宫结果，下标 1–9...
```

生成到 `ABI-SURFACE.md`：

```markdown
| `palaces` | `std::array<std::optional<PalaceResult>, 10>` | — | 九宫结果，下标 1–9... |
```

文档、声明、注释来自同一个解析结果；不是“人写一份、代码另写一份”。
