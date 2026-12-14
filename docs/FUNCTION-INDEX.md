# 公共函数索引

> 先读本表，再进对应公共头；下标/数组契约见 [`API-REFERENCE.md`](API-REFERENCE.md)。
> 函数签名/注释自动门禁见 [`ABI-AUDIT.md`](ABI-AUDIT.md)。

## 时间桥

| 函数 | 返回 | 说明 |
|---|---|---|
| `time::resolve_time(ChartRequest)` | `expected<SolarContext,string>` | 公历/农历/四柱/节气；非法时间错误 |
| `time::resolve_chuanren_time(ChartRequest)` | `expected<ChuanRenContext,string>` | 穿壬专用，不做晚子时进位 |
| `time::jie_qi_text(CivilTime)` | `string` | 节气区间文本 |
| `time::lunar_short/full(CivilTime)` | `string` | 农历简/全式 |
| `time::lunar_texts(CivilTime)` | `LunarTexts` | 一次计算简式与全式 |

## 主盘/工厂

| 函数 | 返回 | 说明 |
|---|---|---|
| `compute_chart(ChartRequest)` | `expected<ChartResult,string>` | 时/刻/心盘算法结果；其他盘型返回错误 |
| `create_chart_data(ChartDataOptions)` | `expected<ChartData,string>` | 算法结果转 UI/外部契约 |
| `create_chart_data_from_result(ChartResult, options)` | `ChartData` | 已有算法结果转数据 |
| `create_jinkou_panel(options, mode, difen)` | `expected<ChartData,string>` | 金口诀面板 |
| `parse_gongli(string_view)` | `optional<string>` | 中文公历文本 -> ISO 文本 |

## 八字/命理

| 函数 | 返回 |
|---|---|
| `compute_bazi(BaZiRequest)` | `expected<BaziChart,string>` |
| `compute_dayun(BaZiRequest)` | `expected<BaZiDaYunResult,string>` |
| `compute_dayun_from_chart(BaziChart, request)` | `BaZiDaYunResult` |
| `compute_xiaoyun(pillars, gender, count)` | `vector<string>` |
| `compute_yun_shensha(...)` | 大运/流年神煞 pair |
| `compute_liu_yue/year` | `expected<vector<...>,string>` |
| `compute_liu_ri(year, month, month_gz)` | `expected<vector<...>,string>`；月份不匹配返回错误 |
| `compute_mingli(MingLiRequest)` | `expected<MingLiResult,string>` |
| `xun_kong_of(gz)` | 旬空字符串 |

## 其它盘型

| 函数 | 返回 | 说明 |
|---|---|---|
| `compute_chuanren(ChuanRenRequest)` | `expected<ChuanRenResult,string>` | 穿壬 |
| `compute_shanxiang(degree, year)` | `vector<ShanXiangItem>` | 13 副盘；degree 归一化 |
| `compute_jinkou(chart, params, difen)` | `expected<JinKouPan,string>` | 金口诀 |
| `compute_jinkou_dun/liu_qin/yin_ke/xianqi_*` | optional/vector | 子法 |
| `compute_xinpan_fill(XinPanFillInput)` | `XinPanFillResult` | 结果内 `error` 字段 |
| `apply_xinpan_fill(ChartData&, XinPanFillResult)` | `bool` | `fill.error` 非空不修改 |
| `apply_xinpan_cell(ChartData&, int, XinPanCell)` | `bool` | 宫号 1–9，中宫 5 拒绝 |
| `xinpan_kun2_options` / `xinpan_build_fly_order` | pair / array | 心盘辅助 |

## 约定

- `expected` 是算法错误，不是异常；
- 纯查询/构造器仍可能抛 `invalid_argument`，公共入口应先用 `resolve_time` 校验；
- `ChartData::palaces` 是 0-based 存储，`PalaceNumber`/`operator[]` 接受 1–9；
- `ChartResult::palaces` 下标 1–9，0 未用，中宫可为 nullopt；
- `MingLiResult` 四柱固定顺序 `PillarSlot::{Year,Month,Day,Hour}`。

## 维护

新增/修改公共函数时必须同步：

1. 本表；
2. 对应头文件 `@file` 和 Doxygen 注释；
3. `API-REFERENCE.md` 的契约；
4. 如有输出变化，更新 golden 哈希。
