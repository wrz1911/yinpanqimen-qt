# 优化目标与验收门槛

> 完整回归测试（含 1900–2052 与 1900–2100 分段、上游 tyme 对照）见 [`libqimen/third_party/tyme4cpp/docs/REGRESSION-TEST-REPORT.md`](../libqimen/third_party/tyme4cpp/docs/REGRESSION-TEST-REPORT.md)。

> 原则：**先精度，后性能；不改变原有产品本意。**
> 本项目的本意是阴盘奇门六盘工具，历法是底座，不是把项目改造成通用天文软件。

## 1. 不可破坏的约束

- 六盘：时盘/刻盘/心盘/山向/穿壬/命理的行为与输出结构；
- 晚子时进位、穿壬不进位等既有口径；
- 农历月首、闰月、四柱、节气日期等日期级行为；
- C++ API、UI 功能、主题与交互；
- MIT 许可（Swiss Ephemeris 不并入）；
- 不使用 `-ffast-math` 之类的非确定性浮点优化。

## 2. 精度目标

### P0 日期级（必须）

- HKO 1901–2100：73,049 天农历日序、2,474 月首、4,800 节气日期全量一致；
- Zenodo 干支：55,883 天全量一致；
- 2033 闰十一月等边界正确；
- 8 个午夜边界节气单独标记，不把“官方日期 vs 精确瞬时”误判为算法错误。

### P1 秒级（目标，已达成）

- 精度基准：**直接计算的高精度星历**（Swiss/DE441），不是历史记录；
- 目标：最大 ≤ **5 秒**；
- 2012–2024 ΔT 连续化、远期使用 SHM 2016、章动升级为 IAU 2000B 后
  （project−Swiss）：1900–2052 共 3,672 条，最大 **2.51 秒**、平均
  **+0.29 秒**；1900–2100 共 4,824 条，最大 **2.51 秒**、平均 **+0.29 秒**；
- 剩余最大约 1.70 秒来自截断太阳几何黄经模型，不是浮点求根；
- 旧 Zenodo/DE421 记录最大 46 秒、平均 8.84 秒，说明记录表本身不是合适的目标；
- 曾按 DE421 校准到 3 秒的方案因 Swiss 独立对拍 45.6 秒被回滚。

### P2 独立验证

- Swiss/DE441 直接计算（project−Swiss）：1900–2052 与 1900–2100 最大均
  **2.51 秒**、平均 +0.29 秒；
- 与 Zenodo/DE421 旧记录仍有早期系统性差异（最大 46 秒、平均 8.84 秒）；
- 5 秒目标已在两个范围达成；下一步是升级太阳几何黄经模型（0.05″），而不是
  继续拟合记录；EOP/DUT1 已做可复现核查，不作为当前主项。

## 3. 性能目标

基线（GCC 16.2.1、Release、LTO、x86-64-v3，20,000/1,000 次）：

| 路径 | 历史基线 | 当前目标 | 当前实测 |
|---|---:|---:|---:|
| `resolve_time` + 农历文本 | 1,077 µs | ≤ 20 µs | **约 14–15 µs** |
| `compute_chart` | 31.5 µs | 不回退 | **约 13.3 µs** |
| `compute_shanxiang` | 67.1 µs | 不回退 | **约 26.5 µs** |
| `compute_shensha` | 50.2 µs | 不回退 | **约 20–30 µs** |
| `compute_bazi` | 211 µs | ≤ 250 µs | **约 33.4 µs** |
| `compute_mingli` | 465 µs | 不回退 | **约 50.8 µs** |

门槛：

- 任何优化不得让上述路径回退 >10%；
- 表外数据仍走天文算法，不能为速度改结果；
- 表内日期级与 HKO 全量对拍必须保持 0 冲突。

## 4. C++26 / 编译器特性

- C++26 目标；
- `std::span`、`std::ranges`、`std::bit_cast`、`std::numbers`、`std::format`、
  `std::array`、`std::optional`、`std::expected`；
- 九宫/十二位热路径用 `std::array` 替代 `std::map`，神煞用向量去重替代 `std::set`；
- 命理复用已算出的 `BaziChart`，不再重复排八字；
- `LoopTyme` 名称表改为 `std::span` 只读视图，去掉每个对象的名称向量复制；
- Release：`-O3` + LTO + `-march=x86-64-v3`；
- `-fno-math-errno`；
- 表驱动 + 线程本地确定性缓存；
- `std::simd` 当前 GCC 16 不可用，依赖自动向量化；GCC 17 后再评估。

## 5. 验收命令

```bash
cmake --build build -j8
./tools/test_on_demand.sh core          # 需要时按需运行；ABI 变化跑 abi
python3 tools/verify_astronomy.py       # 项目 vs HKO/Zenodo
python3 tools/cross_validate_astronomy.py  # 多来源交叉
```

报告（Git 忽略）：

```text
data/astronomy/reference/report.json
data/astronomy/reference/cross-report.json
```

## 6. 当前状态

```text
P0 日期级：通过
P1 秒级（直接 Swiss/DE441）：1900–2052 与 1900–2100 均达到（最大 2.51 秒，目标 5 秒）；
  剩余最大约 1.70 秒来自截断太阳几何黄经模型
P2 旧 DE421 记录：不作为目标（早期记录与 DE441 不一致）
性能：按 §3 最近一次记录（resolve_time+农历文本约 14–15 µs，compute_bazi 约 33.4 µs，
      compute_mingli 约 50.8 µs）；详细数据见 PERFORMANCE-EXPERIMENTS.md
```

**结论：日期级全量可对拍；ΔT 连续化、采用 SHM 2016 并升级 IAU 2000B 章动后，
1900–2052 与 1900–2100 对 DE441 最大均为 2.51 秒，5 秒目标达成；
剩余主因是截断太阳几何黄经模型（0.05″ 目标未达）。仍不能声明绝对权威；
下一步应升级太阳几何黄经星历；EOP/DUT1 已核查，而不是拟合旧记录。**

性能技术验证记录见 [`PERFORMANCE-EXPERIMENTS.md`](PERFORMANCE-EXPERIMENTS.md)。

全功能矩阵与覆盖空白见 [`FUNCTIONAL-AUDIT.md`](FUNCTIONAL-AUDIT.md)。
