# 优化目标与验收门槛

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

### P1 秒级（当前目标）

- 节气精确时刻对 Zenodo/DE421 北京时间：最大 ≤ **5 秒**；
- 当前：3,672 条，最大 **3 秒**，平均 **0.013 秒**；
- 方法：`term_calibration.h` 的逐年整数秒校准，仅修正精确瞬时；
  **不修正**用于日期索引的粗略表，因此 HKO 日期级不变；
- 校准来源：Zenodo 23097011 / CC BY 4.0，见
  [`calendar-accuracy.md`](calendar-accuracy.md)。

### P2 独立验证（未完成）

- 用 Swiss Ephemeris（外部进程，AGPL）或 JPL Horizons/DE440s 做**独立于校准来源**的秒级复核；
- 当前秒级提升是“对 DE421 的参考校准”，不是独立权威证明；
- 取得紫金山官方逐年资料后，以官方值为最终裁决。

## 3. 性能目标

基线（GCC 16.2.1、Release、LTO、x86-64-v3，20,000/1,000 次）：

| 路径 | 历史基线 | 当前目标 | 当前实测 |
|---|---:|---:|---:|
| `resolve_time` + 农历文本 | 1,077 µs | ≤ 20 µs | **约 14–15 µs** |
| `compute_bazi` | 5,386 µs | ≤ 250 µs | **约 210 µs** |

门槛：

- 任何优化不得让上述路径回退 >10%；
- 表外数据仍走天文算法，不能为速度改结果；
- 表内日期级与 HKO 全量对拍必须保持 0 冲突。

## 4. C++26 / 编译器特性

- C++26 目标；
- `std::span`、`std::ranges`、`std::bit_cast`、`std::numbers`、`std::format`、
  `std::array`、`std::optional`、`std::expected`；
- Release：`-O3` + LTO + `-march=x86-64-v3`；
- `-fno-math-errno`；
- 表驱动 + 线程本地确定性缓存；
- `std::simd` 当前 GCC 16 不可用，依赖自动向量化；GCC 17 后再评估。

## 5. 验收命令

```bash
cmake --build build -j8
ctest --test-dir build --output-on-failure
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
P1 秒级：通过（最大 3 秒，阈值 5 秒）
P2 独立秒级：待 Swiss/JPL/PMO
性能：14–15 µs / 210 µs，达到目标
```

**结论：可以声明“日期级全量可对拍、秒级在 5 秒内可复现”；不能声明“绝对权威”。**
