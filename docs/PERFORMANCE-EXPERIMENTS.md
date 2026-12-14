# 性能技术验证记录

> 只记录真实测过的方案；失败/无收益的方案也保留，避免以后重复尝试。

环境：GCC 16.2.1，Intel Core Ultra 7 270K Plus（x86-64-v3 基线，支持
AVX2/FMA/BMI2，无 AVX-512），Release + LTO。

## 1. 已落地

| 方案 | 结果 |
|---|---|
| 九宫 `std::map` → `std::array` | `compute_chart` 31.5→19.1 µs |
| 山向九宫数组化 | `compute_shanxiang` 67.1→33.2 µs |
| 神煞 `std::set` → 向量去重 | `compute_shensha` 50.2→30.2 µs |
| 命理复用 `BaziChart` | `compute_mingli` 465→238 µs |
| `DT_AT` 真实表长（历史修复） | 2050 ΔT 108.8→71.05 秒；后续改用 PCHIP + SHM 2016，见 ALGORITHM-ACCURACY |

## 2. 验证后未采用

### 2.1 编译标志

```text
-mprefer-vector-width=256 -fipa-pta
```

结果：

```text
chart 19.0 µs / shanxiang 33.7 µs / bazi 208.4 µs / mingli 237.9 µs
```

与基线（19.1/33.2/207/238）无可测差异。  
原因：热路径是日期表、字符串、地支索引，不是连续浮点数组。

### 2.2 PGO

使用 `-fprofile-generate` 跑完整基准，再 `-fprofile-use`：

```text
chart 19.5 µs / shanxiang 33.5 µs / bazi 208.7 µs / mingli 239.4 µs
```

无可测收益，反而增加构建剖面文件与可复现性成本，不采用。

### 2.3 自动向量化 / std::simd

- 当前 GCC 16 的 `std::simd` 仍不可用；
- 节气/农历的 `cos/sin` 级数是标量 libm 调用，不能安全改成低精度 SIMD 近似；
- 六盘/神煞是字符串与表索引，自动向量化没有有效循环；
- 不引入近似三角函数，避免破坏确定性。

### 2.4 多线程

用 `std::async` 把 13 个山向副盘并行、把命理的盘/八字并行：

```text
shanxiang：顺序约 160 µs，13 线程约 958 µs
mingli：顺序约 244 µs，双线程约 1695 µs
```

线程创建/调度开销远大于 13–33 µs 的实际计算，**单盘路径不采用 MT**。  
批量导出/验收脚本的并行仍然有价值，但不属于单次排盘 API。

### 2.5 浮点开关

- 不使用 `-ffast-math`；
- 不使用会改变结果的 `-ffp-contract=fast`；
- 保持 `-fno-math-errno` 的确定性范围；
- 历法精度优先于最后的几个百分比。

## 3. 当前基线

```text
compute_chart      约 13.3 µs
create_chart_data  约 8.0 µs
compute_shanxiang  约 26.5 µs
compute_chuanren   约 8.5 µs
compute_shensha    约 20–30 µs（随日期）
compute_bazi       约 33.4 µs
compute_mingli     约 50.8 µs
compute_jinkou     约 42 µs
```

结论：**当前最大收益来自名称表视图化与数据结构/重复计算，而不是 SIMD、PGO 或线程。**
