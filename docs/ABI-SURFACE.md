# qimen 公共 ABI 表面（自动生成）

> 由 `tools/check_abi_docs.py` 从公共头生成；不要手改。
> 唯一真源是 `libqimen/include/qimen/**` 的声明与注释。
> `ctest` 中的 `qimen_abi_docs` 会拒绝代码、注释或文档漂移。

## 枚举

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

### `PillarSlot`

来源：`libqimen/include/qimen/engine/mingli.h`

| 枚举值 | 数值 | 注释 |
|---|---:|---|
| `Year` | `0` | 年柱 |
| `Month` | `1` | 月柱 |
| `Day` | `2` | 日柱 |
| `Hour` | `3` | 时柱 |

## 结构

字段顺序即声明顺序；类型串完全保留源码写法。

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

### `GzResult`

来源：`libqimen/include/qimen/model/chart_result.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gz` | `std::string` | — | 干支 |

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
| `mp` | `bool` | `false` | 门迫 |

### `ChartResult`

来源：`libqimen/include/qimen/model/chart_result.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `gongli` | `std::string` | — | 公历显示文本 |
| `nongli` | `std::string` | — | 农历显示文本 |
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
| `dgg` | `int` | `0` | 值符定位宫（1–9） |
| `sgg` | `int` | `0` | 值符落宫（1–9） |
| `mg` | `int` | `0` | 值使门落宫（1–9） |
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
| `shen_sha` | `std::vector<std::pair<std::string, std::string>>` | — | 神煞 |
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
| `palaces` | `std::array<PalaceData, 9>` | — | 九宫数组（1–9） |
| `background_palaces` | `std::optional<std::array<PalaceData, 9>>` | — | 背景九宫（心盘） |
| `outer_ring_mode` | `std::string` | — | 外环模式 |
| `jin_kou` | `std::optional<JinKouPan>` | — | 金口诀数据 |
| `ming_li` | `std::optional<MingLiData>` | — | 命理数据 |
| `chuan_ren` | `std::optional<ChuanRenData>` | — | 穿壬数据 |
| `shan_xiang` | `std::optional<ShanXiangData>` | — | 山向数据 |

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
| `deg` | `int` | `0` | 副盘偏移角度 |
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

### `MingLiResult`

来源：`libqimen/include/qimen/engine/mingli.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `qr` | `std::optional<ChartResult>` | — | 奇门九宫结果 |
| `bz` | `std::optional<BaZiDaYunResult>` | — | 大运结果 |
| `bz_full` | `std::optional<BaziChart>` | — | 八字完整结果 |
| `gender` | `std::string` | — | 性别 |
| `sheng_xiao` | `std::string` | — | 生肖 |
| `name` | `std::string` | — | 名称 |
| `yue_jiang` | `std::string` | — | 月将 |
| `ju_label` | `std::string` | — | 局名 |
| `ring_kind` | `std::string` | `"none"` | 外环类型 |
| `yun_idx` | `int` | `0` | 当前大运索引 |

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
| `pos` | `int` | `0` | 位置 |
| `sun` | `bool` | `false` | 是否昼贵 |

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
| `nongli` | `std::string` | — | 农历文本 |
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
| `shi_zhi` | `int` | `0` | 时支索引 |
| `shi_zhi_name` | `std::string` | — | 时支名 |
| `shi_ke` | `std::string` | — | 时/刻家 |
| `ke_gz_str` | `std::string` | — | 刻干支 |
| `tgsz` | `std::array<std::string, 5>` | — | 下标 1–4 |
| `dzsz` | `std::array<std::string, 5>` | — | 地支十神 |
| `is_fu_yin` | `bool` | `false` | 是否伏吟 |
| `shi_yun_ming` | `ShiYunMing` | — | 时运命 |
| `custom_ju` | `std::optional<ChuanRenCustomJu>` | — | 自选局 |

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
| `ren_wang_shuai` | `std::string` | — | 人元旺衰 |
| `gui_shen` | `std::string` | — | 贵神 |
| `gui_gan_zhi` | `std::string` | — | 贵神干支 |
| `gui_cheng_zhi` | `std::string` | — | 贵神乘支 |
| `gui_wu_xing` | `std::string` | — | 贵神五行 |
| `gui_wang_shuai` | `std::string` | — | 贵神旺衰 |
| `jiang_shen` | `std::string` | — | 将神 |
| `jiang_gan_zhi` | `std::string` | — | 将神干支 |
| `jiang_wu_xing` | `std::string` | — | 将神五行 |
| `jiang_wang_shuai` | `std::string` | — | 将神旺衰 |
| `di_fen_wang_shuai` | `std::string` | — | 地分旺衰 |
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
| `wang_wu_xing` | `std::string` | — | 旺五行 |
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

### `XinPanFillResult`

来源：`libqimen/include/qimen/engine/xinpan.h`

| 字段 | 类型 | 默认值 | 注释 |
|---|---|---|---|
| `ju_gong` | `int` | `0` | 局宫 |
| `cells` | `std::array<XinPanCell, 9>` | — | 九宫单元 |
| `an_gan` | `std::array<std::string, 9>` | — | 暗干 |
| `error` | `std::string` | — | 错误文本 |

## 公共入口函数

函数签名同样由公共头生成；注释来自声明上方的 Doxygen 块。

| 函数 | 签名 | 注释 |
|---|---|---|
| `resolve_time` | `std::expected<SolarContext, std::string> resolve_time(const ChartRequest& request);` | 解析排盘时间。  request 民用时间（本地北京时间口径）。 历法/四柱/节气上下文；非法日期或范围返回错误文本。 这是 libqimen 唯一使用 tyme 的时间边界。 默认按晚子时进位；穿壬请用 `resolve_chuanren_time`。 |
| `resolve_chuanren_time` | `std::expected<ChuanRenContext, std::string> resolve_chuanren_time(const ChartRequest& request);` | 穿壬专用时间解析；不推晚子时。 失败返回 expected 错误，不返回空盘/空上下文。 |
| `jie_qi_text` | `std::string jie_qi_text(const CivilTime& time);` | 节气区间文本：「白露 9.7 22:41 ～ 秋分 9.23 08:05」。 |
| `lunar_short` | `std::string lunar_short(const CivilTime& time);` | 农历简式：「八月十三」。 |
| `lunar_full` | `std::string lunar_full(const CivilTime& time);` | 农历全式：「农历丙午年八月十三日」。 |
| `lunar_texts` | `LunarTexts lunar_texts(const CivilTime& time);` | 一次解析返回农历简式与全式，避免工厂层重复构造历法对象。 |
| `compute_chart` | `std::expected<ChartResult, std::string> compute_chart(const ChartRequest& request);` | 计算一盘奇门。  request 民用时间、盘型、自定义局等输入。 成功返回算法结果；非法输入或时间解析失败返回错误文本。 不抛业务异常；即使输入错误也通过 expected 返回。 |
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
| `compute_shensha` | `std::array<std::vector<std::string>, 6> compute_shensha( const std::vector<BaziPillar>& pillars, const std::string& gender, const std::optional<std::string>& yun_gz = std::nullopt, const std::optional<std::string>& ln_gz = std::nullopt);` | 六个槽位：0–3 四柱，4 大运，5 流年。 |

## 范围

本表覆盖结果/领域 ABI 结构、强类型枚举和 33 个公共入口函数；
请求结构、Raw 桥接层与内部类型由 `API-REFERENCE.md` / 头文件注释单独说明。

## 校验

```bash
python3 tools/check_abi_docs.py --check
```

失败时按以下顺序修：先改头文件声明/注释，再 `--write` 更新本文件，
最后把行为变化记录到 `ABI-MODERNIZATION.md`。
