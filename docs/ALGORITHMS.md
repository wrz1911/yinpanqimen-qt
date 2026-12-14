# 算法与验收范围

> 本文说明项目实际支持的日期/时间与术数算法，以及哪些内容可以数值验收。
> 外部参考数据不随源码分发，需运行 `tools/fetch_astronomy_data.py` 自行拉取。

## 1. 日期/时间核心

- `CivilTime`：本地民用时间，不依赖系统时区；
- `qimen::time::resolve_time`：公历 → 干支四柱、农历、节气、月将；
- `qimen::time::resolve_chuanren_time`：穿壬时间口径，不做晚子时进位；
- `jie_qi_text`：节气区间文本；
- `lunar_texts`：农历简式/全式；
- 晚子时：23:00 起按次日日柱处理（主引擎），穿壬刻意不同；
- 农历范围：界面 1900–2200；快速表 1890–2210；表外回退 tyme 天文算法。

**可数值验收**：节气时刻、节气日期、农历月首/日序、干支日、闰月位置。

## 2. 支持的盘型与算法

| 盘型 | 核心引擎 | 主要输出 |
|---|---|---|
| 时盘 | `compute_chart` | 九宫、八门、九星、八神、值符值使、驿马空亡 |
| 刻盘 | `compute_chart` | 10 分钟刻柱起局、刻家参数 |
| 心盘 | `compute_xinpan_fill` / `compute_chart` | 锚点手动布宫、自动外盘干、飞布顺序 |
| 山向 | `compute_shanxiang` | 24 山、360°、13 副盘 |
| 穿壬 | `compute_chuanren` | 奇门九宫 + 六壬十二位外圈四层 |
| 命理 | `compute_mingli` / `compute_bazi` | 四柱、十神、藏干、大运、流年、流月、流日、流时 |

> 六盘型的人工排盘步骤、算例和 LLM 专用伪代码见 [`QIMEN-MANUAL.md`](QIMEN-MANUAL.md)。
>
> 口径注意：穿壬默认按占时昼夜取贵人（昼阳贵、夜阴贵，用神干起贵人，手动阳/阴贵仅作覆盖）；`NobleInfo.sun` 表示占时昼夜（卯至申为昼），天将顺逆另由贵人临地盘位置决定；不做冬至/夏至模式。心盘自动外盘干取旬首仪宫原始门，不取值符宫。

辅助：

- `compute_jinkou` / `compute_jinkou_dun` / `compute_jinkou_liu_qin` 等金口诀；
- `compute_shensha`、`compute_yun_shensha` 神煞；
- `analysis::build_mingli_view` 命理视图选择；
- `earth_deities`、`human_deities`、`xuan_nv_*` 辅助盘。

## 3. 权威数据与验收分级

| 级别 | 数据 | 用途 |
|---|---|---|
| A 数值 | Zenodo 中国历法数据集（JPL DE421 复算，CC BY 4.0） | 节气秒级时刻、干支日 |
| A 数值 | 香港天文台 1901–2100 公历农历对照表 | 农历日序、月首、节气日期 |
| A 原始 | NASA/JPL DE440s、NASA 日月食目录 | 星历/天象原始参考 |
| A 外部 | Swiss Ephemeris（DE441 压缩） | 独立高精度星历 oracle；AGPL/商业许可，不并入运行时 |
| A 模型 | IAU 2000B 章动（ERFA/SOFA 派生，BSD-3） | 当前运行时章动模型 |
| B 时间 | NADC 时间频率公报、IERS Leap_Second.dat、IERS EOP 20 C04 | UTC/闰秒/UT1 参考 |
| C 规则 | 紫金山天文台历法资料、GB/T 33661-2017 | 农历编算规则来源 |
| D 文献 | 奇门/八字/六壬经典文本 | 规则来源，不作数值真值 |

### 当前验收结果

- HKO 1901–2100：73,049 天、2,474 个月首、4,800 个节气日期，全部一致；
- Zenodo 干支：55,883 天，全部一致；
- 与 Zenodo/DE421 旧记录：3,672 条，最大 46 秒、平均 8.84 秒（project−Zenodo）；
- 2012–2024 ΔT 连续化、远期改用 SHM 2016、章动升级为 IAU 2000B 后，对
  Swiss/DE441 直接计算：1900–2052 与 1900–2100 最大均为 2.51 秒、
  平均 +0.29 秒（project−Swiss）；
- 5 秒独立目标（两个范围）已达成；剩余差异主因是截断太阳几何黄经模型；
  日期级 HKO 仍全零差异。
- IERS EOP 20 C04 核查（1972–2026）：ΔT 模型相对观测 TT−UT1 最大 0.67 秒、
  平均 +0.04 秒；DUT1 范围约 ±0.81 秒，见 [`ALGORITHM-ACCURACY.md`](ALGORITHM-ACCURACY.md)；
- 说明：HKO 日期级是官方民用历；Zenodo 秒级是独立复算，不能把“日期一致”和“秒级一致”混为一个结论；
- 多源一致是证据强度，不是绝对真理；HKO/Zenodo 可能共享 JPL/ΔT/规则假设；
  算法推导、误差分层、权威排序见 [`ALGORITHM-ACCURACY.md`](ALGORITHM-ACCURACY.md)；实时接口见 [`LIVE-APIS.md`](LIVE-APIS.md)；Swiss 星历见 [`SWISS-EPHEMERIS.md`](SWISS-EPHEMERIS.md)；并行交叉对拍见 [`CROSS-VALIDATION.md`](CROSS-VALIDATION.md)。

## 4. 边界

- **不包含**原始星历、HKO 表、Zenodo 数据或经典文献；由 `tools/fetch_astronomy_data.py` 拉取；
- `data/astronomy/raw/`、`reference/` 不进入 Git；
- 奇门/八字/六壬没有外部科学真值，不能伪造“精度通过”；
- 历法验收只证明日期/时间口径，不证明术数判断的有效性。
