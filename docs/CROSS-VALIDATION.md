# 多来源并行交叉对拍

> 目标：用多个独立来源同时检查日期/时间，而不是让单一实现自证正确。
> LLM 负责查源、写适配器、归纳冲突；数值真值必须由确定性程序产生。

## 1. 架构

```text
HKO 官方日期表 ─┐
Zenodo/DE421  ──┼─> 并行加载/解析 ─> 对齐键 ─> 冲突分类 ─> 报告
项目/tyme     ──┘                         │
Swiss（可选，外部进程，AGPL）─────────────┘
```

- 每个 oracle 独立解析，互不依赖；
- `ThreadPoolExecutor` 并行加载；
- 对齐键：节气 `(year,index)`、日期 `YYYY-MM-DD`、干支日 `date`；
- 输出：`data/astronomy/reference/cross-report.json`，Git 忽略；
- 报告保留每个来源的许可证/角色，不把“多数投票”伪装成权威。

## 2. 运行

```bash
python3 tools/cross_validate_astronomy.py
```

依赖已有的 HKO/Zenodo 数据；项目导出器会自动编译。原始数据由
`python3 tools/fetch_astronomy_data.py` 拉取。

## 3. 当前结果

```text
节气秒级：3,672 条，最大 46 秒，平均 5.76 秒，超过 60 秒 0
HKO 日期：73,049 天、2,474 月首、4,800 节气日期，全部一致
干支日：55,883 天，全部一致
HKO 午夜边界：8 个节气精确瞬时与官方日期不同日
源冲突：0（边界差异单独分类）
```

## 4. 冲突分类

- `lunar_dates`：项目与 HKO 日序/月首不一致；
- `term_dates`：项目与 HKO 节气日期不一致；
- `solar_term_seconds`：项目与 Zenodo 的秒级差超过阈值；
- `boundary_disagreements`：精确瞬时距午夜 ≤15 分钟、HKO 日期翻转；
- `ganzhi`：项目与 Zenodo 干支日不一致。

边界差异不是“谁算错了”，而是权威日期表与精确瞬时的口径差异。最终裁决仍看
紫金山天文台/GB/T 官方颁行。

## 5. 为什么不直接用 LLM 投票

- LLM 没有独立星历；
- 多个 LLM 读取同一份数据会复制同一错误；
- 真正的独立性来自**不同星历、不同时间尺度、不同颁行表**；
- LLM 的价值是并行查源、写适配、发现矛盾、归纳证据链，不是替代数值计算。

## 6. 扩展

- Swiss Ephemeris：外部 `swetest`/`pyswisseph` 进程，AGPL，不并入；
- JPL Horizons/USNO：网络可达后加入秒级星历 oracle；
- DE440s/DE441：作为根计算，不直接当日期表；
- 紫金山官方逐年资料：最高优先级，取得后加入。
