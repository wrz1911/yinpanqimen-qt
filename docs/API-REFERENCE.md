# qimen 公共 API 参考

> 本文件是给人类和 LLM 的入口说明：先看这里，再看头文件注释。
> 这是 fork，允许破坏旧 ABI；迁移见 [`ABI-MODERNIZATION.md`](ABI-MODERNIZATION.md)。
</br>
> 实际字段/枚举表见 [`ABI-SURFACE.md`](ABI-SURFACE.md)，生成与门禁见 [`ABI-AUDIT.md`](ABI-AUDIT.md)。

## 1. 模块边界

```text
qimen/time/      民用时间 -> 历法/四柱/节气上下文
qimen/engine/    六盘、八字、命理、穿壬、山向、金口诀、心盘
qimen/model/     ChartData / ChartResult / PalaceData
qimen/content/   术语与详细内容表
qimen/constants/ 名称、神煞、五行、长生等表
```

`libqimen` 不依赖 Qt/UI；UI 只能通过 `qimen::` 公共头调用。

## 2. 错误语义

| API | 失败表现 |
|---|---|
| `time::resolve_time` | `std::expected`，返回错误字符串 |
| `compute_chart` | `std::expected` |
| `compute_bazi` / `compute_dayun` | `std::expected` |
| `compute_mingli` | `std::expected` |
| `compute_chuanren` | `std::expected` |
| `compute_jinkou` | `std::expected` |
| `create_jinkou_panel` | `std::expected<ChartData, std::string>` |
| `create_chart_data` | `std::expected<ChartData, std::string>` |
| `compute_xinpan_fill` | 返回结果对象内的 `error` 字段，不抛异常 |
| `apply_xinpan_fill` / `apply_xinpan_cell` | 返回 `bool`；错误字段/非法宫号不修改 `ChartData` |
| `compute_liu_ri` | 月份干支不匹配时返回 `unexpected` |

`compute_chart` 仅接受 `PanType::Shi`、`PanType::Ke`、`PanType::Xin`；传入
`PanType::ShanXiang`、`PanType::ChuanRen` 或 `PanType::MingLi` 会返回错误。
山向/穿壬/命理分别用 `compute_shanxiang` / `compute_chuanren` / `compute_mingli`，
六种盘型的统一入口是 `create_chart_data`。

纯查询/构造器仍可能对非法索引抛出 `std::invalid_argument`；公共入口应先用
`resolve_time` 或显式范围检查。

## 3. 下标和可选值

### ChartResult

```cpp
std::array<std::string, 10> hidden_stems;  // [1..9]，[0] 未用
std::array<std::string, 12> tian_men;      // [0..11]
std::array<std::string, 12> di_hu;         // [0..11]
std::array<std::optional<PalaceResult>, 10> palaces; // [1..9]
```

推荐：

```cpp
const qimen::PalaceResult* p = result.palace(3);
if (p) { /* ... */ }
```

中宫 5 可以为 `std::nullopt`。

历史字段口径：`ChartResult::nongli` 保留农历十二月少「腊」字的旧行为，准确
文本请用 `time::lunar_texts`；`PalaceResult::mp` 是引擎的“门回本宫”（门伏吟）
标记，不是门克宫的门迫，门迫请用 `PalaceData::is_gate_po()`。

### MingLiResult

```cpp
enum class PillarSlot : std::uint8_t { Year, Month, Day, Hour };
std::array<std::string, 4> si_zhu; // 年、月、日、时
std::array<std::string, 4> kong;
```

使用 `pillar_slot_index(PillarSlot::Year)` 或固定下标，不拼字符串键。

### ChuanRenResult

```cpp
std::array<std::optional<std::string>, 13> tian_pan; // [1..12]
std::array<std::optional<std::string>, 13> tian_gans;
std::array<std::optional<std::string>, 13> tian_jiangs;
std::array<std::string, 12> duty_by_branch; // [0..11] 地支索引
```

### ChartData

`ChartData::palaces` 是算法结果转到 UI 的 0-based 存储；`PalaceData::palace_number`
保留传统宫号 1–9。`ChartData::operator[]` 接受宫号 1–9 并自行转换，不要混用
数组下标与宫号这两个约定。

## 4. 典型调用

```cpp
qimen::ChartRequest request;
request.year = 2026; request.month = 9; request.day = 23;
request.hour = 14; request.minute = 0;

auto result = qimen::compute_chart(request);
if (!result) {
    // 显示 result.error()
}
```

```cpp
qimen::ChartDataOptions options;
options.time = {2026, 9, 23, 14, 0, 0};
auto data = qimen::create_chart_data(options);
```

```cpp
qimen::BaZiRequest request;
request.year = 1986; request.month = 5; request.day = 29;
request.hour = 14; request.now_year = 2026;
auto bazi = qimen::compute_bazi(request);
```

## 5. 注释/文档规范

- 公共字段必须说明下标范围、0 值语义、可空语义；
- 返回值如果可能破坏 ABI，必须同步 `ABI-MODERNIZATION.md`；
- 算法不变量写在模块头；UI 字符串拼接只放在工厂/渲染层；
- 公共 ABI 变更时运行 `./tools/test_on_demand.sh abi`（ABI 门禁 + core + app），
  并按需补跑 HKO 日期、Zenodo 干支、ASan/UBSan、GCC/Clang；不要求每次改动后
  全量回归（见 [`TESTING.md`](TESTING.md)）。

## 6. Public API golden

`tests/unit/main.cpp` 的 `test_public_api_golden()` 对以下内容做 FNV-1a 哈希：

- 7 个固定日期/时刻；
- `resolve_time` 的历法/四柱/农历/节气字段；
- 六种盘型 `create_chart_data` 的字段、九宫、环、摘要；
- `create_jinkou_panel` 的摘要与金口诀存在性。

当前基线：

```text
golden_hash = 1261282922915940287
```

这是**输出兼容性门禁**，不是数学真值。若有意修改公共输出：

1. 先确认 HKO/Zenodo/Swiss 对拍仍通过；
2. 再更新 golden 常量；
3. 在 ABI/行为变更说明中记录原因。

## 7. 名称输入

`from_name` 与循环类型构造器接受 `std::string_view`；名称表为静态
`std::array<std::string_view, N>`，不会复制输入名称。

## 8. 宫号强类型

推荐新代码使用：

```cpp
qimen::PalaceNumber::One
qimen::palace_index(qimen::PalaceNumber::One) // 0
qimen::palace_number(qimen::PalaceNumber::One) // 1
```

`ChartData::operator[](PalaceNumber)` 和 `ChartResult::palace(PalaceNumber)`
提供强类型访问；旧 int 版本仍保留以支持现有调用。

## 9. 节气索引

时间桥返回 `SolarTermIndex`，不要假设它是 `int`：

```cpp
const int index = qimen::term_index_value(ctx.term_index);
const auto term = qimen::term_index_from_value(index);
```

数组/名称表仍按 0=冬至 … 23=大雪 使用。
