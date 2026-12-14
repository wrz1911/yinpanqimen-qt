# qimen 公共 ABI 表面（自动生成）

> 由 `tools/check_abi_docs.py` 从公共头生成；不要手改。
> 唯一真源是 `libqimen/include/qimen/**` 的声明与注释。
> `ctest` 中的 `qimen_abi_docs` 会拒绝代码、注释或文档漂移。

## 枚举

### `DetailBlockKind`

来源：`libqimen/include/qimen/content/detail_formatter.h`

| 枚举值 | 数值 | 注释 |
|---|---:|---|
| `Paragraph` | `0` | 普通段落 |
| `Numbered` | `1` | 编号段落 |
| `Gap` | `2` | 空行/间隔 |

### `PillarSlot`

来源：`libqimen/include/qimen/engine/mingli.h`

| 枚举值 | 数值 | 注释 |
|---|---:|---|
| `Year` | `0` | 年柱 |
| `Month` | `1` | 月柱 |
| `Day` | `2` | 日柱 |
| `Hour` | `3` | 时柱 |

### `PanType`

来源：`libqimen/include/qimen/types.h`

| 枚举值 | 数值 | 注释 |
|---|---:|---|
| `Shi` | `1` | 时盘 |
| `Ke` | `2` | 刻盘 |
| `Xin` | `3` | 心盘 |
| `ShanXiang` | `4` | 山向 |
| `ChuanRen` | `5` | 穿壬 |
| `MingLi` | `6` | 命理 |

### `WuXing`

来源：`libqimen/include/qimen/types.h`

| 枚举值 | 数值 | 注释 |
|---|---:|---|
| `None` | `0` | 无 |
| `Water` | `1` | 水 |
| `Wood` | `2` | 木 |
| `Fire` | `3` | 火 |
| `Earth` | `4` | 土 |
| `Metal` | `5` | 金 |

### `SiHai`

来源：`libqimen/include/qimen/types.h`

| 枚举值 | 数值 | 注释 |
|---|---:|---|
| `None` | `0` | 无 |
| `Xing` | `1` | 击刑 |
| `Mu` | `2` | 入墓 |
| `XingMu` | `3` | 刑 + 墓 |
| `Po` | `4` | 门迫 |
| `Kong` | `5` | 空亡 |
| `Ma` | `6` | 驿马 |

### `PalaceNumber`

来源：`libqimen/include/qimen/types.h`

| 枚举值 | 数值 | 注释 |
|---|---:|---|
| `One` | `1` | 一宫 |
| `Two` | `2` | 二宫 |
| `Three` | `3` | 三宫 |
| `Four` | `4` | 四宫 |
| `Five` | `5` | 五宫 |
| `Six` | `6` | 六宫 |
| `Seven` | `7` | 七宫 |
| `Eight` | `8` | 八宫 |
| `Nine` | `9` | 九宫 |

### `SolarTermIndex`

来源：`libqimen/include/qimen/types.h`

| 枚举值 | 数值 | 注释 |
|---|---:|---|
| `WinterSolstice` | `0` | 冬至 |
| `MinorCold` | `1` | 小寒 |
| `MajorCold` | `2` | 大寒 |
| `StartOfSpring` | `3` | 立春 |
| `RainWater` | `4` | 雨水 |
| `AwakeningOfInsects` | `5` | 惊蛰 |
| `SpringEquinox` | `6` | 春分 |
| `ClearAndBright` | `7` | 清明 |
| `GrainRain` | `8` | 谷雨 |
| `StartOfSummer` | `9` | 立夏 |
| `GrainFull` | `10` | 小满 |
| `GrainInEar` | `11` | 芒种 |
| `SummerSolstice` | `12` | 夏至 |
| `MinorHeat` | `13` | 小暑 |
| `MajorHeat` | `14` | 大暑 |
| `StartOfAutumn` | `15` | 立秋 |
| `EndOfHeat` | `16` | 处暑 |
| `WhiteDew` | `17` | 白露 |
| `AutumnEquinox` | `18` | 秋分 |
| `ColdDew` | `19` | 寒露 |
| `FrostDescent` | `20` | 霜降 |
| `StartOfWinter` | `21` | 立冬 |
| `MinorSnow` | `22` | 小雪 |
| `MajorSnow` | `23` | 大雪 |

## 结构

字段顺序即声明顺序；类型串完全保留源码写法。

### `MingLiDayunYear`

来源：`libqimen/include/qimen/analysis/mingli_view.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `year` | `int` | `0` | 年 |
| `age` | `int` | `0` | 年龄 |
| `gan_zhi` | `std::string` | — | 干支 |
| `shen_sha` | `std::vector<std::pair<std::string, std::string>>` | — | 神煞 |

### `MingLiDayunView`

来源：`libqimen/include/qimen/analysis/mingli_view.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `visual_yun` | `int` | `0` | 0 = 小运；1..9 = 大运序号 |
| `small_years` | `int` | `0` | 小运起始年龄 |
| `first_dayun_year` | `int` | `0` | 首个大运起始年 |
| `selected_year` | `int` | `0` | 当前选中流年 |
| `dayuns` | `std::vector<DaYunItem>` | — | 大运列表 |
| `years` | `std::vector<MingLiDayunYear>` | — | 流年列表 |

### `MingLiMonthView`

来源：`libqimen/include/qimen/analysis/mingli_view.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `show_year` | `int` | `0` | 显示年份 |
| `start_index` | `int` | `0` | 起始索引 |
| `selected_month` | `int` | `0` | 当前选中流月 |
| `months` | `std::vector<LiuYueItem>` | — | 流月列表 |

### `MingLiDayView`

来源：`libqimen/include/qimen/analysis/mingli_view.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `selected_day` | `int` | `0` | 当前选中流日 |
| `days` | `std::vector<LiuRiItem>` | — | 流日列表 |

### `MingLiHourView`

来源：`libqimen/include/qimen/analysis/mingli_view.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `hours` | `std::vector<LiuShiItem>` | — | 流时列表 |

### `MingLiViewData`

来源：`libqimen/include/qimen/analysis/mingli_view.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `dayun` | `MingLiDayunView` | — | 大运视图 |
| `month` | `std::optional<MingLiMonthView>` | — | 月 |
| `day` | `std::optional<MingLiDayView>` | — | 日 |
| `hour` | `std::optional<MingLiHourView>` | — | 时 |
| `qi_yun_note` | `std::string` | — | 起运说明 |

### `Seat`

来源：`libqimen/include/qimen/constants/tianmendihu.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `moon_general` | `std::string` | — | 月将全名，如「神后子」 |
| `duty` | `std::string` | — | 建除，如「建」 |

### `GongFull`

来源：`libqimen/include/qimen/content/data.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `name` | `std::string` | — | 名称 |
| `wx` | `std::string` | — | 五行 |
| `text` | `std::string` | — | 文本 |

### `TermTip`

来源：`libqimen/include/qimen/content/data.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `c` | `std::string` | — | 概念 |
| `q` | `std::string` | — | 来源/规则 |
| `jx` | `std::string` | — | 吉凶 |
| `g` | `std::string` | — | 古籍原文 |

### `DetailSpan`

来源：`libqimen/include/qimen/content/detail_formatter.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `text` | `std::string` | — | 文本 |
| `bold` | `bool` | `false` | 是否加粗 |

### `DetailBlock`

来源：`libqimen/include/qimen/content/detail_formatter.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `kind` | `DetailBlockKind` | `DetailBlockKind::Paragraph` | 内容类型 |
| `spans` | `std::vector<DetailSpan>` | — | Paragraph |
| `indent` | `bool` | `true` | Paragraph |
| `number` | `std::string` | — | Numbered |
| `title` | `std::string` | — | Numbered |
| `description` | `std::string` | — | Numbered |
| `height` | `double` | `6.0` | Gap |

### `BaZiRequest`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `year` | `int` | `2000` | 年 |
| `month` | `int` | `1` | 月 |
| `day` | `int` | `1` | 日 |
| `hour` | `int` | `0` | 时 |
| `minute` | `int` | `0` | 分 |
| `gender` | `std::string` | `"男"` | 性别 |
| `name` | `std::string` | — | 名称 |
| `now_year` | `int` | `2026` | 当前年份 |

### `BaziHideStem`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gan` | `std::string` | — | 天干 |
| `shen` | `std::string` | — | 八神 |

### `BaziPillar`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gz` | `std::string` | — | 干支 |
| `gan` | `std::string` | — | 天干 |
| `zhi` | `std::string` | — | 地支 |
| `shi_shen` | `std::string` | — | 十神 |
| `cang` | `std::vector<BaziHideStem>` | — | 藏干 |
| `na_yin` | `std::string` | — | 纳音 |
| `di_shi` | `std::string` | — | 地势 |
| `zi_zuo` | `std::string` | — | 自坐 |
| `kong` | `std::string` | — | 是否空亡 |
| `sha` | `std::vector<std::string>` | — | 神煞 |

### `BaziJiaoYun`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `y` | `int` | `0` | 年数 |
| `m` | `int` | `0` | 月数 |
| `d` | `int` | `0` | 日数 |
| `year` | `int` | `0` | 年 |
| `gan` | `std::string` | — | 天干 |
| `month` | `int` | `0` | 月 |
| `day` | `int` | `0` | 日 |

### `BaziDaYunStep`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gz` | `std::string` | — | 干支 |
| `gan` | `std::string` | — | 天干 |
| `zhi` | `std::string` | — | 地支 |
| `year` | `int` | `0` | 年 |
| `si_shen` | `std::string` | — | 十神 |
| `liu_nian` | `std::vector<std::string>` | — | 流年列表 |

### `BaziLiuNian`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `year` | `int` | `0` | 年 |
| `gz` | `std::string` | — | 干支 |
| `age` | `int` | `0` | 年龄 |
| `gan` | `std::string` | — | 天干 |
| `zhi` | `std::string` | — | 地支 |
| `si_shen` | `std::string` | — | 十神 |

### `BaziChart`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `name` | `std::string` | — | 名称 |
| `gender` | `std::string` | — | 性别 |
| `zodiac` | `std::string` | — | 生肖 |
| `sy` | `int` | `0` | 公历出生年 |
| `sm` | `int` | `1` | 公历出生月 |
| `sd` | `int` | `1` | 公历出生日 |
| `sh` | `int` | `0` | 公历出生时 |
| `smin` | `int` | `0` | 公历出生分 |
| `date_text` | `std::string` | — | 日期文本 |
| `jie_qi` | `std::string` | — | 节气 |
| `pillars` | `std::vector<BaziPillar>` | — | 四柱/刻柱文本 |
| `zao` | `std::string` | — | 造 |
| `tai_yuan` | `std::string` | — | 胎元 |
| `tai_yuan_na_yin` | `std::string` | — | 胎元纳音 |
| `ming_gong` | `std::string` | — | 命宫 |
| `ming_gong_na_yin` | `std::string` | — | 命宫纳音 |
| `shen_gong` | `std::string` | — | 身宫 |
| `shen_gong_na_yin` | `std::string` | — | 身宫纳音 |
| `wang_xiang` | `std::string` | — | 旺相休囚死 |
| `si_ling` | `std::string` | — | 人元司令 |
| `birth_gz_year` | `int` | `0` | 出生干支年 |
| `jiao_yun` | `BaziJiaoYun` | — | 交运信息 |
| `da_yun` | `std::vector<BaziDaYunStep>` | — | 大运列表 |
| `cur_yun` | `int` | `0` | 当前大运 |
| `cur_fortune` | `std::vector<BaziLiuNian>` | — | 当前流年 |
| `shun` | `std::string` | — | 顺逆 |
| `qi_yun_year` | `int` | `0` | 起运年 |

### `BaZiDaYunPillar`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gz` | `std::string` | — | 干支 |
| `g` | `std::string` | — | 天干 |
| `z` | `std::string` | — | 地支 |
| `g_idx` | `int` | `0` | 天干索引 |
| `z_idx` | `int` | `0` | 地支索引 |

### `BaZiDaYunEntry`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gz` | `std::string` | — | 干支 |
| `g` | `std::string` | — | 天干 |
| `z` | `std::string` | — | 地支 |
| `age` | `int` | `0` | 年龄 |
| `year` | `int` | `0` | 年 |

### `BaZiLiuNianEntry`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `year` | `int` | `0` | 年 |
| `gz` | `std::string` | — | 干支 |
| `g` | `std::string` | — | 天干 |
| `z` | `std::string` | — | 地支 |

### `BaZiDaYunResult`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `bz` | `std::vector<BaZiDaYunPillar>` | — | 大运结果 |
| `shun` | `std::string` | — | 顺逆 |
| `nayin` | `std::vector<std::string>` | — | 纳音 |
| `cang_gan` | `std::vector<std::string>` | — | 藏干 |
| `shi_shen` | `std::vector<std::string>` | — | 十神 |
| `cg_ss` | `std::vector<std::string>` | — | 藏干十神 |
| `di_shi` | `std::vector<std::string>` | — | 地势 |
| `zi_zuo` | `std::vector<std::string>` | — | 自坐 |
| `xun_kong` | `std::vector<std::string>` | — | 旬空 |
| `qi_yun_sui` | `int` | `0` | 起运岁数 |
| `qi_yun_month` | `int` | `0` | 起运月数 |
| `qi_yun_day` | `int` | `0` | 起运日数 |
| `qi_yun_year` | `int` | `0` | 起运年 |
| `dayun` | `std::vector<BaZiDaYunEntry>` | — | 大运视图 |
| `dayun_ss` | `std::vector<std::string>` | — | 大运十神 |
| `liu_nian` | `std::vector<BaZiLiuNianEntry>` | — | 流年列表 |
| `cur_dy` | `int` | `0` | 当前大运索引 |
| `cur_year` | `int` | `0` | 当前年份 |
| `qi_yun_desc` | `std::string` | — | 起运描述 |

### `LiuYueItem`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gan` | `std::string` | — | 天干 |
| `zhi` | `std::string` | — | 地支 |
| `gz` | `std::string` | — | 干支 |
| `jie` | `std::string` | — | 节气名 |
| `jie_y` | `int` | `0` | 节令年 |
| `jie_m` | `int` | `0` | 节令月 |
| `jie_d` | `int` | `0` | 节令日 |
| `solar_y` | `int` | `0` | 公历年 |
| `solar_m` | `int` | `0` | 公历月 |

### `LiuRiItem`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gan` | `std::string` | — | 天干 |
| `zhi` | `std::string` | — | 地支 |
| `gz` | `std::string` | — | 干支 |
| `y` | `int` | `0` | 公历年 |
| `m` | `int` | `0` | 公历月 |
| `d` | `int` | `0` | 公历日 |

### `LiuShiItem`

来源：`libqimen/include/qimen/engine/bazi.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gan` | `std::string` | — | 天干 |
| `zhi` | `std::string` | — | 地支 |
| `gz` | `std::string` | — | 干支 |
| `hour` | `int` | `0` | 时 |

### `ChartDataOptions`

来源：`libqimen/include/qimen/engine/chart_data_factory.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `time` | `CivilTime` | — | 民用时间 |
| `pan_type` | `PanType` | `PanType::Shi` | 盘型 |
| `custom_ju` | `int` | `0` | 自选局 |
| `custom_ju_yinyang` | `std::optional<std::string>` | — | 自选局阴阳 |
| `gender` | `std::string` | `"乾造"` | 性别 |
| `name` | `std::optional<std::string>` | — | 名称 |
| `degree` | `int` | `0` | 向角度 |
| `shanxiang_variant` | `int` | `6` | 山向副盘索引 |
| `shanxiang_year` | `int` | `0` | 山向年份 |
| `yong_shen` | `std::optional<std::string>` | — | 用神 |
| `gui_ren` | `std::string` | `"自动"` | 贵人：自动（按昼夜）/ 阳贵 / 阴贵 |
| `shi_ke` | `std::string` | `"时家"` | 时/刻家 |
| `zi_ju` | `std::string` | `"自动"` | 自选局 |
| `jinkou_jiang_mode` | `int` | `1` | 1=交节，0=中气 |
| `nian_ming` | `std::optional<std::string>` | — | 年命 |
| `mingli_time` | `std::optional<CivilTime>` | — | 命理出生时间；未设置时退回 time（兼容旧调用）。 |
| `now_year` | `int` | `2026` | 当前年份（命理 CurYun 等使用；由应用层传入，测试可固定）。 |

### `ChuanRenRequest`

来源：`libqimen/include/qimen/engine/chuanren.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `year` | `int` | `2000` | 年 |
| `month` | `int` | `1` | 月 |
| `day` | `int` | `1` | 日 |
| `hour` | `int` | `0` | 时 |
| `minute` | `int` | `0` | 分 |
| `shi_ke` | `std::string` | `"时家"` | 时家 / 刻家 |
| `zi_ju` | `std::string` | `"自动"` | 自动 / 阴3 / 阳5… |
| `yong_shen` | `std::optional<std::string>` | — | 用神：空 / 单天干 / 单地支 / 干支组合 |
| `gui_ren` | `std::string` | `"自动"` | 自动（按昼夜）/ 阳贵 / 阴贵；后两者为手动覆盖 |
| `nian_ming` | `std::optional<std::string>` | — | 年命 |

### `MoonGeneralInfo`

来源：`libqimen/include/qimen/engine/chuanren.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `idx` | `int` | `0` | 索引 |
| `name` | `std::string` | — | 名称 |
| `zhi` | `std::string` | — | 地支 |

### `NobleInfo`

来源：`libqimen/include/qimen/engine/chuanren.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `zhi` | `std::string` | — | 地支 |
| `pos` | `int` | `0` | 贵人所在的 1–12 地支位置 |
| `sun` | `bool` | `false` | 是否昼贵（由占时决定，不是天将顺逆） |

### `ChuanRenCustomJu`

来源：`libqimen/include/qimen/engine/chuanren.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `yin_yang` | `std::string` | — | 阴阳遁 |
| `number` | `int` | `0` | 局数 |

### `ShiYunMing`

来源：`libqimen/include/qimen/engine/chuanren.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `shi` | `std::string` | — | 时 |
| `yun` | `std::string` | — | 运 |
| `ming` | `std::string` | — | 命 |

### `ChuanRenResult`

来源：`libqimen/include/qimen/engine/chuanren.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gongli` | `std::string` | — | 公历文本 |
| `nongli` | `std::string` | — | 农历文本（历史字段：十二月月名可能为空；准确文本用 time::lunar_texts） |
| `sizhu` | `std::string` | — | 四柱 |
| `jieqi` | `std::string` | — | 节气区间 |
| `ju_label` | `std::string` | — | 局名 |
| `zhi_fu` | `std::string` | — | 值符 |
| `zhi_shi` | `std::string` | — | 值使 |
| `xun_shou` | `std::string` | — | 旬首 |
| `kong_wang` | `std::string` | — | 空亡 |
| `ma_xing` | `std::string` | — | 驿马 |
| `ri_gz` | `std::string` | — | 日干支 |
| `yue_jiang` | `MoonGeneralInfo` | — | 月将 |
| `tian_pan` | `std::array<std::optional<std::string>, 13>` | — | 下标 1–12 |
| `tian_gans` | `std::array<std::optional<std::string>, 13>` | — | 下标 1–12 |
| `gui_ren` | `NobleInfo` | — | 贵人 |
| `tian_jiangs` | `std::array<std::optional<std::string>, 13>` | — | 十二天将 |
| `duty_by_branch` | `std::array<std::string, 12>` | `{}` | 建除十二神，按地支索引 0–11；与 tian_pan 的地支对应。 |
| `shi_zhi` | `int` | `0` | 时支索引 |
| `shi_zhi_name` | `std::string` | — | 时支名 |
| `shi_ke` | `std::string` | — | 时/刻家 |
| `ke_gz_str` | `std::string` | — | 刻干支 |
| `tgsz` | `std::array<std::string, 5>` | — | 下标 1–4 |
| `dzsz` | `std::array<std::string, 5>` | — | 地支十神 |
| `is_fu_yin` | `bool` | `false` | 是否伏吟 |
| `shi_yun_ming` | `ShiYunMing` | — | 时运命 |
| `custom_ju` | `std::optional<ChuanRenCustomJu>` | — | 自选局 |

### `JinKouParams`

来源：`libqimen/include/qimen/engine/jinkou.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `day_time` | `std::optional<bool>` | — | 昼夜 |
| `gui_ren` | `int` | `1` | 贵人 |
| `yue_jiang_zhi` | `std::optional<int>` | — | 月将地支 |
| `yue_jiang_mode` | `int` | `1` | 月将取法（1=交节，0=中气） |

### `JinKouCourse`

来源：`libqimen/include/qimen/engine/jinkou.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `di_fen_index` | `int` | `0` | 地分索引 |
| `di_fen_zhi` | `std::string` | — | 地分地支 |
| `di_fen_gan` | `std::string` | — | 地分天干 |
| `jiang_zhi_index` | `int` | `0` | 将神地支索引 |
| `ren_yuan` | `std::string` | — | 人元 |
| `ren_wu_xing` | `std::string` | — | 人元五行 |
| `ren_wang_shuai` | `std::string` | — | 人元旺衰（按当前课四位五行统一判定） |
| `gui_shen` | `std::string` | — | 贵神 |
| `gui_gan_zhi` | `std::string` | — | 贵神干支 |
| `gui_cheng_zhi` | `std::string` | — | 贵神乘支 |
| `gui_wu_xing` | `std::string` | — | 贵神五行 |
| `gui_wang_shuai` | `std::string` | — | 贵神旺衰（按当前课四位五行统一判定） |
| `jiang_shen` | `std::string` | — | 将神 |
| `jiang_gan_zhi` | `std::string` | — | 将神干支 |
| `jiang_wu_xing` | `std::string` | — | 将神五行 |
| `jiang_wang_shuai` | `std::string` | — | 将神旺衰（按当前课四位五行统一判定） |
| `di_fen_wang_shuai` | `std::string` | — | 地分旺衰（按当前课四位五行统一判定） |
| `yong_wei` | `int` | `0` | 用位 |

### `JinKouPan`

来源：`libqimen/include/qimen/engine/jinkou.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `si_zhu` | `std::array<std::string, 4>` | — | 四柱 |
| `kong4` | `std::array<std::string, 4>` | — | 四空 |
| `yue_jiang` | `std::string` | — | 月将 |
| `yue_jiang_name` | `std::string` | — | 月将名 |
| `day_night` | `std::string` | — | 昼夜 |
| `gui_ren_zhi` | `std::string` | — | 贵人地支 |
| `gui_ren_dir` | `std::string` | — | 贵人方向 |
| `houses` | `std::array<JinKouCourse, 12>` | — | 十二课 |
| `current_index` | `int` | `0` | 当前课索引 |
| `wang_wu_xing` | `std::string` | — | 旺五行（按当前课四位） |
| `wu_dong` | `std::vector<std::string>` | — | 五动 |
| `san_dong` | `std::vector<std::string>` | — | 三动 |
| `shen_sha` | `JinKouShenShaResult` | — | 神煞 |

### `JinKouDunItem`

来源：`libqimen/include/qimen/engine/jinkou.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `label` | `std::string` | — | 标签 |
| `note` | `std::string` | — | 说明 |
| `from_gan` | `std::string` | — | 起始天干 |
| `target_gan` | `std::string` | — | 目标天干 |
| `branch_index` | `int` | `-1` | 地支索引 |
| `all_branches` | `std::vector<int>` | — | 全部地支 |

### `JinKouDunResult`

来源：`libqimen/include/qimen/engine/jinkou.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `use_wei_name` | `std::string` | — | 用位名 |
| `use_gan` | `std::string` | — | 用干 |
| `use_branch` | `std::string` | — | 用支 |
| `old_ren_yuan` | `std::string` | — | 旧人元 |
| `new_ren_yuan` | `std::string` | — | 新人元 |
| `items` | `std::vector<JinKouDunItem>` | — | 条目 |

### `JinKouLiuQinItem`

来源：`libqimen/include/qimen/engine/jinkou.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `name` | `std::string` | — | 名称 |
| `di_fen_zhi` | `std::string` | — | 地分地支 |
| `di_fen_index` | `int` | `-1` | 地分索引 |
| `target_wu_xing` | `std::string` | — | 目标五行 |
| `my_zhi` | `std::string` | — | 本地支 |

### `JinKouYinKeResult`

来源：`libqimen/include/qimen/engine/jinkou.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `yong_wei_name` | `std::string` | — | 用位名 |
| `yong_zhi` | `std::string` | — | 用支 |
| `new_difen_index` | `int` | `-1` | 新地分索引 |
| `new_course_text` | `std::string` | — | 新课体文本 |

### `JinKouXianQiResult`

来源：`libqimen/include/qimen/engine/jinkou.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `number` | `int` | `0` | 局数 |
| `formula` | `std::string` | — | 公式 |
| `derived_text` | `std::string` | — | 推演文本 |
| `derived_zhi` | `std::string` | — | 推演地支 |
| `derived_shen` | `std::string` | — | 推演神 |
| `difen_index` | `int` | `-1` | 地分索引 |
| `difen_zhi` | `std::string` | — | 地分 |

### `JinKouShenShaResult`

来源：`libqimen/include/qimen/engine/jinkou_shensha.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `shen10` | `std::array<std::string, 10>` | — | 十天干神煞 |
| `shen12` | `std::array<std::string, 12>` | — | 十二地支神煞 |
| `shen_shi4` | `std::array<std::string, 5>` | — | 四位神煞 |
| `si_sh` | `std::string` | — | 四大空亡 |

### `MingLiRequest`

来源：`libqimen/include/qimen/engine/mingli.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `year` | `int` | `2000` | 年 |
| `month` | `int` | `1` | 月 |
| `day` | `int` | `1` | 日 |
| `hour` | `int` | `0` | 时 |
| `minute` | `int` | `0` | 分 |
| `gender` | `std::string` | `"男"` | 性别 |
| `name` | `std::string` | `"未知"` | 名称 |
| `now_year` | `int` | `2026` | 当前年份 |

### `MingLiResult`

来源：`libqimen/include/qimen/engine/mingli.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `qr` | `std::optional<ChartResult>` | — | 奇门九宫结果 |
| `bz` | `std::optional<BaZiDaYunResult>` | — | 大运结果 |
| `bz_full` | `std::optional<BaziChart>` | — | 八字完整结果 |
| `si_zhu` | `std::array<std::string, 4>` | `{}` | 四柱，顺序固定：[0]=年、[1]=月、[2]=日、[3]=时。 |
| `gender` | `std::string` | — | 性别 |
| `sheng_xiao` | `std::string` | — | 生肖 |
| `name` | `std::string` | — | 名称 |
| `kong` | `std::array<std::string, 4>` | `{}` | 四柱旬空，顺序与 si_zhu 一致。 |
| `yue_jiang` | `std::string` | — | 月将 |
| `ju_label` | `std::string` | — | 局名 |
| `ring_kind` | `std::string` | `"none"` | 外环类型 |
| `yun_idx` | `int` | `0` | 当前大运索引 |

### `ShanXiangPalace`

来源：`libqimen/include/qimen/engine/shanxiang.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `shen` | `std::string` | — | 八神 |
| `tian` | `std::string` | — | 天盘干 |
| `di` | `std::string` | — | 地盘干 |
| `xing` | `std::string` | — | 九星 |
| `men` | `std::string` | — | 八门 |
| `an_gan` | `std::string` | — | 暗干 |
| `is_men_po` | `bool` | `false` | 引擎恒为 false；界面门迫另算 |

### `ShanXiangExpect`

来源：`libqimen/include/qimen/engine/shanxiang.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `shen` | `std::string` | — | 八神 |
| `tian` | `std::string` | — | 天盘干 |
| `di` | `std::string` | — | 地盘干 |
| `xing` | `std::string` | — | 九星 |
| `men` | `std::string` | — | 八门 |

### `ShanXiangItem`

来源：`libqimen/include/qimen/engine/shanxiang.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `deg` | `int` | `0` | 副盘实际角度（0–359） |
| `deg_start` | `int` | `0` | 起始角度 |
| `deg_end` | `int` | `0` | 结束角度 |
| `sx_name` | `std::string` | — | 山向名称 |
| `sx_year_gan` | `std::string` | — | 山向年干 |
| `sx_year_zhi` | `std::string` | — | 山向年支 |
| `sx_shi_zhu` | `std::string` | — | 山向时柱 |
| `sx_shi_zhu_parts` | `std::vector<std::string>` | — | 山向时柱分段 |
| `ju_label` | `std::string` | — | 局名 |
| `xun_shou_gz` | `std::string` | — | 旬首干支 |
| `kong_wang_str` | `std::string` | — | 空亡文本 |
| `ma_str` | `std::string` | — | 驿马文本 |
| `ma_gong` | `int` | `0` | 驿马宫 |
| `ma_pos_id` | `std::string` | — | 驿马标记 |
| `zhi_fu` | `std::string` | — | 值符 |
| `zhi_shi` | `std::string` | — | 值使 |
| `sx_hq` | `std::string` | — | 山向黄泉 |
| `palaces` | `std::array<ShanXiangPalace, 10>` | `{}` | 九宫内容，下标 1–9；0 未用。 |
| `kong_palaces` | `std::array<bool, 10>` | `{}` | 宫号 1–9 的空亡标记；0 未用。 |
| `expectations` | `std::array<ShanXiangExpect, 10>` | `{}` | 九宫渲染辅助值，下标 1–9；0 未用。 |

### `XinPanCell`

来源：`libqimen/include/qimen/engine/xinpan.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `deity` | `std::string` | — | 八神 |
| `heaven_stem` | `std::string` | — | 天盘干 |
| `heaven_stem2` | `std::string` | — | 天盘第二干 |
| `earth_stem` | `std::string` | — | 地盘干 |
| `earth_stem2` | `std::string` | — | 地盘第二干 |
| `star` | `std::string` | — | 九星 |
| `gate` | `std::string` | — | 八门 |

### `XinPanFillInput`

来源：`libqimen/include/qimen/engine/xinpan.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `anchor_palace` | `int` | `5` | 锚点宫 |
| `is_yin` | `bool` | `true` | 是否阴遁 |
| `si_zhu` | `std::vector<std::string>` | — | 四柱 |
| `anchor` | `XinPanCell` | — | 锚点宫内容 |

### `XinPanFillResult`

来源：`libqimen/include/qimen/engine/xinpan.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `ju_gong` | `int` | `0` | 局宫 |
| `cells` | `std::array<XinPanCell, 9>` | — | 九宫单元 |
| `an_gan` | `std::array<std::string, 9>` | — | 暗干 |
| `error` | `std::string` | — | 错误文本 |

### `DaYunItem`

来源：`libqimen/include/qimen/model/chart_data.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `start_year` | `int` | `0` | 起始年 |
| `gan_zhi` | `std::string` | — | 干支 |
| `ten_god` | `std::string` | — | 十神 |

### `LiuNianItem`

来源：`libqimen/include/qimen/model/chart_data.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `year` | `int` | `0` | 年 |
| `gan_zhi` | `std::string` | — | 干支 |
| `age` | `int` | `0` | 年龄 |
| `shen_sha` | `std::vector<std::pair<std::string, std::string>>` | — | 神煞 |

### `MingLiData`

来源：`libqimen/include/qimen/model/chart_data.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `name` | `std::string` | — | 名称 |
| `gender` | `std::string` | — | 性别 |
| `zodiac` | `std::string` | — | 生肖 |
| `ten_gods` | `std::array<std::string, 4>` | `{}` | 十神，顺序为年/月/日/时 |
| `hidden_stems` | `std::array<std::string, 4>` | `{}` | 藏干文本（干·神），顺序为年/月/日/时 |
| `na_yin` | `std::array<std::string, 4>` | `{}` | 纳音，顺序为年/月/日/时 |
| `stage` | `std::array<std::string, 4>` | `{}` | 地势（十二长生），顺序为年/月/日/时 |
| `self_sit` | `std::array<std::string, 4>` | `{}` | 自坐，顺序为年/月/日/时 |
| `kong` | `std::array<std::string, 4>` | `{}` | 空亡，顺序为年/月/日/时 |
| `shen_sha` | `std::vector<std::pair<std::string, std::string>>` | — | 神煞 |
| `pillar_shen_sha` | `std::array<std::vector<std::pair<std::string, std::string>>, 4>` | `{}` | 各柱神煞（名称, 吉凶），顺序为年/月/日/时 |
| `tai_yuan` | `std::string` | — | 胎元 |
| `tai_yuan_na_yin` | `std::string` | — | 胎元纳音 |
| `ming_gong` | `std::string` | — | 命宫 |
| `ming_gong_na_yin` | `std::string` | — | 命宫纳音 |
| `shen_gong` | `std::string` | — | 身宫 |
| `shen_gong_na_yin` | `std::string` | — | 身宫纳音 |
| `wang_xiang` | `std::string` | — | 旺相休囚死 |
| `si_ling` | `std::string` | — | 人元司令 |
| `birth_year` | `int` | `0` | 出生年 |
| `qi_yun_desc` | `std::string` | — | 起运描述 |
| `da_yun` | `std::vector<DaYunItem>` | — | 大运列表 |
| `liu_nian` | `std::vector<LiuNianItem>` | — | 流年列表 |

### `ChuanRenData`

来源：`libqimen/include/qimen/model/chart_data.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `ring_branches` | `std::array<std::string, 12>` | `{}` | 外圈天盘支，按外圈位置 0–11（位置 p 对应地盘子…亥位） |
| `ring_stems` | `std::array<std::string, 12>` | `{}` | 外圈天盘干（旬遁干），按外圈位置 0–11 |
| `ring_generals` | `std::array<std::string, 12>` | `{}` | 外圈十二天将，按外圈位置 0–11 |
| `ring_duty` | `std::array<std::string, 12>` | `{}` | 外圈建除十二神，按外圈位置 0–11 |
| `san_chuan_stems` | `std::array<std::string, 5>` | `{}` | `ChuanRenResult::tgsz` 的四格文本，下标 1–4；0 未用 |
| `san_chuan_branches` | `std::array<std::string, 5>` | `{}` | `ChuanRenResult::dzsz` 的四格文本，下标 1–4；0 未用 |
| `gui_ren` | `std::string` | — | 贵人 |
| `yong_shen` | `std::string` | — | 用神 |
| `nian_ming` | `std::string` | — | 年命 |

### `ShanXiangData`

来源：`libqimen/include/qimen/model/chart_data.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `degree` | `int` | `0` | 向角度 |
| `year` | `int` | `0` | 年 |
| `mountain_name` | `std::string` | — | 山名 |
| `huang_quan` | `std::string` | — | 黄泉 |

### `ChartData`

来源：`libqimen/include/qimen/model/chart_data.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `pan_type` | `PanType` | `PanType::Shi` | 盘型 |
| `solar_text` | `std::string` | — | 用户选择的时刻 |
| `effective_solar_text` | `std::string` | — | 排盘实际采用的时刻（晚子时进位后） |
| `lunar_text` | `std::string` | — | 农历简式 |
| `lunar_text_full` | `std::string` | — | 农历全式 |
| `yin_yang` | `std::string` | — | 阴阳遁 |
| `ju_number` | `int` | `0` | 局数（1–9） |
| `is_custom_ju` | `bool` | `false` | 是否用户自选局 |
| `jie_qi_text` | `std::string` | — | 节气区间文本 |
| `moon_general` | `std::string` | — | 月将 |
| `pillar_labels` | `std::vector<std::string>` | — | 柱标签 |
| `pillars` | `std::vector<std::string>` | — | 四柱/刻柱文本 |
| `life_style` | `std::optional<std::string>` | — | 命理风格标记 |
| `xun_shou` | `std::string` | — | 旬首 |
| `zhi_fu` | `std::string` | — | 值符 |
| `zhi_shi` | `std::string` | — | 值使 |
| `ma_xing` | `std::string` | — | 驿马 |
| `kong_wang` | `std::string` | — | 空亡 |
| `palaces` | `std::array<PalaceData, 9>` | — | 九宫数组（存储下标 0–8 对应宫号 1–9；operator[] 接受宫号 1–9） |
| `background_palaces` | `std::optional<std::array<PalaceData, 9>>` | — | 背景九宫（心盘；存储下标同 palaces） |
| `outer_ring` | `std::array<std::string, 12>` | `{}` | 外环 12 位显示数据（0–11；时/刻盘为天门地户，穿壬为十二支） |
| `outer_ring_mode` | `std::string` | — | 外环模式 |
| `hidden_stems` | `std::array<std::string, 9>` | `{}` | 九宫暗干，0-based 九宫数组（下标 g-1 对应宫号 g） |
| `ma_markers` | `std::array<std::string, 4>` | `{}` | 驿马地支（4 个角槽，按 ma1–ma4 顺序；空串表示无） |
| `earth_deities` | `std::array<std::string, 9>` | `{}` | 地八神，0-based 九宫数组（下标 g-1 对应宫号 g） |
| `human_deities` | `std::array<std::string, 9>` | `{}` | 人八神，0-based 九宫数组（下标 g-1 对应宫号 g） |
| `xuan_nv_ring` | `std::array<std::string, 12>` | `{}` | 玄女十二字环，按十二地支索引 0–11 |
| `xuan_nv_corners` | `std::array<std::string, 9>` | `{}` | 玄女四维字，0-based 九宫数组（下标 g-1 对应宫号 g） |
| `jin_kou` | `std::optional<JinKouPan>` | — | 金口诀数据 |
| `ming_li` | `std::optional<MingLiData>` | — | 命理数据 |
| `chuan_ren` | `std::optional<ChuanRenData>` | — | 穿壬数据 |
| `shan_xiang` | `std::optional<ShanXiangData>` | — | 山向数据 |

### `ChartRequest`

来源：`libqimen/include/qimen/model/chart_request.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `year` | `int` | `2000` | 年 |
| `month` | `int` | `1` | 月 |
| `day` | `int` | `1` | 日 |
| `hour` | `int` | `0` | 时 |
| `minute` | `int` | `0` | 分 |
| `pan_type` | `PanType` | `PanType::Shi` | 盘型 |
| `custom_ju` | `int` | `0` | 自选局数（0 = 自动）。 |
| `custom_ju_yinyang` | `std::optional<std::string>` | — | 自选局阴阳（"阴"/"阳"）；nullopt 表示按局数推断。 |

### `PillarResult`

来源：`libqimen/include/qimen/model/chart_result.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gan_zhi` | `std::string` | — | 干支 |

### `SiZhuResult`

来源：`libqimen/include/qimen/model/chart_result.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `year` | `PillarResult` | — | 年 |
| `month` | `PillarResult` | — | 月 |
| `day` | `PillarResult` | — | 日 |
| `hour` | `PillarResult` | — | 时 |
| `minute` | `std::optional<std::string>` | — | 刻柱（仅刻盘有值；上游历史片段字段）。 |

### `LocatedResult`

来源：`libqimen/include/qimen/model/chart_result.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `name` | `std::string` | — | 全名，如「天蓬星」 |
| `short_name` | `std::string` | — | 简称，如「蓬」 |
| `palace` | `int` | `0` | 宫号（1–9） |

### `MaResult`

来源：`libqimen/include/qimen/model/chart_result.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `zhi` | `std::string` | — | 地支 |
| `palace` | `int` | `0` | 宫号（1–9） |
| `position_id` | `std::string` | — | ma1–ma4 |

### `PalaceResult`

来源：`libqimen/include/qimen/model/chart_result.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `shen` | `std::string` | — | 八神 |
| `tian` | `std::string` | — | 天盘干 |
| `di` | `std::string` | — | 地盘干 |
| `xing` | `std::string` | — | 九星 |
| `men` | `std::string` | — | 八门 |
| `an_gan` | `std::string` | — | 暗干 |
| `kong` | `bool` | `false` | 是否空亡 |
| `ma` | `bool` | `false` | 是否驿马 |
| `tx` | `bool` | `false` | 天盘干击刑 |
| `tm` | `bool` | `false` | 天盘干入墓 |
| `dx` | `bool` | `false` | 地盘干击刑 |
| `dm` | `bool` | `false` | 地盘干入墓 |
| `mp` | `bool` | `false` | 门回本宫（引擎口径：门伏吟；不是门克宫的门迫） |

### `GzResult`

来源：`libqimen/include/qimen/model/chart_result.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gz` | `std::string` | — | 干支 |

### `ChartResult`

来源：`libqimen/include/qimen/model/chart_result.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gongli` | `std::string` | — | 公历显示文本 |
| `nongli` | `std::string` | — | 农历显示文本（历史字段：十二月月名可能为空；准确文本用 time::lunar_texts） |
| `yin_yang` | `std::string` | — | "阴"/"阳" |
| `ju_num` | `int` | `0` | 局数 1–9 |
| `ju_label` | `std::string` | — | 例如「阳遁三局」 |
| `jieqi` | `std::string` | — | 节气区间 |
| `yue_jiang` | `std::string` | — | 月将 |
| `si_zhu` | `SiZhuResult` | — | 年/月/日/时四柱 |
| `xs` | `GzResult` | — | 旬首干支 |
| `kw` | `GzResult` | — | 空亡干支 |
| `ma` | `MaResult` | — | 驿马 |
| `zf` | `LocatedResult` | — | 值符 |
| `zs` | `LocatedResult` | — | 值使 |
| `hidden_stems` | `std::array<std::string, 10>` | `{}` | 九宫暗干，下标 1–9；0 未用。 |
| `dgg` | `int` | `0` | 值符定位宫（1–9） |
| `sgg` | `int` | `0` | 值符落宫（1–9） |
| `mg` | `int` | `0` | 值使门落宫（1–9） |
| `tian_men` | `std::array<std::string, 12>` | `{}` | 十二位天门，下标 0–11。 |
| `di_hu` | `std::array<std::string, 12>` | `{}` | 十二位地户，下标 0–11。 |
| `palaces` | `std::array<std::optional<PalaceResult>, 10>` | `{}` | 九宫结果，下标 1–9；中宫 5 允许为 nullopt，下标 0 未用。 |
| `is_fu_all` | `bool` | `false` | 是否全局伏吟 |
| `is_y` | `bool` | `false` | 是否阴遁 |

### `PalaceData`

来源：`libqimen/include/qimen/model/palace_data.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `palace_number` | `int` | `0` | 传统宫号 1–9 |
| `deity` | `std::optional<std::string>` | — | 八神简称 |
| `heaven_stem` | `std::optional<std::string>` | — | 天盘干（1–2 字） |
| `earth_stem` | `std::optional<std::string>` | — | 地盘干（1–2 字） |
| `star` | `std::optional<std::string>` | — | 九星简称 |
| `gate` | `std::optional<std::string>` | — | 八门简称 |
| `hidden_stem` | `std::optional<std::string>` | — | 暗干 |
| `four_corner_word` | `std::optional<std::string>` | — | 四维字（玄女） |
| `human_deity` | `std::optional<std::string>` | — | 人八神 |
| `earth_deity` | `std::optional<std::string>` | — | 地八神 |
| `is_kong` | `bool` | `false` | 是否空亡 |
| `is_ma` | `bool` | `false` | 是否驿马 |
| `heaven_state` | `SiHai` | `SiHai::None` | 天盘干四害 |
| `heaven_state2` | `SiHai` | `SiHai::None` | 天盘第二干四害 |
| `earth_state` | `SiHai` | `SiHai::None` | 地盘干四害 |
| `earth_state2` | `SiHai` | `SiHai::None` | 地盘第二干四害 |
| `heaven_life_stage` | `std::optional<std::string>` | — | 天盘干十二长生 |
| `earth_life_stage` | `std::optional<std::string>` | — | 地盘干十二长生 |

### `SolarContext`

来源：`libqimen/include/qimen/time/tyme_bridge.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `effective` | `CivilTime` | — | 晚子时进位后的时间 |
| `gongli` | `std::string` | — | 「2026年9月23日0时06分」 |
| `nongli` | `std::string` | — | 「2026年八月十二日」（保留历史 bug；准确文本用 lunar_texts） |
| `year_gz` | `std::string` | — | 年柱干支 |
| `month_gz` | `std::string` | — | 月柱干支 |
| `day_gz` | `std::string` | — | 日柱干支 |
| `hour_gz` | `std::string` | — | 时柱干支 |
| `year_index` | `int` | `0` | 年柱六十甲子序号（0–59） |
| `hour_index` | `int` | `0` | 时柱六十甲子序号（0–59） |
| `hour_branch_index` | `int` | `0` | 时支索引（0–11） |
| `lunar_year` | `int` | `0` | 农历年 |
| `lunar_month` | `int` | `0` | 农历月 |
| `lunar_day` | `int` | `0` | 农历日 |
| `is_leap` | `bool` | `false` | 是否闰月 |
| `term_index` | `SolarTermIndex` | `SolarTermIndex::WinterSolstice` | 节气索引 |
| `is_yin` | `bool` | `false` | 是否阴遁 |
| `yue_jiang` | `std::string` | — | 月将 |
| `yue_jiang_index` | `int` | `0` | 月将索引 |

### `ChuanRenContext`

来源：`libqimen/include/qimen/time/tyme_bridge.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `effective` | `CivilTime` | — | 有效时间 |
| `gongli` | `std::string` | — | 「2026年10月19日 19:47」 |
| `nongli` | `std::string` | — | 农历文本（历史字段：十二月月名可能为空；准确文本用 lunar_texts） |
| `year_gz` | `std::string` | — | 年柱干支 |
| `month_gz` | `std::string` | — | 月柱干支 |
| `day_gz` | `std::string` | — | 日柱干支 |
| `hour_gz` | `std::string` | — | 时柱干支 |
| `day_stem` | `std::string` | — | 日干 |
| `day_branch` | `std::string` | — | 日支 |
| `jieqi_short` | `std::string` | — | 「小雪~大雪」 |
| `year_index` | `int` | `0` | 年柱六十甲子序号（0–59） |
| `hour_index` | `int` | `0` | 时柱六十甲子序号（0–59） |
| `day_stem_index` | `int` | `0` | 日干索引 |
| `day_branch_index` | `int` | `0` | 日支索引 |
| `hour_branch_index` | `int` | `0` | 时支索引（0–11） |
| `lunar_year` | `int` | `0` | 农历年 |
| `lunar_month` | `int` | `0` | 农历月 |
| `lunar_day` | `int` | `0` | 农历日 |
| `is_leap` | `bool` | `false` | 是否闰月 |
| `term_index` | `SolarTermIndex` | `SolarTermIndex::WinterSolstice` | 节气索引 |

### `LunarTexts`

来源：`libqimen/include/qimen/time/tyme_bridge.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `short_text` | `std::string` | — | 农历简式 |
| `full_text` | `std::string` | — | 农历全式 |

### `CivilTime`

来源：`libqimen/include/qimen/types.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `year` | `int` | `2000` | 公历年 |
| `month` | `int` | `1` | 1–12 |
| `day` | `int` | `1` | 1–31，按公历实际月份 |
| `hour` | `int` | `0` | 0–23 |
| `minute` | `int` | `0` | 0–59 |
| `second` | `int` | `0` | 0–59 |

### `Decoded`

来源：`libqimen/include/qimen/utf8.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `cp` | `char32_t` | `0` | Unicode 码点 |
| `length` | `std::size_t` | `0` | 该码点在 UTF-8 中占用的字节数 |
| `valid` | `bool` | `false` | 是否合法 UTF-8 |

## 公共入口函数

函数签名同样由公共头生成；注释来自声明上方的 Doxygen 块。

| 函数 | 签名 | 注释 |
|---|---|---|
| `resolve_time` | `std::expected<SolarContext, std::string> resolve_time(const ChartRequest& request);` | 解析排盘时间。  request 民用时间（本地北京时间口径）。 历法/四柱/节气上下文；非法日期或范围返回错误文本。 这是 libqimen 的公共时间解析入口；其他实现文件可包含 tyme，但不得把 tyme 类型暴露到公共头。 默认按晚子时进位；穿壬请用 `resolve_chuanren_time`。 |
| `resolve_chuanren_time` | `std::expected<ChuanRenContext, std::string> resolve_chuanren_time(const ChartRequest& request);` | 穿壬专用时间解析；不推晚子时。 失败返回 expected 错误，不返回空盘/空上下文。 |
| `jie_qi_text` | `std::string jie_qi_text(const CivilTime& time);` | 节气区间文本：「白露 9.7 22:41 ～ 秋分 9.23 08:05」。 |
| `lunar_short` | `std::string lunar_short(const CivilTime& time);` | 农历简式：「八月十三」。 |
| `lunar_full` | `std::string lunar_full(const CivilTime& time);` | 农历全式：「农历丙午年八月十三日」。 |
| `lunar_texts` | `LunarTexts lunar_texts(const CivilTime& time);` | 一次解析返回农历简式与全式，避免工厂层重复构造历法对象。 |
| `compute_chart` | `std::expected<ChartResult, std::string> compute_chart(const ChartRequest& request);` | 计算一盘奇门。  request 民用时间、盘型、自定义局等输入；盘型仅支持 PanType::Shi、 PanType::Ke、PanType::Xin。 成功返回算法结果；其他盘型、非法输入或时间解析失败返回错误文本。 不抛业务异常；即使输入错误也通过 expected 返回。山向/穿壬/命理分别用 compute_shanxiang/compute_chuanren/compute_mingli；统一分发用 create_chart_data。 |
| `create_chart_data` | `std::expected<ChartData, std::string> create_chart_data(const ChartDataOptions& options);` | 排一盘并转成界面/外部数据。  options 时间、盘型、视角/命理等选项。 成功返回 ChartData；算法或时间失败返回错误文本。 结果中的宫位数组是 0-based 存储，宫号访问请用 `operator[](int)`。 |
| `create_chart_data_from_result` | `ChartData create_chart_data_from_result(const ChartResult& result, const ChartDataOptions& options);` | 算法结果 → 界面数据（时/刻/心路径；也可供穿壬/命理复用九宫）。  result 已成功计算的 ChartResult。 options 只影响展示/附加数据，不重新计算主盘。 |
| `create_jinkou_panel` | `std::expected<ChartData, std::string> create_jinkou_panel( const ChartDataOptions& options, int yue_jiang_mode = 1, std::optional<int> difen = std::nullopt);` | 起一盘金口诀，并挂到 ChartData.jin_kou（UI 面板用）。  options 时间与金口诀选项。 yue_jiang_mode 1=交节，0=中气。 difen 可选地分索引；`nullopt` 自动取。 成功返回包含 `jin_kou` 的数据；主盘/时间失败返回错误。 |
| `parse_gongli` | `std::optional<std::string> parse_gongli(std::string_view gongli);` | 解析算法层公历文本「2026年9月23日0时06分」→「2026-09-23 00:06:00」。 格式不符合时返回 nullopt；不抛异常。 |
| `compute_bazi` | `std::expected<BaziChart, std::string> compute_bazi(const BaZiRequest& request);` | 计算八字四柱、藏干、十神、纳音与大运上下文。 request 出生时间、性别、当前年份。 成功返回 BaziChart；非法时间或参数返回错误。 |
| `compute_dayun` | `std::expected<BaZiDaYunResult, std::string> compute_dayun(const BaZiRequest& request);` | 计算大运/流年。 request 出生时间、性别、当前年份。 成功返回大运结果；非法时间/参数返回错误。 与 `compute_bazi` 使用同一套时间桥规则。 |
| `compute_dayun_from_chart` | `BaZiDaYunResult compute_dayun_from_chart(const BaziChart& chart, const BaZiRequest& request);` | 已算出 BaziChart 时复用，避免命理层重复排八字。 |
| `compute_xiaoyun` | `std::vector<std::string> compute_xiaoyun(const std::vector<BaziPillar>& pillars, const std::string& gender, int count = 10);` | 小运：自时柱起，阳男阴女顺、阴男阳女逆，一年一位。 |
| `compute_yun_shensha` | `std::pair<std::vector<std::string>, std::vector<std::string>> compute_yun_shensha( const std::vector<BaziPillar>& pillars, const std::string& gender, const std::string& yun_gz, const std::string& ln_gz);` | 大运/流年神煞：返回第 4 槽（大运）与第 5 槽（流年）。 |
| `compute_liu_yue` | `std::expected<std::vector<LiuYueItem>, std::string> compute_liu_yue(int year);` | 流月列表；失败返回 expected 错误。 |
| `compute_liu_ri` | `std::expected<std::vector<LiuRiItem>, std::string> compute_liu_ri(int year, int month, const std::string& month_gz);` | 流日列表；`month_gz` 非空且不匹配时返回错误，不静默返回空列表。 |
| `compute_liu_shi` | `std::expected<std::vector<LiuShiItem>, std::string> compute_liu_shi(int year, int month, int day);` | 流时列表（12 个时辰）；失败返回 expected 错误。 |
| `compute_chuanren` | `std::expected<ChuanRenResult, std::string> compute_chuanren(const ChuanRenRequest& request);` | 计算穿壬盘。  request 民用时间、时家/刻家、贵神/用神等选项。 成功返回 ChuanRenResult；时间或参数失败返回错误。 穿壬刻意不做晚子时进位，使用专用时间桥。 |
| `compute_mingli` | `std::expected<MingLiResult, std::string> compute_mingli(const MingLiRequest& request);` | 计算命理组合盘（奇门九宫 + 八字 + 大运）。  request 出生时间、性别、当前年份。 成功返回 MingLiResult；时间/八字失败返回错误。 `si_zhu`/`kong` 的槽位固定为年/月/日/时。 |
| `xun_kong_of` | `std::string xun_kong_of(std::string_view gz);` | 六十甲子某一柱的旬空（两位地支）。 |
| `compute_shanxiang` | `std::vector<ShanXiangItem> compute_shanxiang(int degree, int year);` | 按向角度计算 13 张副盘（偏移 −30°…+30°，步长 5°）。  degree 向角度；函数内部按 0–359 归一化。 year 山向年份。 13 张副盘；每张的 palaces/kong_palaces/expectations 用 1–9 下标。 |
| `compute_jinkou` | `std::expected<JinKouPan, std::string> compute_jinkou(const ChartResult& chart, const JinKouParams& params, std::optional<int> difen = std::nullopt);` | 计算金口诀课体。  chart 已成功计算的奇门结果，提供四柱/节气上下文。 params 月将、贵人、昼夜等起课参数。 difen 可选地分索引；`nullopt` 自动取。 成功返回 JinKouPan；输入或起课失败返回错误。 |
| `compute_jinkou_dun` | `std::optional<JinKouDunResult> compute_jinkou_dun(const JinKouPan& data);` | 按课体十二位推演金口诀遁法；无可用结果返回 nullopt。 |
| `compute_jinkou_liu_qin` | `std::vector<JinKouLiuQinItem> compute_jinkou_liu_qin(const ChartResult& chart, const JinKouParams& params, const JinKouPan& data);` | 金口诀六亲推断；按课体顺序返回每个位置的结果。 |
| `compute_jinkou_yin_ke` | `std::optional<JinKouYinKeResult> compute_jinkou_yin_ke(const ChartResult& chart, const JinKouParams& params, const JinKouPan& data);` | 金口诀阴课/阳课推演；不适用时返回 nullopt。 |
| `compute_jinkou_xianqi_ren_yuan` | `std::optional<JinKouXianQiResult> compute_jinkou_xianqi_ren_yuan( const ChartResult& chart, const JinKouParams& params, int number);` | 金口诀仙气：人元起法；number 为要推演的位序。 |
| `compute_jinkou_xianqi_gui_shen` | `std::optional<JinKouXianQiResult> compute_jinkou_xianqi_gui_shen( const ChartResult& chart, const JinKouParams& params, int number);` | 金口诀仙气：贵神起法；number 为要推演的位序。 |
| `compute_xinpan_fill` | `XinPanFillResult compute_xinpan_fill(const XinPanFillInput& input);` | 按锚点宫推演心盘。  input 锚点宫、阴/阳、四柱和锚点内容。 结果对象；输入不足时 `error` 非空，不抛业务异常。 |
| `xinpan_kun2_options` | `std::pair<std::string, std::string> xinpan_kun2_options(bool is_yin);` | 坤 2 地盘「戊」的两种取局结果：{2局, 5局}。 |
| `xinpan_build_fly_order` | `std::array<int, 9> xinpan_build_fly_order(int ju_gong, bool is_yin);` | 飞步序列（从局宫起，阴逆阳顺）。 |
| `apply_xinpan_fill` | `bool apply_xinpan_fill(ChartData& chart, const XinPanFillResult& fill);` | 把「以此宫推算全盘」结果叠加到已生成的 ChartData。  负责写入九宫符号、暗干与天/地盘四害状态；fill.error 非空时不修改 chart。 是否成功应用。 |
| `apply_xinpan_cell` | `bool apply_xinpan_cell(ChartData& chart, int palace_number, const XinPanCell& cell);` | 把单宫手动编辑叠加到已生成的 ChartData（含四害重算）。  宫号 1–9；中宫 5 不接受编辑。无效宫号不修改 chart。 是否成功应用。 |
| `compute_shensha` | `std::array<std::vector<std::string>, 6> compute_shensha( const std::vector<BaziPillar>& pillars, const std::string& gender, const std::optional<std::string>& yun_gz = std::nullopt, const std::optional<std::string>& ln_gz = std::nullopt);` | 六个槽位：0–3 四柱，4 大运，5 流年。 |
| `earth_deities` | `std::array<std::string, 9> earth_deities(const ChartData& chart);` | 按值符宫与阴/阳遁推演地八神（9 宫数组，0-based 存储）。 |
| `human_deities` | `std::array<std::string, 9> human_deities(const ChartData& chart);` | 按值使门与阴/阳遁推演人八神（9 宫数组）。 |
| `xuan_nv_ring` | `std::array<std::string, 12> xuan_nv_ring(const ChartData& chart);` | 玄女十二字环（按十二地支索引）。 |
| `xuan_nv_corners` | `std::array<std::string, 9> xuan_nv_corners(const ChartData& chart);` | 玄女四维字（9 宫数组）。 |
| `build_mingli_view` | `MingLiViewData build_mingli_view(const ChartData& chart, int dayun, int year, int month, int day, int current_year);` | current_year 显式传入，领域层不依赖系统时钟。 构建命理大运/流年/流月/流日/流时选择视图。 current_year 显式传入当前年，领域层不读取系统时钟。 |
| `compute_jinkou_shensha` | `JinKouShenShaResult compute_jinkou_shensha(int month_branch, int day_gz_index, const std::array<int, 5>& gan, const std::array<int, 5>& zhi, const std::array<int, 5>& kg, const std::array<int, 5>& kz, const std::string& year_gan, const std::string& month_gan, const std::string& day_gan, const std::string& hour_gan);` | 金口诀课体神煞：按四位干支与日旬计算十干/十二支/四位神煞。 |
| `resolve_shen_sha_key` | `std::string_view resolve_shen_sha_key(std::string_view name);` | 神煞简称 → 释义键（精确，或唯一前缀）。 |
| `shen_sha_nature` | `std::string_view shen_sha_nature(std::string_view name);` | 神煞吉凶：吉 / 凶 / 中（查不到返回「中」）。 |
| `format_detail` | `std::vector<DetailBlock> format_detail(std::string_view text);` | 把详解正文排版为结构化块（段落/编号/间隔）。 |
| `detail_to_plain` | `std::string detail_to_plain(const std::vector<DetailBlock>& blocks);` | 把结构化块还原为纯文本，用于复制/导出。 |
| `for_stem` | `std::string for_stem(int palace, std::string_view stem);` | Rebu `state()` 口径：对（可能寄宫的）两字天干逐字查表，以「、」连接。 例如天盘「壬己」在巽4 → 「墓绝、旺衰」。 |
| `sixty_jia_zi` | `const std::array<std::string_view, 60>& sixty_jia_zi();` | 六十甲子（甲子…癸亥）。 |
| `heaven_stem` | `std::string_view heaven_stem(int index);` | ── 查询函数 ────────────────────────────────────────────────────────────── 天干名称；索引 0–9，越界返回空。 |
| `earth_branch` | `std::string_view earth_branch(int index);` | 地支名称；索引 0–11，越界返回空。 |
| `term_name` | `std::string_view term_name(int index);` | 节气名称；索引 0=冬至…23=大雪，越界返回空。 |
| `lunar_month_name` | `std::string_view lunar_month_name(int month);` | 农历月名；1–12，12 为「腊月」。 |
| `lunar_day_name` | `std::string_view lunar_day_name(int day);` | 农历日名；1–30。 |
| `gan_index` | `int gan_index(std::string_view gan);` | 天干姓名 -> 索引；未知返回 -1。 |
| `zhi_index` | `int zhi_index(std::string_view zhi);` | 地支姓名 -> 索引；未知返回 -1。 |
| `palace_of_branch` | `int palace_of_branch(std::string_view zhi);` | 地支所在九宫（1–9）。 |
| `noble_branch_index` | `int noble_branch_index(std::string_view day_stem, bool is_yang_noble);` | 天乙/玉堂贵人起支索引。 |
| `lodge_branch_index` | `int lodge_branch_index(std::string_view stem);` | 天乙贵人起支索引（按天干查 lodge）。 |
| `fu_yin_xing_of` | `std::string_view fu_yin_xing_of(std::string_view zhi);` | 伏吟击刑对应的天干。 |
| `xing_palace_of` | `int xing_palace_of(std::string_view gan);` | 天干击刑宫（1–9）；无则 0。 |
| `mu_palace_of` | `int mu_palace_of(std::string_view gan);` | 天干入墓宫（1–9）；无则 0。 |
| `palace_trigram` | `std::string_view palace_trigram(int palace);` | 宫号 -> 八卦名。 |
| `palace_element` | `std::string_view palace_element(int palace);` | 宫号 -> 五行名。 |
| `palace_grid_position` | `std::pair<int, int> palace_grid_position(int palace);` | 宫号 -> 九宫网格坐标（行, 列）。 |
| `xian_tian_palace` | `int xian_tian_palace(int palace);` | 先天宫 -> 后天宫。 |
| `hou_tian_palace` | `int hou_tian_palace(int palace);` | 后天宫 -> 先天宫。 |
| `deity_full_name` | `std::string_view deity_full_name(std::string_view abbr);` | 八神简称 -> 全名。 |
| `gate_full_name` | `std::string_view gate_full_name(std::string_view abbr);` | 八门简称 -> 全名。 |
| `star_full_name` | `std::string_view star_full_name(std::string_view abbr);` | 九星简称 -> 全名。 |
| `ten_god_abbr` | `std::string_view ten_god_abbr(std::string_view full);` | 十神全名 -> 简称。 |
| `ten_god_full` | `std::string ten_god_full(std::string_view abbr);` | 由简称/全称解析为规范全称；找不到时原样返回。 |
| `is_gate_po` | `bool is_gate_po(std::string_view gate, int palace);` | 八门是否落门迫宫。 |
| `is_gate_conflict` | `bool is_gate_conflict(std::string_view gate, int palace);` | 八门是否与该宫相冲（引擎口径）。 |
| `ma_marker_id` | `std::string ma_marker_id(int palace);` | 驿马标记 id；空串表示无。 |
| `kong_marker_id` | `int kong_marker_id(int palace);` | 空亡标记 id；0 表示无。 |
| `for_hidden_stem` | `SiHai for_hidden_stem(int palace, std::string_view stem) noexcept;` | 暗干：只查 XING_G 与 MU_RULES，**不含 XM_G**（固定口径）。 |
| `compute` | `std::array<Seat, 12> compute(std::string_view shi_zhi, std::string_view yue_jiang);` | 计算外圈 12 位；下标 0–11 对应外圈位置 1–12（子=1）。 |
| `si_hai_resource_suffix` | `std::string_view si_hai_resource_suffix(SiHai si_hai) noexcept;` | 四害资源后缀（Xing/Mu/XingMu/Po/Kong/Ma）。 |
| `si_hai_display_name` | `std::string_view si_hai_display_name(SiHai si_hai) noexcept;` | 四害中文名。 |
| `gong_full` | `const ContentMap<GongFull>& gong_full();` | 九宫术语表；只读。 |
| `shen_full` | `const ContentMap<std::string>& shen_full();` | 八神术语表；只读。 |
| `xing_full` | `const ContentMap<std::string>& xing_full();` | 九星术语表；只读。 |
| `men_full` | `const ContentMap<std::string>& men_full();` | 八门术语表；只读。 |
| `gan_full` | `const ContentMap<std::string>& gan_full();` | 天干术语表；只读。 |
| `wu_cheng_shen` | `const ContentMap<std::string>& wu_cheng_shen();` | 五行成象：八神部分；只读。 |
| `wu_cheng_xing` | `const ContentMap<std::string>& wu_cheng_xing();` | 五行成象：九星部分；只读。 |
| `wu_cheng_men` | `const ContentMap<std::string>& wu_cheng_men();` | 五行成象：八门部分；只读。 |
| `wu_cheng_gan_ke_ying` | `const ContentMap<std::string>& wu_cheng_gan_ke_ying();` | 五行成象：天干克应部分；只读。 |
| `wu_cheng_san_qi` | `const ContentMap<std::string>& wu_cheng_san_qi();` | 五行成象：三奇部分；只读。 |
| `ge_ju81` | `const ContentMap<std::string>& ge_ju81();` | 八十一格局释义；只读。 |
| `shi_shen_tips` | `const ContentMap<TermTip>& shi_shen_tips();` | 十神释义；只读。 |
| `zhang_sheng_tips` | `const ContentMap<TermTip>& zhang_sheng_tips();` | 十二长生释义；只读。 |
| `na_yin_tips` | `const ContentMap<TermTip>& na_yin_tips();` | 纳音释义；只读。 |
| `shen_sha_tips` | `const ContentMap<TermTip>& shen_sha_tips();` | 神煞释义；只读，唯一前缀解析依赖稳定顺序。 |
| `join` | `std::string join(const std::vector<std::string>& parts, std::string_view sep);` | 拼接字符串；empty 表示无值时的占位符。 |
| `trim` | `std::string trim(std::string_view s);` | 去掉首尾空白。 |
| `decode_at` | `Decoded decode_at(std::string_view s, std::size_t pos) noexcept;` | 从 s[pos] 开始解码一个码点。非法字节返回 U+FFFD、length=1、valid=false。 |
| `count` | `std::size_t count(std::string_view s) noexcept;` | 码点数量。 |
| `at` | `char32_t at(std::string_view s, std::size_t index) noexcept;` | 第 index 个码点；越界返回 U'\0'。 |
| `first_cp` | `char32_t first_cp(std::string_view s) noexcept;` | 首个码点；空串返回 U'\0'。 |
| `first` | `std::string first(std::string_view s);` | 首个码点的 UTF-8 子串；空串返回空串。 |
| `at_str` | `std::string at_str(std::string_view s, std::size_t index);` | 第 index 个码点的 UTF-8 子串；越界返回空串。 |
| `slice` | `std::string slice(std::string_view s, std::size_t pos, std::size_t n = 1);` | 从第 pos 个码点起取 n 个码点（默认 1 个）；越界部分自动截断。 |
| `from_cp` | `std::string from_cp(char32_t cp);` | 码点编码为 UTF-8。 |
| `append_cp` | `void append_cp(std::string& out, char32_t cp);` | 追加一个码点。 |
| `is_valid` | `bool is_valid(std::string_view s) noexcept;` | 是否是合法的 UTF-8（严格校验）。 |
| `prefix` | `inline std::string prefix(std::string_view s, std::size_t n);` | 截取前 n 个码点。 |
| `palace_index` | `constexpr int palace_index(PalaceNumber palace) noexcept;` | 传统宫号 1–9 -> 0-based 下标。 |
| `palace_number` | `constexpr int palace_number(PalaceNumber palace) noexcept;` | 强类型宫号 -> 传统宫号（1–9）。 |
| `term_index_value` | `constexpr int term_index_value(SolarTermIndex term) noexcept;` | 强类型节气序号 -> 0–23 整数。 |
| `term_index_from_value` | `constexpr SolarTermIndex term_index_from_value(int value) noexcept;` | 0–23 整数 -> 强类型节气序号（自动归一化）。 |
| `pan_type_value` | `constexpr int pan_type_value(PanType t) noexcept;` | 盘型枚举 -> 稳定整数值。 |
| `pan_type_from_value` | `constexpr PanType pan_type_from_value(int v) noexcept;` | 稳定整数 -> 盘型；未知值回退时盘。 |
| `pan_type_display_name` | `constexpr std::string_view pan_type_display_name(PanType t) noexcept;` | 盘型短名称（时盘/刻盘/心盘/山向/穿壬/命理）。 |
| `pan_type_full_name` | `constexpr std::string_view pan_type_full_name(PanType t) noexcept;` | 盘型完整名称（山向奇门/命理奇门等）。 |
| `pan_type_save_mode` | `constexpr std::string_view pan_type_save_mode(PanType t) noexcept;` | 盘型持久化模式名。 |
| `pan_type_from_save_mode` | `constexpr PanType pan_type_from_save_mode(std::string_view mode) noexcept;` | 持久化模式名 -> 盘型。 |
| `pan_type_uses_real_time` | `constexpr bool pan_type_uses_real_time(PanType t) noexcept;` | 盘型是否需要真实时间输入。 |
| `pan_type_supports_custom_ju` | `constexpr bool pan_type_supports_custom_ju(PanType t) noexcept;` | 盘型是否支持用户自选局。 |
| `pan_type_allows_palace_interaction` | `constexpr bool pan_type_allows_palace_interaction(PanType t) noexcept;` | 盘型是否允许宫位交互。 |
| `wuxing_resource_suffix` | `constexpr std::string_view wuxing_resource_suffix(WuXing wx) noexcept;` | 五行资源后缀（用于 Qt 主题键拼接；核心库不依赖 Qt）。 |
| `wuxing_name` | `constexpr std::string_view wuxing_name(WuXing wx) noexcept;` | 五行枚举 -> 中文名称。 |
| `pillar_slot_index` | `inline constexpr std::size_t pillar_slot_index(PillarSlot slot) noexcept;` | 强类型四柱槽位 -> 固定数组下标 0–3。 |
| `is_vertical` | `constexpr bool is_vertical(int position);` | 该外圈位置是否竖排（左右列 3/4/5、9/10/11）。 |

## 范围

本表覆盖全部公共 struct/enum 及非模板公共函数（含 inline constexpr）；
模板反射等无法按普通函数签名解析的接口由头文件注释单独说明。

## 校验

```bash
python3 tools/check_abi_docs.py --check
```

失败时按以下顺序修：先改头文件声明/注释，再 `--write` 更新本文件，
最后把行为变化记录到 `ABI-MODERNIZATION.md`。
