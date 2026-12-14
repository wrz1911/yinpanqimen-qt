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

上游 README、CHANGELOG、LICENSE 原样保留；本项目不改变原作者署名与许可。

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

**不改变历法规则、公开类型语义或输出格式；内部只做等价的实现/缓存优化。**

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

演进前后快照逐行一致；`ctest` 通过。快照保存在本机 data 分区
`/mnt/data/Src/yinpanqimen-dev/tyme-baseline-v1.2.1.txt` 与
`tyme-final.txt`，不提交到项目仓库。

## 与 libqimen 的融合

- `libqimen::time` 是唯一使用 tyme 的边界；tyme 不进入公开头。
- `resolve_time` 一次取得干支、农历、节气，避免重复构造同一时刻对象。
- `lunar_texts` 一次返回简式/全式，`chart_data_factory` 不再分别调用两次。
- `resolve_time` 成功时顺带填充同刻农历文本缓存；排盘引擎随后取文本直接命中。
- tyme 内部缓存节气（粗略/精确）、节气日、农历月朔日；按完整输入键，线程本地。
- 太阳/农历比较改为直接字段比较，绕开递归 `get_compare_index()`。
- 天文级数 `e_lon`/`m_lon` 增加输入位精确的固定容量缓存。
- `LunarYear::get_leap_month` 去掉每次 `LEAP` 向量拷贝。

## 性能结果

2026-12-14，GCC 16.2.1，Release + LTO + `-march=x86-64-v3`，
同一台机器，20,000 次时间桥+农历文本、1,000 次八字：

| 路径 | 优化前 | 优化后 | 加速 |
|---|---:|---:|---:|
| `resolve_time` + 农历简/全 | 1,077 µs | 156 µs | 6.9× |
| `compute_bazi` | 5,386 µs | 1,497 µs | 3.6× |

API 快照逐行一致，`ctest` 8/8。剩余热点主要是 `m_lon`、`dt_calc`、字符串/向量
拷贝；这些属于后续可继续优化的点，不是当前回归阻塞项。

## 上游同步

**不再同步上游。** 需要追溯来源时只查看本文件的基线记录；不要用上游文件覆盖本
目录，也不要把本 fork 的改动提交给上游。
