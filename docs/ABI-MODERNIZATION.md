# qimen 公共 ABI 迁移说明

> 这是 fork，不承诺兼容上游旧 ABI。公共结构以可读性、固定大小和值语义优先。
> 本文明确记录已发生的破坏性变更，方便人类和 LLM 直接引用。
> 实际字段/枚举由 [`ABI-SURFACE.md`](ABI-SURFACE.md) 自动生成；本文只记录迁移决策。

## ChartResult

旧布局使用运行时 map：

```cpp
std::map<int, std::string> ag_m;
std::map<int, std::string> tian_men;
std::map<int, std::string> di_hu;
std::map<int, std::optional<PalaceResult>> pals;
```

新布局使用固定数组：

```cpp
std::array<std::string, 10> hidden_stems;   // 下标 1–9，0 未用
std::array<std::string, 12> tian_men;       // 下标 0–11
std::array<std::string, 12> di_hu;          // 下标 0–11
std::array<std::optional<PalaceResult>, 10> palaces; // 下标 1–9
```

迁移：

| 旧字段 | 新字段 | 说明 |
|---|---|---|
| `ag_m[g]` | `hidden_stems[g]` | g=1..9 |
| `tian_men[i]` | `tian_men[i]` | i=0..11 |
| `di_hu[i]` | `di_hu[i]` | i=0..11 |
| `pals[g]` | `palaces[g]` | 可选值；中宫 5 可能为 nullopt |

推荐使用安全访问器：

```cpp
const qimen::PalaceResult* p = result.palace(3); // 越界返回 nullptr
```

## MingLiResult

旧布局：

```cpp
std::map<std::string, std::string> si_zhu; // "nian"/"yue"/"ri"/"shi"
std::map<std::string, std::string> kong;
```

新布局：

```cpp
enum class PillarSlot : std::uint8_t { Year, Month, Day, Hour };
std::array<std::string, 4> si_zhu; // 年/月/日/时
std::array<std::string, 4> kong;   // 与 si_zhu 对应
```

调用方应使用 `pillar_slot_index(PillarSlot::Year)` 或固定下标，不再拼中文字符串键。

## ChuanRenResult

删除四个重复派生 map：

```cpp
tian_gans_map
tian_jiangs_map
tian_jiangs_char
kong_wang_map
```

这些值已分别存在于 `tian_gans` / `tian_jiangs` / `kong_wang` 等数组中。
建除十二神改为按地支索引的固定数组：

```cpp
std::array<std::string, 12> duty_by_branch;
```

工厂使用 `names::zhi_index(zhi)` 读取，不再构造 `std::map<string,string>`。

## ShanXiangItem

山向盘也去掉运行时字符串键 map：

| 旧字段 | 新字段 |
|---|---|
| `pals_t["gong3"]` | `palaces[3]` |
| `kong_gongs_t["3"]` | `kong_palaces[3]` |
| `exp[3]` | `expectations[3]` |

下标 1–9；0 未用；中宫 5 不参与山向八宫。

## 文档/注释约定

- 公共头说明下标约定、有效范围、`nullopt` 语义；
- 算法不变量以注释写清，UI 展示格式只在工厂/渲染层处理；
- 任何破坏性 ABI 改动都必须更新本文件；
- 回归顺序固定为：`ctest` → HKO 日期 → Zenodo 干支 → ASan/UBSan 全矩阵 → GCC/Clang。

## 名称输入改为 string_view

所有 `LoopTyme` 派生类型和 `from_name` 的名称参数由
`const std::string&` 改为 `std::string_view`。调用方传 `std::string`、
字面量或已有字符串视图都不需要额外分配；名称表本身仍是只读静态视图。

## content 查表返回类型

`content` 的只读表由 `std::map<std::string,T>` 改为
`ContentMap<T> = std::map<std::string,T,std::less<>>`。
顺序不变，但 `find` 支持 `std::string_view` 异质查找。

## PalaceNumber

新增强类型宫号 `PalaceNumber`，并提供 `palace_index()` / `palace_number()`
以及 `ChartData` / `ChartResult` 的重载访问器。旧的 int 访问器保留。

## SolarTermIndex

`SolarContext::term_index` / `ChuanRenContext::term_index` 由裸 int 改为
`SolarTermIndex`（0=冬至 … 23=大雪）。需要数组下标时显式调用
`term_index_value()`；需要从整数恢复时用 `term_index_from_value()`。

## 内部 Raw 桥接移出公共头

`qimen/time/bazi_bridge.h` 的 `RawBazi*` / `RawLiu*` 是 tyme -> 公共结果的
内部适配类型。已移动到 `libqimen/src/time/bazi_bridge.h`，公共头只保留
`qimen/time/tyme_bridge.h`。外部不应再 include 或依赖这些 Raw 类型；公共入口
继续使用 `BaziChart` / `BaZiDaYunResult` / `LiuYueItem` 等稳定结构。

## UI 五行动色移出核心库

`qimen::wuxing::of(char32_t)` / `of_first` 只用于 app 的文字/符号颜色分类，且包含
八神、天将、建除的固定配色；已移到 `app/theme/wuxing_lookup.*`。libqimen 只保留
`WuXing` 枚举、四害名称等语义数据，不再持有 UI 配色规则。外部若直接调用旧函数，
需要在 UI 层实现同样的显示分类。

## compute_chart 的盘型范围

`compute_chart` 只接受 `PanType::Shi`、`PanType::Ke`、`PanType::Xin`。
传入 `PanType::ShanXiang`、`PanType::ChuanRen` 或 `PanType::MingLi` 时现在返回
明确错误，不再静默按非刻盘（时盘）计算。需要山向/穿壬/命理时分别调用
`compute_shanxiang` / `compute_chuanren` / `compute_mingli`；六种盘型的统一入口
仍是 `create_chart_data`（内部按盘型分发）。

## BaZiDaYunResult.qi_yun_day

`BaZiDaYunResult` 新增 `qi_yun_day`，与已有的 `qi_yun_sui` / `qi_yun_month` /
`qi_yun_year` 以及 `BaziChart.jiao_yun.d` 对齐；数值来自
`BaziChart.jiao_yun`，用于补齐起运岁/月/日/年信息并与旧 JS
`computeBaZiDaYun().qiYunDay` 对拍。
