# 三层职责边界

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
- 名称输入 `string_view`、`SolarTermIndex` 强类型。

## libqimen（算法）

保留：

- 奇门九宫/八神/八门/九星/值符值使；
- 阴遁/阳遁、局数、飞步；
- 四害、空亡、驿马等奇门盘面规则；
- 金口诀、穿壬、山向、命理组合；
- 神煞规则表与奇门术语映射；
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

## app（UI）

只负责：

- Qt Widgets/绘制/主题/输入；
- 调用 `libqimen` 公共 API；
- 显示格式化；
- 不实现历法、干支、节气、五行生克计算。

已检查：app 中的 `wuxing::of` 调用仅做颜色/显示分类，实际五行映射仍由 libqimen
提供；没有把历法算法写进 app。

## 后续可迁项

1. `sexagenary_year` 包装可直接用 `tyme::SixtyCycleYear`；
2. `names::kHeavenStems/kEarthBranches` 是 tyme 名称表的重复投影，可改成
   从 tyme 表生成的只读视图；
3. `wuxing::of(char32_t)` 是通用字 -> 五行映射，可评估迁入 tyme；
4. 神煞规则保持 libqimen：它们是术数规则集，不是通用历法。
