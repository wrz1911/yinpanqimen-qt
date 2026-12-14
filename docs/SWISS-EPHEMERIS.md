# Swiss Ephemeris 调研

> 完整回归测试（含 1900–2052 与 1900–2100 分段、上游 tyme 对照）见 [`libqimen/third_party/tyme4cpp/docs/REGRESSION-TEST-REPORT.md`](../libqimen/third_party/tyme4cpp/docs/REGRESSION-TEST-REPORT.md)。

> 结论先说：**Swiss Ephemeris 是天文星历的高精度压缩实现，不是中国农历的官方权威，也不能直接并入 MIT 项目。**
> 适合作为独立验收 oracle，不适合作为 libqimen 的运行时依赖。

## 1. 它是什么

- 作者：Dieter Koch、Alois Treindl / Astrodienst；
- 定位：面向占星/考古天文的 C 星历库，同时可用于天文计算；
- 当前版本：**2.10.04**（文档修订 2026-11-28）；
- 从 2026 年 4 月起以 **JPL DE441** 为底层；2026-11-21 之后的 `sepl*.se1` 是细分辨率版本；
- 覆盖约 **13000 BCE – 17000 CE**；
- 太阳、月亮、行星、约 90 万颗小行星、约 800 颗恒星；
- 工作模式：
  - 压缩 Swiss Ephemeris 文件（约 125 MB，替代 DE441 的 2.8 GB）；
  - 完整 JPL DE441 文件；
  - Moshier 解析星历（无数据文件）。

官方文档：
[astro.com/swisseph](https://www.astro.com/swisseph/swisseph.htm)、
[GitHub 源码](https://github.com/aloistr/swisseph)。

## 2. 精度

官方给出的压缩星历与 DE441 的偏差：

| 天体 | 地心视位置最大偏差 | 平均 |
|---|---:|---:|
| 太阳 | 0.32 mas | 0.05 mas |
| 月亮 | 1.71 mas | 0.20 mas |
| 水星 | 0.40 mas | 0.05 mas |
| 金星 | 1.12 mas | 0.06 mas |
| 火星 | 0.53 mas | 0.04 mas |
| 木星 | 0.83 mas | 0.14 mas |
| 土星 | 1.12 mas | 0.17 mas |

与 JPL Horizons 的实测一致性：压缩文件约 0.2–0.74 mas，完整 JPL 文件约
0.003–0.14 mas；月球约 2 mas。这个量级远小于农历民用历需要的秒级/分钟级精度。

Moshier 模式不需要数据文件，但行星约 1″、月亮数角秒，比 JPL 模式慢约 10 倍，
只适合无数据文件时的降级。

**注意**：星历精度不等于农历精度。节气/朔还取决于 ΔT、UTC+8 转换、视黄经
定义与求根；这些环节的错误可以远大于 1 mas。

## 3. 数据文件

- 122 个 `.se1` 文件，全部约 125 MB；
- 行星文件 `sepl_*.se1` 每个约 0.9 MB；
- 月亮文件 `semo_*.se1` 每个约 1.3 MB；
- 1800–2399 对应 `sepl_18.se1`、`semo_18.se1`，约 2.2 MB，足够覆盖本项目
  1900–2200 的验收范围；
- 文件必须成组更新，不能把旧/新 `sepl*.se1` 混放，否则木星/土星在文件边界
  可能出现度数级错误；
- 下载目录：`https://github.com/aloistr/swisseph/tree/master/ephe`。

这些文件**不进入本仓库**；如使用，应放在 `data/astronomy/raw/swisseph/`，
由用户自行拉取，并在验收报告中记录文件日期与 SHA-256。

## 4. 许可证：不能直接并入 MIT 项目

Swiss Ephemeris 采用双许可证：

1. **AGPL**：一旦链接/分发 Swiss Ephemeris，整个项目需按 AGPL 兼容方式发布；
2. **Swiss Ephemeris Professional License**：商业授权，官方价格约 700 CHF / 6 年。

本项目是 MIT。因此：

- **不能**把 Swiss Ephemeris 源码或 `.se1` 数据直接放进 libqimen 并继续以 MIT 发布；
- **不能**把其 C 代码静态链接进 `libqimen`；
- 只能作为**独立外部工具/独立进程**做验收对照，并且不随项目分发；
- 若要把 Swiss Ephemeris 作为运行时依赖，项目必须改为 AGPL 或购买专业许可。

这也是本项目没有直接接入 `pyswisseph` 的原因：`pyswisseph` 本身也是 AGPL。

## 5. 用它做农历验收的正确方式

Swiss Ephemeris 提供太阳/月亮的地心视黄经，但不直接实现中国农历规则。正确链路是：

1. `swe_set_ephe_path()` 指向用户自行下载的 `.se1`；
2. `swe_utc_to_jd()` / `swe_utc_time_zone()` 统一 UTC+8 与 TT；
3. `swe_calc_ut()` 取太阳地心视黄经，求 15° 整数倍根；
4. 取月亮-太阳视黄经差求朔；
5. 再按 GB/T 33661 的冬至月、闰月规则编算；
6. 与紫金山/HKO 官方日期和时刻比对。

**不能省略 ΔT**：

- Swiss 自带 ΔT 模型（历史段采用 IERS/天文年历表，长期段采用
  Stephenson–Morrison–Hohenkerk 2016）；
- JPL Horizons 与 Swiss 的 TT−UT 取值不同，世纪尺度会影响秒级；
- 若要求秒级，必须统一 IERS EOP/ΔT，并记录版本；
- 否则“星历精度 1 mas”会被几十秒的时间尺度误差吞掉。

## 6. 与现有来源对比

| 来源 | 性质 | 精度/权威 | 许可证 |
|---|---|---|---|
| 紫金山天文台 / GB/T 33661 | 国家历法规则与颁行 | 最终权威 | 官方标准/资料 |
| HKO | 官方民用历日期表/API | 日期级权威，公开 | 政府公开数据 |
| JPL DE440/DE441 | 原始高精度星历 | 星历权威 | 公有领域 |
| **Swiss Ephemeris** | DE441 压缩 + 占星扩展 | 星历极精确，非历法权威 | **AGPL/商业** |
| Zenodo DE421 数据集 | 独立复算 | 第二来源 | CC BY 4.0 |
| tyme 实现 | 本项目实现 | 被验收对象 | MIT |

Swiss Ephemeris 的 0.2–0.74 mas 星历精度高于当前 tyme 所需，但它不能替代
紫金山官方历法；它只是一个非常强的**数值星历 oracle**。

## 7. 本机独立对拍结果

为了验证修正后的算法，本机临时编译 Swiss Ephemeris 2.10.04，
使用 `sepl_18.se1`、`semo_18.se1`（1800–2399）复算节气太阳视黄经根：

```text
2012–2024 ΔT 连续化、远期采用 SHM 2016、章动升级为 IAU 2000B 后
项目 vs Swiss/DE441（project−Swiss）：
  1900–2052：最大 2.51 秒，平均 +0.29 秒
  1900–2100：最大 2.51 秒，平均 +0.29 秒
Zenodo/DE421 旧记录 vs Swiss：最大 44.9 秒，平均 −8.56 秒
```

结论：

- Swiss 的 DE441 星历精度极高，但它自带 ΔT 模型，和 Zenodo/DE421 的时间尺度
  不完全一致；
- 已修复 2012–2050 分段在节点处的跳变，并把远期外推统一为公开发表的
  SHM 2016 三次式（2024–2036 为平滑过渡）；
- 修复后与 Swiss/DE441 在 1900–2052 与 1900–2100 最大均为 2.51 秒、
  平均 +0.29 秒；5 秒目标在两个范围均已达到；
- 章动从截断 10 项升级为 IAU 2000B（77 项，ERFA/SOFA 派生，BSD-3 许可），
  模型残差最大约 1.70 秒，剩余主要来自截断太阳几何黄经；
- IERS EOP 20 C04 核查（1972–2026）显示当前 ΔT 模型相对观测 TT−UT1 最大
  0.67 秒、平均 +0.04 秒，DUT1 约 −0.676…+0.811 秒，小于当前星历模型残差；
- 剩余约 1.70 秒来自截断太阳几何黄经模型，0.05″（约 1.2 秒）模型目标仍未达到；
- 单源记录校准已回滚，不再作为目标；
- 日期级 HKO 仍全量一致；
- 这正是为什么需要多来源 + 官方秒级数据，而不是单源校准。

Swiss 源码/数据只存在于本机临时目录与 `data/astronomy/raw/swisseph/`（Git 忽略），
没有进入 MIT 项目。

复现当前 fork 的瑞士对拍产物：

```bash
python3 tools/swiss_precision_check.py --swiss-src /tmp/swisseph-src
```

脚本把 Swiss 当作外部工具编译临时探针，结果写入
`data/astronomy/reference/swiss-report.json`（Git 忽略），不会改变项目运行时
依赖；报告中的 1900–2052 与 1900–2100 分别统计。

## 8. 建议

1. **不并入运行时**，保持 MIT；
2. 如需要，作为独立 `swetest`/外部进程验收，数据放 `data/astronomy/raw/swisseph/`；
3. 只用物理星历，不使用其占星/hypothetical 对象；
4. 验收结果必须同时记录 Swiss 版本、`.se1` 文件日期、ΔT/EOP 来源；
   报告秒级残差时同时注明范围（1900–2052 / 1900–2100）和误差方向（project−oracle）；
5. 若目标是“中国农历权威”，优先级仍是紫金山/GB/T > HKO > JPL/Swiss 复算；
6. 若目标是“秒级星历复算”，Swiss + DE441 + 统一 ΔT 是当前最实用的独立方案。

## 9. 引用

- [Swiss Ephemeris 官方文档](https://www.astro.com/swisseph/swisseph.htm)
- [Swiss Ephemeris GitHub](https://github.com/aloistr/swisseph)
- [官方许可证说明](https://github.com/aloistr/swisseph/blob/master/LICENSE)
- [Stephenson, Morrison & Hohenkerk (2016), Measurement of the Earth's
  rotation: 720 BC to AD 2015](https://doi.org/10.1098/rspa.2016.0404)
- [pyswisseph（AGPL）](https://pypi.org/project/pyswisseph/)
- [JPL DE441](https://ssd.jpl.nasa.gov/planets/eph_export.html)
- [GB/T 33661-2017](https://std.samr.gov.cn/gb/search/gbDetailed?id=n4aXcLrEnvA%3D&mode=p)
