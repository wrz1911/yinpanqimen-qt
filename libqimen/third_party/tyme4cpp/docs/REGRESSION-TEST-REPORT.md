# tyme 回归测试报告

> 报告日期：2026-12-14
> 被测试对象：本目录 tyme fork（本次验证时基线 `cab70d4`）
> 对照对象：上游 tyme4cpp v1.2.1，commit `a95c11d21c7f82ae1aa5aef2698bad3080757002`
> 原则：新增模块不参与 ABI 对比；只比较共同 API 的返回结果与性能。
> 快照说明：本文是 2026-12-14 在上述基线上的一次验证记录；其后仓库代码与测试项
> 可能有演进，精度/性能数字仍代表该时点；复现方法见第 9 节。

## 1. 结论摘要

| 维度 | 结论 |
|---|---|
| HKO 日期级 | 73,049 天 / 2,474 月首 / 4,800 节气日期，0 差异 |
| 干支日 | Zenodo 55,883 天，0 差异 |
| 节气秒级 | Zenodo/DE421 3,672 条：最大 46 s，>5 s 1,623 条，>60 s 0 |
| Swiss/DE441 1900–2052 | fork 最大 6 s（连续值约 5.91 s）、平均 +0.62 s；上游最大 39 s、平均 −2.78 s |
| Swiss/DE441 1900–2100 | fork 最大 95 s、平均 −10.87 s；上游最大 119 s、平均 −20.69 s |
| 日期/四柱/农历 | 与上游 73,049 天逐项对比，仅 1 个边界“月柱”字段差异 |
| 节气时刻 vs 上游 | 4,824 条中 1,746 条有秒级差异；日期相同；最大 38 s；1900–2027 完全一致 |
| 童限 vs 上游 | 73,049 条中 26,599 条起运时刻不同；1,031 条年/月/日计数不同；来自节气秒级修正 |
| 性能 | 四个共同工作负载约为上游的 75× / 165× / 271× / 219× |
| 本 fork 测试 | ctest 全量通过；ASan/UBSan 全日期与全功能矩阵通过 |
| 上游测试 | 上游自带 CMake 测试 1/1 通过 |

**重要口径**：1900–2052 与 Swiss/DE441 的秒级残差为最大 6 s（整秒统计；旧文档的连续值为
5.91 s，符号按 Swiss−project 记作 −0.62 s；本报告统一用 project−Swiss，故为 +0.62 s）。
1900–2100 的最大 95 s 来自 2053 年后的 ΔT 预测模型差异，不是农历/四柱日期错误。

## 2. 测试环境

```text
CPU       Intel Core Ultra 7 270K Plus（24 核）
OS        Arch Linux / CachyOS
编译器    GCC 16.2.1（性能基准）、Clang 23.1.7（构建复核）
标准      C++26
优化      -O3 -march=x86-64-v3 -DNDEBUG
浮点      不使用 -ffast-math / -ffp-contract=fast
```

基准没有使用 LTO；上游与 fork 使用同一份 probe 源码、同一编译器和同一组编译参数，
分别链接两个独立静态库。上游源码以 `-std=c++26` 编译（上游原生 CMake 声明 17；
单独的上游 CMake 测试仍按其原生配置通过）。

## 3. 算法与实现

### 3.1 节气

定义按 GB/T 33661-2017：

```text
二十四节气 = 太阳地心视黄经达到 15° 整数倍的时刻
```

tyme 的实现链：

```text
SolarTerm(year, index)
  ├─ 粗估回归年附近的节气时刻
  ├─ sa_lon_t：太阳视黄经反解
  │    ├─ e_lon / m_lon：VSOP87 风格截断级数
  │    ├─ nutation_lon2：章动
  │    └─ gxc_sun_lon：光行差
  ├─ dt_calc：ΔT（TT−UT1）历史表/未来外推
  └─ qi_accurate2：迭代到 15° 目标
```

fork 在 1890–2210 使用生成的节气表快路径，表外回退到上述天文算法。
`calendar/tables.h` 的 accurate 行来自修正后的 ΔT 算法；cursory/lunar 行保持
HKO 兼容日期口径。

### 3.2 农历

```text
SolarDay -> LunarDay
  ├─ 朔：月亮−太阳视黄经差 = 0
  ├─ 冬至月与中气：GB/T 33661 闰月规则
  └─ 农历年/月/日与闰月标记
```

日期级回归使用 HKO 1901–2100 日期表；秒级朔/节气使用外部星历 oracle。

### 3.3 四柱、八字与童限

- `SolarTime::get_lunar_hour().get_eight_char()` 提供年/月/日/时四柱；
- `EightChar` 使用节令月界与晚子时规则；
- `ChildLimit::from_solar_time(birth, gender)` 使用节气时刻与性别顺逆；
- 本次上游对比只调用这些共同 API，不调用 fork 新增的 `bazi_shensha`、
  `SolarTermIndex`、`liu_yue/liu_ri/liu_shi` 等新接口。

## 4. 测试矩阵

| 测试 | 样本 | 方法 | 结果 |
|---|---:|---|---|
| HKO 农历日/月首 | 73,049 天 / 2,474 月首 | 逐日解析 HKO 1901–2100 对照表 | 0 差异 |
| HKO 节气日期 | 4,800 条 | 项目节气落日期 vs HKO 表 | 0 差异 |
| Zenodo 节气秒级 | 3,672 条（1900–2052） | 项目精确时刻 vs Zenodo DE421/北京时间 | 最大 46 s；>5 s 1,623；>60 s 0 |
| Zenodo 干支日 | 55,883 天 | 项目干支日 vs 数据集 | 0 差异 |
| Swiss/DE441 1900–2052 | 3,672 个节气 | Swiss 2.10.04 + DE441 直接求根 | fork 最大 6 s；上游最大 39 s |
| Swiss/DE441 1900–2100 | 4,824 个节气 | 同上 | fork 最大 95 s；上游最大 119 s |
| 上游共同 API 日期扫描 | 73,049 天 | fork vs 上游 v1.2.1 | 日期/农历/干支/四柱仅 1 个字段差异 |
| 上游共同 API 节气 | 4,824 条 | 同上 | 1,746 条秒级差异；日期 0 差异 |
| 上游共同 API 童限 | 73,049 条 | 12:30 出生、男命 | 26,599 条起运时刻差异 |
| 性能 | 4 组工作负载 | 同一 probe，median/min/cold | 见第 7 节 |
| fork 全量测试 | 全量 | ctest + ABI 文档门禁 + APP/UI smoke | 全量通过 |
| fork Sanitizer | 全日期 + 全功能矩阵 | ASan/UBSan | 1,761,936 + 1,836,617 检查，0 失败 |

HKO 交叉报告中还有 8 个“接近午夜”的边界案例（Zenodo 与 HKO 日期表对节气时刻的
边界分歧）；项目日期级仍以 HKO 为 0 差异，说明日期口径与秒级模型已明确分层。

## 5. 天文数据来源与比较口径

### 5.1 HKO

- 来源：香港天文台 1901–2100 公历农历对照表；
- 性质：官方**日期级**民用历，不是秒级真值；
- 文件：`data/astronomy/raw/hko/calendar-text/`；
- 校验：`python3 tools/verify_astronomy.py`；
- 结果：73,049 天、2,474 月首、4,800 节气日期全零差异。

### 5.2 Zenodo 中国历法数据集

- 来源：Zenodo 23097011（Kuang Chujia，CC BY 4.0）；
- 底层星历：JPL DE421；节气为北京时间；
- 文件：`data/astronomy/raw/zenodo/`；
- 校验：`python3 tools/verify_astronomy.py`、`tools/cross_validate_astronomy.py`；
- 结果：3,672 节气，最大 46 s，平均 9.18 s（project−Zenodo），超过 5 s 的
  1,623 条，超过 60 s 为 0；55,883 干支日 0 差异。
- 解释：Zenodo/DE421 是独立复算记录，其 ΔT/星历与项目不同；46 s 不应被当成
  项目对“真值”的最终误差，而应作为独立第二来源差异。

### 5.3 Swiss Ephemeris / DE441

- 版本：Swiss Ephemeris 2.10.04，DE441 `.se1`（1800–2399 覆盖）；
- 许可证：AGPL/商业双许可；**不并入、不链接、不提交数据**；
- 本机：`/tmp/swisseph-src`，数据 `data/astronomy/raw/swisseph/ephe/`；
- 方法：独立进程 `swe_solcross_ut`，对每个节气按目标视黄经求根，换算北京时间；
- 范围必须分开报告：

```text
1900–2052（3,672 条）:
  fork   最大 6 s（整秒；连续值 5.91 s），平均 +0.62 s
  upstream 最大 39 s，平均 −2.78 s

1900–2100（4,824 条）:
  fork   最大 95 s，平均 −10.87 s
  upstream 最大 119 s，平均 −20.69 s
```

2053–2100 的差值增长不是算法退化，而是两套 ΔT 未来外推不同；因此不能把
“最大 5.91 s”写成 1900–2100 的结论。完整范围上限约 95 s（fork）/
119 s（upstream）。

## 6. 与上游 tyme v1.2.1 的功能对拍

### 6.1 日期扫描

方法：1901–2100 每日 12:00，调用共同 API：

```text
SolarDay -> LunarDay
  lunar_year / lunar_month / lunar_day / is_leap
  day sixty-cycle
  SolarTerm day
  SolarTime -> LunarHour -> EightChar 年/月/日/时柱
```

结果：

```text
日期数                         73,049
农历年/月/日/闰月/干支日/节气   完全相同
四柱字段                       仅 1 个差异
```

差异位置：

```text
2076-07-06:
  upstream 月柱 = 乙未
  fork     月柱 = 甲午
```

原因不是农历或日期表变化，而是该日小暑时刻位于正午附近：

```text
upstream 小暑 2076-07-06 11:59:53
fork     小暑 2076-07-06 12:00:23
```

测试固定用 12:00，因此 30 秒的时刻修正恰好跨过月柱切换点。它说明
**节气秒级修正会改变边界时刻的月柱**，不是日期级农历错误；也说明做回归
必须同时记录取样时刻和节气瞬时。

### 6.2 节气时刻

```text
节气数              4,824（1900–2100）
完全一致            3,078
秒级差异            1,746
日期不同            0
最大绝对差          38 s
首次差异年份        2028
1900–2027           完全一致
```

差异来自 fork 修正 `DT_AT` 表长度和精确节气算法；上游仍使用旧的未来外推。
因此 fork 的结果更接近 2028 后的独立模型，但日期不变化。

### 6.3 童限

样本：1901–2100 全部日期，12:30 出生，男命，调用
`ChildLimit::from_solar_time`。

```text
出生样本                      73,049
起运时刻不同                  26,599
童限年/月/日计数不同           1,031
起运日期不同                     993
起运时刻差中位数（非零）         120 s
起运时刻差 P95                 4,320 s
起运时刻差最大绝对值            90,000 s（25 h，边界样本）
首次差异                       2028-03-05
```

童限结论：差异是节气秒级修正通过“出生时刻→节令→起运时刻”传播，不是
起运规则改写。日期级童限结果仍可用，但依赖边界节气时刻的样本必须保留
上游/ fork 的版本标记。

### 6.4 上游自身测试

上游 v1.2.1 自带 Catch2 测试，使用其原始 CMake：

```text
ctest -j24 -> tyme_test 1/1 通过
```

这保证对比基线本身可用；它也验证上游的 `SolarTerm`/`LunarDay` 等共同
行为没有因我们的手动构建方式引入额外偏差。

## 7. 性能对照

### 7.1 方法和限制

- probe：`tools/tyme_regression_probe.cpp`；
- 上游和 fork 使用同一份 probe、同一编译器、同一优化参数；
- 不使用 LTO、不用 `-ffast-math`；
- 每个工作负载第一次计时为 cold，之后取 median/min；
- fork 的节气表和线程本地缓存是 fork 的设计，不是新增 ABI；
- 性能结果只对应当前机器，不能当作跨 CPU 常数。

工作负载：

| 名称 | 内容 | 样本数 |
|---|---|---:|
| `lunar_1900_2100` | 每日 `SolarDay -> LunarDay` 及字段摘要 | 73,414 天 |
| `terms_1900_2100` | 24 节气精确 `JulianDay` | 4,824 条 |
| `bazi_1900_2100_6pa` | 每年 6 个日期，12:30，`EightChar` | 1,206 条 |
| `child_limit_1900_2100_6pa` | 同上，`ChildLimit` | 1,206 条 |

### 7.2 结果

本机一次完整采样（单位：µs；median 为去掉冷启动后的样本中位数）：

| 工作负载 | upstream median | fork median | 加速 |
|---|---:|---:|---:|
| lunar_1900_2100 | 3,585,570 | 47,803.8 | 75.0× |
| terms_1900_2100 | 52,937.5 | 321.252 | 164.8× |
| bazi_1900_2100_6pa | 277,296 | 1,022.33 | 271.2× |
| child_limit_1900_2100_6pa | 306,421 | 1,398.25 | 219.1× |

冷启动/最小值示例：

```text
lunar: upstream cold 3,943,040 / fork cold 54,367.8
terms: upstream cold 52,241.2 / fork cold 321.945
bazi:  upstream cold 275,873   / fork cold 1,497.12
child: upstream cold 307,686   / fork cold 1,388.04
```

折算到单次操作约：

```text
lunar: upstream ~48.8 µs/天 -> fork ~0.65 µs/天
terms: upstream ~11.0 µs/节气 -> fork ~0.067 µs/节气
bazi:  upstream ~230 µs -> fork ~0.85 µs
child: upstream ~254 µs -> fork ~1.16 µs
```

说明：

- fork 的最大收益来自 1890–2210 表驱动节气、农历缓存和名称表/数据结构优化；
- 上游没有表驱动快路径，所以节气/农历工作负载差距最大；
- `lunar` 的 fork 最小值/中位数波动比其他工作负载大（缓存清空、分配器和 CPU
  调度影响），因此应看 median 和 cold，不应只看一次 min；
- `terms`、`child` 的 checksum 与上游不同，正是节气秒级差异导致；`lunar` 和
  `bazi` 的 checksum 一致。

## 8. 功能/工程验证

```text
ctest -j24                全量通过
  qimen_abi_docs          自动 ABI 文档门禁
  qimen_abi_docs_selftest ABI 生成器字段解析自测
  qimen_unit_tests        核心单测 + golden hash
  qimen_app_tests         APP 服务状态/持久化
  6 × UI smoke            六盘
  mini/full smoke         迷你/完整窗口
上游 tyme 测试             1/1
ASan/UBSan 全日期          1,761,936 检查，0 失败
ASan/UBSan 全功能矩阵      1,836,617 检查，0 失败
GCC 16 / Clang 23          构建通过
check_core_no_qt           OK
check_pure_cpp             OK
```

新增 API 的边界测试（例如 `bazi_shensha`、流月/流日/流时强类型）不参与本报告的
上游 ABI 对比；它们由 fork 自身单测和 golden 覆盖。

## 9. 如何复现

### 9.1 上游

```bash
git clone https://github.com/6tail/tyme4cpp /tmp/tyme-upstream
cd /tmp/tyme-upstream
git checkout a95c11d21c7f82ae1aa5aef2698bad3080757002
mkdir -p /tmp/tyme-upstream-build
cd /tmp/tyme-upstream-build
g++ -std=c++26 -O3 -march=x86-64-v3 -DNDEBUG \
  -I/tmp/tyme-upstream/tyme -c \
  /tmp/tyme-upstream/tyme/util.cpp /tmp/tyme-upstream/tyme/tyme.cpp
ar rcs libtyme-upstream.a util.o tyme.o
```

上游自带测试：

```bash
cmake -S /tmp/tyme-upstream -B /tmp/tyme-upstream-cmake -G Ninja \
      -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/tyme-upstream-cmake -j24
ctest --test-dir /tmp/tyme-upstream-cmake --output-on-failure
```

### 9.2 fork

```bash
cd /home/wrz/Src/yinpanqimen-qt
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -j24
QIMEN_JOBS=24 ./tools/fast_cycle.sh
```

### 9.3 共同 API probe

```bash
g++ -std=c++26 -O3 -march=x86-64-v3 -DNDEBUG \
  -I/tmp/tyme-upstream tools/tyme_regression_probe.cpp \
  /tmp/tyme-upstream-build/libtyme-upstream.a -o /tmp/tyme-probe-upstream
g++ -std=c++26 -O3 -march=x86-64-v3 -DNDEBUG \
  -Ilibqimen/third_party/tyme4cpp tools/tyme_regression_probe.cpp \
  build/libqimen/libtyme.a -o /tmp/tyme-probe-fork

/tmp/tyme-probe-upstream scan > /tmp/upstream-scan.tsv
/tmp/tyme-probe-fork     scan > /tmp/fork-scan.tsv
/tmp/tyme-probe-upstream terms > /tmp/upstream-terms.tsv
/tmp/tyme-probe-fork     terms > /tmp/fork-terms.tsv
/tmp/tyme-probe-upstream child > /tmp/upstream-child.tsv
/tmp/tyme-probe-fork     child > /tmp/fork-child.tsv
/tmp/tyme-probe-upstream bench 5
/tmp/tyme-probe-fork     bench 5
```

### 9.4 天文对拍

```bash
python3 tools/verify_astronomy.py
python3 tools/cross_validate_astronomy.py
```

Swiss 只作为本机外部进程，数据/库不进入仓库：

```bash
# 本机临时构建（示意；具体路径不属于项目运行时）
/tmp/swiss_solar_cross data/astronomy/raw/swisseph/ephe
```

报告中的 Swiss 数字使用同一套 fork/上游节气输出、逐节气传入
`swe_solcross_ut`，再换算北京时间；1900–2052 与 1900–2100 分开统计。

## 10. 已知限制与后续

1. **HKO 是日期级权威**，不能拿它反推秒级；Zenodo/DE421 与 Swiss/DE441 的
   差异也不能用单一阈值混判；
2. **1900–2052 Swiss 5.91/6 s 与 1900–2100 95 s 是不同范围**，后续文档必须
   同时写出范围；旧文档只写 5.91 s 的说法应引用本报告；
3. **性能倍数不是算法常数**：fork 表路径覆盖 1890–2210，表外会回退；
   测量未使用 LTO，且 fork median 受缓存影响；
4. 本报告不比较 ABI、结构体布局和新增 API；新增接口由自身测试与 golden
   覆盖；
5. 上游 v1.2.1 已停止跟随，未来如更换上游基线必须更新本报告的 commit 与
   所有对比数字。

## 11. 提交与复核

本报告与 `tools/tyme_regression_probe.cpp` 一并提交。复核时先运行：

```bash
python3 tools/verify_astronomy.py
python3 tools/cross_validate_astronomy.py
ctest --test-dir build --output-on-failure -j24
```

再按第 9 节重建上游与 fork probe；不要只引用本报告的表格数字而不重建。

## 12. 报告后的静态/边界审计修复

本报告提交后继续用 clang-tidy、ASan 和边界探针复核，发现并修复：

- `parse_gongli` 超长数字改为 `from_chars`，不再抛 `out_of_range`；
- qimen `compute_xiaoyun` 对空/非法输入改为返回空列表，不让 tyme 异常穿透；
- `compute_dayun_from_chart` 对缺柱/缺大运输入做守卫，避免公共入口越界；
- `tyme::EventManager::update_data` 追加名称，修复 `from_name` 查不到事件的
  上游遗留问题；
- 删除无用的 `chuanren` 局部变量和 `EventManager::REGEX`。

这些修复不改变本报告已记录的正常输入结果；对应回归已加入 `qimen_unit_tests`。
