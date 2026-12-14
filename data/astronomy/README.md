# 天文与历法验收数据

本目录只放**验收参考**，不是 libqimen 运行时的一部分；数据不随源码分发，需自行拉取。

## 目录

```text
data/astronomy/
├── README.md          本说明
├── SOURCES.md         权威来源、许可与用途
├── raw/               原始下载，Git 忽略
└── reference/         处理后的参考表/报告，Git 忽略
```

## 拉取

```bash
python3 tools/fetch_astronomy_data.py
python3 tools/verify_astronomy.py
```

`fetch` 拉取 HKO 1901–2100 农历表、Zenodo 中国历法数据集、NASA/JPL DE440s、
NASA 日月食目录、NADC 时间频率公报和 IERS 闰秒表；`verify` 编译时间导出器并
对拍；`cross_validate_astronomy.py` 并行合并多来源。报告写入
`data/astronomy/reference/`。脚本在 `tools/`。

## 原则

- 数值验收只覆盖可证伪的历法/天文量：节气时刻、农历月首/日序、干支日；
- 奇门、八字、六壬等传统规则没有外部科学真值，经典文献只作规则来源，不作
  数值精度基准；
- 原始数据保留 URL、许可、下载日期和 SHA-256；
- 不在仓库内提交原始数据；换机器自行重新拉取。
