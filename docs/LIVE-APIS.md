# 实时/按需天文接口

> 本项目只把接口结果当外部验收参考；原始响应不进入 Git。
> “实时”在专业天文里通常是**按请求计算星历**，不是摄像头直播。

## 1. 可用接口

| 接口 | 地址 | 认证 | 用途 | 本机可达性 |
|---|---|---|---|---|
| JPL Horizons | `https://ssd.jpl.nasa.gov/api/horizons.api` | 无 | 太阳系天体位置/观测星历，权威星历 | 当前网络超时 |
| NASA NeoWs | `https://api.nasa.gov/neo/rest/v1/feed` | `api_key`（DEMO_KEY） | 近地天体逐日接近数据 | 可用 |
| NASA/JPL SBDB | `https://ssd-api.jpl.nasa.gov/sbdb.api` | 无 | 小行星/彗星轨道与物理参数 | 可用 |
| NASA/JPL Fireball | `https://ssd-api.jpl.nasa.gov/fireball.api` | 无 | 火流星事件 | 可用 |
| USNO Moon Phases | `https://aa.usno.navy.mil/api/moon/phases/date` | 无 | 月相时刻，1700–2100 | 本机 DNS 不可达 |
| HKO 农历日 API | `https://data.weather.gov.hk/weatherAPI/opendata/lunardate.php?date=YYYY-MM-DD` | 无 | 当日/近期官方农历日 | 可用 |
| IMCCE Miriade | `https://ssp.imcce.fr/webservices/miriade/api/ephemcc.php` | 无 | 太阳系天体位置星历 | 服务可达，参数需按文档 |
| 国家天文科学数据中心 NADC | `https://nadc.china-vo.org/api/docs` | 部分需登录/令牌 | LAMOST/EP/尘埃/事件等数据；**无公开太阳系实时星历 API** | 文档可达 |

相关文档：

- [JPL Horizons API 文档](https://ssd-api.jpl.nasa.gov/doc/horizons.html)
- [USNO Astronomical Applications API](https://aa.usno.navy.mil/data/api)
- [NASA API 门户](https://api.nasa.gov/)
- [JPL SBDB API](https://ssd-api.jpl.nasa.gov/doc/sbdb.html)
- [IMCCE Miriade](https://ssp.imcce.fr/webservices/miriade/)
- [HKO 开放数据](https://www.hko.gov.hk/en/abouthko/opendata_intro.htm)
- [NADC API 文档](https://nadc.china-vo.org/api/docs)

## 2. 本次综合检查

```bash
python3 tools/live_astronomy_check.py
```

2026-12-14 实测：

```text
项目农历：十一月初六
HKO API：十一月初六     一致
NASA NeoWs：9 个近地天体
JPL SBDB：可用
JPL Fireball：可用
JPL Horizons：当前网络超时
USNO Moon Phases：DNS 不可达
```

报告：

```text
data/astronomy/reference/live-report.json
```

原始响应：

```text
data/astronomy/raw/live/
```

两者都不进入 Git。

## 3. 为什么这些接口不能直接当“农历权威”

- **Horizons** 给的是天体位置/观测星历；要得到节气/朔，还需要自己求太阳视黄经根、做 ΔT/UTC+8 转换；
- **USNO** 给月相时刻，不是中国农历，也不含节气；
- **NASA NeoWs** 是近地天体追踪，不参与农历；
- **HKO API** 是民用农历日，适合当天/近期校验，不提供秒级节气；
- **NADC** 公开 API 没有太阳系实时星历；
- **紫金山天文台/GB/T 33661** 是历法规则与官方颁行的最终依据，但没有公开的批量 REST 星历 API。

## 4. 综合核算顺序

1. 紫金山天文台/GB/T 33661：规则与最终官方值；
2. HKO：公开日期级官方表/API；
3. JPL Horizons/DE440s：独立高精度星历复算；
4. USNO：月相独立复核；
5. NASA NeoWs/SBDB/Fireball：近地天体/小行星/火流星实时数据，只作扩展；
6. Zenodo 中国历法数据集：独立第二来源；
7. tyme 实现：只作被验收对象。

## 5. 网络限制

本机当前无法访问 Horizons 和 USNO；脚本会如实记录 `ok: false`，不会用缓存冒充实时结果。
可换网络后重新运行；JPL Horizons 无需 API key。NASA NeoWs 的 `DEMO_KEY` 有严格频率限制，
生产环境应注册自己的 key。
