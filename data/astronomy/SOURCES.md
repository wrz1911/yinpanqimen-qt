# 权威数据源

> 仅用于验收/复核，不随 libqimen 源码分发；引用不改变各数据源许可。

| 数据 | 来源 | 许可/性质 | 用途 |
|---|---|---|---|
| JPL DE440s 星历 | NASA/JPL；jsDelivr npm 镜像 | 美国联邦政府作品，公有领域 | 星历原始参考 |
| 公历农历对照 1901–2100 | 香港天文台 HKO | 政府公开数据 | 农历月首、日序、节气日期 |
| 中国历法公共数据集 v1.0.1 | Zenodo 23097011（Kuang Chujia） | CC BY 4.0；上游 JPL DE421 公有领域 | 节气秒级时刻、干支纪日 |
| 日月食目录 | NASA GSFC Eclipse Web Site | 公有领域 | 未来历法/天象扩展参考 |
| 时间频率公报 | 国家天文科学数据中心 NADC | 公开数据 | 闰秒/UTC 参考 |
| IERS Leap_Second.dat | IERS | 公开数据 | 闰秒参考 |
| Swiss Ephemeris（可选） | Astrodienst | AGPL/商业，双许可 | 外部高精度星历 oracle，不随项目分发；见 docs/SWISS-EPHEMERIS.md |
| `term_calibration.h` | 由 Zenodo 23097011 参考表生成 | CC BY 4.0 派生 | 逐年秒校准，只修正精确节气瞬时 |
| GB/T 33661-2017《农历的编算和颁行》 | 国家标准全文公开/全国标准信息平台 | 推荐性国家标准 | 农历编算规则 |
| 传统术数经典 | 维基文库公版四库本 | 公版文本 | 奇门/八字/六壬规则来源，不作数值真值 |

## 数据边界

- HKO 表是**日期级**官方民用历，节气时刻可能因接近午夜有一日差异；
- Zenodo 是独立复算的第二来源，文中与紫金山天文台官方值最大偏差 30 秒；
- 因此数值验收要区分“日期一致”和“秒级时刻容差”，不能用单一阈值混判；
- 奇门/八字/六壬的经典文本不是数值真值，只能校验规则来源与输出结构。


## 传统规则文献（外部引用，不随项目分发）

以下只作为规则来源链接，项目不包含正文，也不把术数判断当作数值验收：

- 《煙波釣叟歌句解》：[维基文库](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC703%E5%8D%B7)
- 《三命通會》：[维基文库](https://zh.wikisource.org/zh-hans/%E4%B8%89%E5%91%BD%E9%80%9A%E6%9C%83_(%E5%9B%9B%E5%BA%AB%E5%85%A8%E6%9B%B8%E6%9C%AC)/%E5%85%A8%E8%A6%BD)
- 《六壬大全》：[维基文库](https://zh.wikisource.org/zh-hans/%E5%85%AD%E5%A3%AC%E5%A4%A7%E5%85%A8_(%E5%9B%9B%E5%BA%AB%E5%85%A8%E6%9B%B8%E6%9C%AC)/%E5%85%A8%E8%A6%BD)
- 《欽定協紀辨方書》：[维基文库](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8D%94%E7%B4%80%E8%BE%A8%E6%96%B9%E6%9B%B8_(%E5%9B%9B%E5%BA%AB%E5%85%A8%E6%9B%B8%E6%9C%AC)/%E5%85%A8%E8%A6%BD1)
- GB/T 33661-2017：[全国标准信息公共服务平台](https://std.samr.gov.cn/gb/search/gbDetailed?id=n4aXcLrEnvA%3D&mode=p)

> 上述链接可能随站点变化；只作为引用来源。项目源码不包含这些正文或数据。
