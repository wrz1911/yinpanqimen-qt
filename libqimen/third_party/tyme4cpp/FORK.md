# tyme4cpp fork

本目录是 [tyme4cpp](https://github.com/6tail/tyme4cpp) 的内部 fork。

## 上游

| 项 | 值 |
|---|---|
| 原作者 | 6tail |
| 上游版本 | v1.2.1 |
| 上游提交 | `a95c11d21c7f82ae1aa5aef2698bad3080757002` |
| 上游日期 | 2026-11-05 |
| 许可证 | MIT，见 `LICENSE` |

上游 README 保存在 `UPSTREAM-README.md`；CHANGELOG、LICENSE 原样保留；本项目不改变原作者署名与许可。

**本 fork 不再跟随上游更新。** 上游只作为来源、署名和 MIT 许可依据；后续演进
由本项目自行维护，所有修改随 libqimen 一起发布。

## fork 目的

让内置历法库与主项目使用同一套最新工具链基线，同时保持公开 API 和算法输出
不变。该 fork 只服务于 libqimen，不向上游提交兼容分支。

## 本地变化

- CMake 目标使用 C++26+，与主项目一致；
- 删除全局 `using namespace std` 与 `using namespace tyme::util`；
- 标准库名称显式限定为 `std::`；
- 头文件使用 `#pragma once`；
- `M_PI` 使用 `std::numbers::pi`；
- 旧 `snprintf` 字符串拼装改为 `std::format`；
- 保留上游的 `int64_t` 跨平台比较索引适配（32 位/Windows 的 `long` 宽度问题）。

**除明确记录的边界修复和新增 API 外，共同 API 的结果保持可对拍；差异、范围与数据见 `docs/REGRESSION-TEST-REPORT.md`。**

## 上游缺陷归因

上游 v1.2.1 的 `DT_AT` 表已经扩展到 2050 年，但 `dt_calc` 仍硬编码
`size = 122`，导致 2050 附近的 ΔT 外推偏大约 37 秒。这是上游原样存在的
边界遗漏，不是本 fork 引入的；本 fork 修正为真实表长。随后进一步发现旧表
2016–2050 新增分段在节点处不连续，且远期外推与公开长期模型偏差过大；
本 fork 将 2012–2024 节点改为 PCHIP，2024–2036 线性过渡到
Stephenson–Morrison–Hohenkerk 2016 长期式，详见回归报告。

同一轮全日期不变量扫描还发现：

- `LunarYear::get_months()` 从 `i=0` 开始调用 `LunarMonth::from_ym(year, 0)`，
  任何正常年份都会抛异常；已改为 1–12 并在闰月后插入闰月；
- `LunarMonth::validate()` 用字符串字面量下标生成异常，月份越界时存在
  越界读；已改为正常字符串拼接。

这两处同样是上游原样存在的缺陷。

原作者在没有大规模数据对拍和自动化验收的条件下手写历法库，出现这类边界
遗漏是正常的。本 fork 的价值是补上数据、对拍和测试基础设施，而不是否定上游；
原作者署名与 MIT 许可保持不变。

## 回归基线

演进前保存了 libqimen 时间桥 API 的 8 组日期输出快照，覆盖：

- 1900 起点；
- 普通公历日期；
- 闰年 2 月 29 日与晚子时进位；
- 闰月日期；
- 当前日期；
- 2027 法定假日；
- 2030 年末晚子时；
- 穿壬时间上下文、节气文本、农历简式/全式。

表驱快路径与原实现逐行一致；当前 `ctest` 全量通过。旧快照与本机数据不提交到项目仓库；
日期级由 HKO 交叉验收，秒级及上游对比见 `docs/REGRESSION-TEST-REPORT.md`。

## 与 libqimen 的融合

- `libqimen::time` 是公共时间边界；tyme 不进入公共头，内部适配文件可以包含 tyme。
- `resolve_time` 一次取得干支、农历、节气，避免重复构造同一时刻对象。
- `lunar_texts` 一次返回简式/全式，`chart_data_factory` 不再分别调用两次。
- `resolve_time` 成功时顺带填充同刻农历文本缓存；排盘引擎随后取文本直接命中。
- tyme 内部缓存节气（粗略/精确）、节气日、农历月朔日；按完整输入键，线程本地。
- 太阳/农历比较改为直接字段比较，绕开递归 `get_compare_index()`。
- 天文级数 `e_lon`/`m_lon` 增加输入位精确的固定容量缓存。
- `LunarYear::get_leap_month` 去掉每次 `LEAP` 向量拷贝；
- 新增 `tyme/calendar/tables.h`：1890–2210 的节气粗略/精确值和农历月首/月长，
  1900–2200 走 O(1) 表查询，表外继续走天文算法；
- 修正 `dt_calc` 的 `DT_AT` 表长度硬编码 122，并将 2012–2024 ΔT 节点改为
  PCHIP、远期改为 SHM 2016 长期式（2024–2036 平滑过渡）；精确节气表按新算法
  重生成，日期/农历表保持 HKO 兼容口径；`tools/gen_calendar_tables.cpp`
  从当前表既有 cursory 值重算 accurate 行，避免重新生成日期层；生成器同时输出
  FNV-1a 64 位表指纹，`tables.h` 编译期 `static_assert` 校验；
- 章动从截断 10 项公式升级为 IAU 2000B（77 项）；系数与算法改编自 ERFA
  `src/nut00b.c`（commit `1a8044cde5b7763295d472a6443387239127c6c8`，
  SOFA 派生，BSD-3-Clause，全文 `licenses/erfa-BSD-3-Clause.txt`）；
  与 Swiss/DE441 的模型残差最大约 2.79→1.70 秒；

## 性能与回归

同一 probe、同一 GCC 16、`-O3 -march=x86-64-v3`、无 LTO 下，当前 fork 对上游
v1.2.1 的共同 API 工作负载（2026-12-14 复核，9 次采样）：

| 工作负载 | 上游 median | fork median | 加速 |
|---|---:|---:|---:|
| 1900–2100 每日农历 | 3,637,210 µs | 12,763 µs | 285.0× |
| 1900–2100 节气 | 53,111.5 µs | 343.076 µs | 154.8× |
| 1900–2100 八字 | 279,803 µs | 1,085.02 µs | 257.9× |
| 1900–2100 童限 | 309,530 µs | 1,455.65 µs | 212.6× |

表路径覆盖 1890–2210，表外回退天文算法；完整测试矩阵、HKO/Zenodo/Swiss 精度、
上游功能差异与复现命令见 `docs/REGRESSION-TEST-REPORT.md`。性能数字不是
跨 CPU 常数；`lunar` 的缓存/调度波动也应看 median 与 cold。

## 上游同步

**不再同步上游。** 需要追溯来源时只查看本文件的基线记录；不要用上游文件覆盖本
目录，也不要把本 fork 的改动提交给上游。
