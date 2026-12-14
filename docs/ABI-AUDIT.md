# ABI 文档自动审计

> 目标：让用户看到的 ABI 文档、公共头声明、字段注释三者一一对应。
> 唯一真源是 `libqimen/include/qimen/**`；文档不允许手写漂移。

## 1. 审计范围

`tools/check_abi_docs.py` 自动发现 `libqimen/include/qimen/**` 中全部公共
struct/enum，并生成：

- 7 个强类型枚举；
- 69 个公共结构（当前自动发现结果）；
- 123 个公共函数签名及声明上方 Doxygen 注释。

内部 `src/time/bazi_bridge.h` 的 `Raw*` 适配类型已移出公共头，不进入此表；
content/analysis/请求结构现在是公共类型的一部分。`names`、`content`、`utf8`、
`format`、`constants` 等公共 utility 函数以及 inline constexpr 辅助函数也进入
函数表；模板反射等无法按普通函数签名解析的接口由各自头文件说明。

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
3. 结构字段的 `{}` 初始化（如 `std::array<..., 10> palaces{};`）也能解析；
   无法解析的字段声明直接报错，不静默跳过；
4. `docs/ABI-SURFACE.md` 与头文件生成结果逐字一致。

`ctest` 中的 `qimen_abi_docs` 会运行它，`qimen_abi_docs_selftest` 则覆盖字段
解析器的回归；因此全量验收现在是：

```text
qimen_unit_tests
qimen_app_tests
qimen_abi_docs
qimen_abi_docs_selftest
qimen_ui_interaction_tests
qimen_rule_oracle_tests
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
