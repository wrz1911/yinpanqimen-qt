# 三层职责边界

> 本文只定义 tyme/libqimen/app 的**跨层归属**；目录、模块职责和数据流
> 以 [`ARCHITECTURE.md`](ARCHITECTURE.md) 为准，不重复维护。

> 目标：`tyme` 通用历法/干支库；`libqimen` 奇门算法层；`app` 只做 Qt/UI。

## tyme（通用）

现有职责：

- 公历/农历/节气/儒略日；
- 干支/六十甲子/十二长生/五行/藏干等通用类型；
- 八字的基础时间与节令计算；
- 通用名称表（只读 `array<string_view,N>`）；
- 通用缓存、历法表。

本轮新增到 tyme：

- `tyme::bazi::jie_index_for_month`；
- `tyme::bazi::jie_of_month`；
- `tyme::bazi::jie_days`；
- `tyme::bazi::si_ling_of`（人元司令）；
- `tyme::bazi::wang_xiang_of`（五行王相）；
- `tyme::bazi::liu_yue/liu_ri/liu_shi`（流月/流日/流时）；
- `tyme::bazi::shensha`（通用八字神煞规则与判定）；
- `tyme::bazi::xiaoyun`（小运顺逆与干支序列）；
- 名称输入 `string_view`、`SolarTermIndex` 强类型。

## libqimen（算法）

保留：

- 奇门九宫/八神/八门/九星/值符值使；
- 阴遁/阳遁、局数、飞步；
- 四害、空亡、驿马等奇门盘面规则；
- 金口诀、穿壬、山向、命理组合；
- 金口诀课体神煞与奇门术语映射；
- `na_yin_fix` 等本项目显示口径修正。

本轮迁出：

| 原位置 | 迁入 | 原因 |
|---|---|---|
| `bazi_bridge.cpp` 的五行生克函数 | `tyme::Element` 现有方法 | 通用五行关系 |
| `hour_text` | `tyme::EarthBranch` | 通用地支时辰 |
| `jie_of_month` / `jie_days` | `tyme::bazi` | 通用节令/八字 |
| `si_ling_of` | `tyme::bazi` | 通用人元司令 |
| 王相文本 | `tyme::bazi::wang_xiang_of` | 通用五行旺衰 |
| `compute_liu_yue/ri/shi` 循环 | `tyme::bazi::liu_*` | 通用八字历法查询；libqimen 只做 `Raw*` 适配 |
| `shensha_rules` / 八字神煞判定 | `tyme::bazi::shensha` | 通用八字规则；libqimen 只做输入适配 |
| `compute_xiaoyun` 规则 | `tyme::bazi::xiaoyun` | 通用小运顺逆；qimen 只做输入适配 |

## app（UI）

只负责：

- Qt Widgets/绘制/主题/输入；
- 调用 `libqimen` 公共 API；
- 显示格式化；
- 不实现历法、干支、节气、五行生克计算。

已检查：app 中的 `app::wuxing_lookup::of` 只做颜色/显示分类，排盘使用的 `WuXing`
语义由 libqimen 提供；没有把历法/五行生克算法写进 app。

## 后续可迁项

1. `names::kHeavenStems/kEarthBranches` 是 tyme 名称表的公共只读投影；
   保持现状，避免 qimen 公共头反向暴露 tyme；
2. `app::wuxing_lookup::of(char32_t)` 已从 libqimen 移到 app/theme，作为显示配色分类；
3. 金口诀课体神煞保持 libqimen：它们与金口诀盘面位置强相关。
