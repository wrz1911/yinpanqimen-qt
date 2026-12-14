# 日期核心与性能调研

> 更新：2026-12-14
> 目的：为 libqimen 的历法/时间计算选择可验证的性能路线，不引入未经验证的重写。

## 1. 结论

同类库真正拉开数量级差距的手段，不是把天文级数写得更“高级”，而是：

1. **serial day 作为核心表示**：日期先转成“距纪元第几天”，字段类型只做输入输出，
   避免每次运算都反复做 `year/month/day` ↔ 序列值转换；
2. **固定范围预计算表**：节气、农历月首、闰月等一次性生成，运行时只做数组/二分；
3. **缓存 + 前缀和**：把重复的 `O(N)` 扫描换成 `O(1)` 或 `O(log N)`；
4. **表外回退**：超出固定表范围时保留高精度天文算法，兼顾速度和覆盖范围；
5. **编译器/CPU 只放大算法收益**：LTO、`-O3`、`-march=x86-64-v3`、FMA/自动向量化
   有用，但不能替代表驱动；`-ffast-math` 会改变浮点结果，不能用于“结果一致”的约束。

## 2. 外部经验

| 来源 | 关键做法 | 对本项目的映射 |
|---|---|---|
| [Howard Hinnant, chrono-Compatible Low-Level Date Algorithms](https://howardhinnant.github.io/date_algorithms.html) | `days_from_civil` / `civil_from_days`；日期到 serial day 是廉价整数运算；字段类型只存字段 | 当前 tyme 大量对象/字段转换；应把“天序号”作为快速路径的核心 |
| [P0355R1 Extending `<chrono>` to Calendars](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0355r1.html) | `sys_days` 是 `time_point`；API 让“高效写法方便、低效写法不方便”；字段↔serial 转换是昂贵点 | 新日期核心应暴露 serial day，避免每个 getter 重新构造历法对象 |
| [lunar-ts](https://www.npmjs.com/package/lunar-ts) | 固定 1900–2100；压缩节气表；前缀和 + 二分；lazy getter | 本项目 UI 范围 1900–2200，完全适合表驱动；表外回退 |
| [sxtwl_cpp](https://github.com/yuangu/sxtwl_cpp) | 寿星天文历的 C++ 实现；v2 重新设计接口，作者称性能提升近一倍；高精度、宽范围、不依赖附表 | 表外保留天文算法；v2 说明“接口/对象设计”本身也是性能因素 |
| [C++20 `<chrono>` 日历](https://en.cppreference.com/w/cpp/chrono/year_month_day) | 标准库用轻量字段类型 + serial day；`constexpr`、无堆分配 | 新代码优先 `std::chrono::sys_days`、`std::array`、`constexpr` |
| [Siderust benchmarks](https://siderust.org/en/benchmarks/) | 高精度天文实现通常以 ERFA/SOFA 为基准，精度与速度要分开评估 | 表外算法继续以现阶段回归快照为准，不随意换天文模型 |

## 3. 本项目实测热点

优化前的 `gprof`：

- `m_lon` / `e_lon` 约 70%；
- `SecondUnit::get_compare_index` 约 10–14%；
- `std::string`/`std::vector` 拷贝、节气重复计算、农历月重复朔日计算；
- 同一时刻的农历简式/全式分别构造两套对象；
- `LunarYear::get_leap_month()` 每次复制 `LEAP` 向量。

## 4. 已落地路线

### 4.1 融合层

- `libqimen::time` 是 tyme 的公共时间边界；内部实现可直接包含 tyme，但公共头不暴露 tyme；
- `lunar_texts` 一次返回简式/全式；
- `resolve_time` 预热同刻农历文本缓存；
- 表外仍保留天文算法。

### 4.2 表驱快路径

- `calendar_tables.h` 覆盖 1890–2210；
- 1900–2200（界面范围）走：
  - 24 节气粗略/精确儒略日；
  - 农历月首儒略日、月长、闰月；
- 表外回退到原有天文级数；
- 生成器：`tools/gen_calendar_tables.cpp`。

### 4.3 表内结果验证

- 109,938 天（1900-01-01–2200-12-31）；
- 每天 12:00 与 23:30 两轮；
- 覆盖 `resolve_time`、`lunar_texts`、`jie_qi_text`、`resolve_chuanren_time`；
- 每 30 天额外跑一轮 `compute_bazi`；
- 优化前实现与表路径的 FNV 哈希一致；
- `ctest` 全量通过。

### 4.4 编译器/CPU

- C++26 目标；`std::span`、`std::ranges`、`std::bit_cast`、`std::numbers`、
  `std::format`、`std::array`；
- Release：O3 + LTO + `-march=x86-64-v3`；
- `-fno-math-errno`（不改变返回值）；
- 未使用 `-ffast-math`；
- `std::simd` 当前 GCC 16 不可用，依赖自动向量化。

## 5. 表生成校验与下一步

已落地：生成器同时输出 FNV-1a 64 位表指纹，`tables.h` 用 `static_assert`
在编译期校验数据，`qimen_unit_tests` 再调用指纹函数复查。数据行数值不变，
仅增加生成/加载校验，防止手改表或生成器与表不同步。

下一步：

- 把“表驱动”从 `tyme` 内部扩展到新的 `libqimen::calendar` 核心：
  serial day、月表、节气表、干支公式，减少 tyme 对象层；
- 表外算法保留为 `astronomical` 后端；
- 评估 PGO/BOLT、`std::simd`（GCC 17 后）和更紧凑的表编码；
- 不为了速度改变节气/农历边界，所有优化以日期对拍为准。
