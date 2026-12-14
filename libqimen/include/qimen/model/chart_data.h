// 阴盘奇门遁甲 · libqimen
// 界面契约：一局盘
/// @file chart_data.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

// 界面/外部数据契约。palaces 等数组为 0-based 存储；宫号与存储下标见 docs/API-REFERENCE.md。

#include <array>
#include <optional>
#include <utility>
#include <string>
#include <vector>

#include "qimen/engine/jinkou.h"
#include "qimen/model/palace_data.h"
#include "qimen/types.h"

namespace qimen {

// 命理扩展数据。
struct DaYunItem {
    int start_year = 0;  ///< 起始年
    std::string gan_zhi;  ///< 干支
    std::string ten_god;  ///< 十神
};

struct LiuNianItem {
    int year = 0;  ///< 年
    std::string gan_zhi;  ///< 干支
    int age = 0;  ///< 年龄
    std::vector<std::pair<std::string, std::string>> shen_sha;  ///< 神煞
};

struct MingLiData {
    std::string name;  ///< 名称
    std::string gender;  ///< 性别
    std::string zodiac;  ///< 生肖
    std::array<std::string, 4> ten_gods{};  ///< 十神，顺序为年/月/日/时
    std::array<std::string, 4> hidden_stems{};  ///< 藏干文本（干·神），顺序为年/月/日/时
    std::array<std::string, 4> na_yin{};  ///< 纳音，顺序为年/月/日/时
    std::array<std::string, 4> stage{};  ///< 地势（十二长生），顺序为年/月/日/时
    std::array<std::string, 4> self_sit{};  ///< 自坐，顺序为年/月/日/时
    std::array<std::string, 4> kong{};  ///< 空亡，顺序为年/月/日/时
    std::vector<std::pair<std::string, std::string>> shen_sha;  ///< 神煞
    std::array<std::vector<std::pair<std::string, std::string>>, 4> pillar_shen_sha{};  ///< 各柱神煞（名称, 吉凶），顺序为年/月/日/时
    std::string tai_yuan;  ///< 胎元
    std::string tai_yuan_na_yin;  ///< 胎元纳音
    std::string ming_gong;  ///< 命宫
    std::string ming_gong_na_yin;  ///< 命宫纳音
    std::string shen_gong;  ///< 身宫
    std::string shen_gong_na_yin;  ///< 身宫纳音
    std::string wang_xiang;  ///< 旺相休囚死
    std::string si_ling;  ///< 人元司令
    int birth_year = 0;  ///< 出生年
    std::string qi_yun_desc;  ///< 起运描述
    std::vector<DaYunItem> da_yun;  ///< 大运列表
    std::vector<LiuNianItem> liu_nian;  ///< 流年列表
};
struct ChuanRenData {
    std::array<std::string, 12> ring_branches{};  ///< 外圈天盘支，按外圈位置 0–11（位置 p 对应地盘子…亥位）
    std::array<std::string, 12> ring_stems{};  ///< 外圈天盘干（旬遁干），按外圈位置 0–11
    std::array<std::string, 12> ring_generals{};  ///< 外圈十二天将，按外圈位置 0–11
    std::array<std::string, 12> ring_duty{};  ///< 外圈建除十二神，按外圈位置 0–11
    std::array<std::string, 5> san_chuan_stems{};  ///< `ChuanRenResult::tgsz` 的四格文本，下标 1–4；0 未用
    std::array<std::string, 5> san_chuan_branches{};  ///< `ChuanRenResult::dzsz` 的四格文本，下标 1–4；0 未用
    std::string gui_ren;  ///< 贵人
    std::string yong_shen;  ///< 用神
    std::string nian_ming;  ///< 年命
};
struct ShanXiangData {
    int degree = 0;  ///< 向角度
    int year = 0;  ///< 年
    std::string mountain_name;  ///< 山名
    std::string huang_quan;  ///< 黄泉
};

struct ChartData {
    PanType pan_type = PanType::Shi;  ///< 盘型

    std::string solar_text;            // 用户选择的时刻
    std::string effective_solar_text;  // 排盘实际采用的时刻（晚子时进位后）
    std::string lunar_text;  ///< 农历简式
    std::string lunar_text_full;  ///< 农历全式

    std::string yin_yang;  ///< 阴阳遁
    int ju_number = 0;  ///< 局数（1–9）
    bool is_custom_ju = false;  ///< 是否用户自选局
    std::string jie_qi_text;  ///< 节气区间文本
    std::string moon_general;  ///< 月将

    std::vector<std::string> pillar_labels;  ///< 柱标签
    std::vector<std::string> pillars;  ///< 四柱/刻柱文本
    std::optional<std::string> life_style;  ///< 命理风格标记

    std::string xun_shou;  ///< 旬首
    std::string zhi_fu;  ///< 值符
    std::string zhi_shi;  ///< 值使
    std::string ma_xing;  ///< 驿马
    std::string kong_wang;  ///< 空亡

    std::array<PalaceData, 9> palaces;  ///< 九宫数组（存储下标 0–8 对应宫号 1–9；operator[] 接受宫号 1–9）
    std::optional<std::array<PalaceData, 9>> background_palaces;  ///< 背景九宫（心盘；存储下标同 palaces）

    std::array<std::string, 12> outer_ring{};  ///< 外环 12 位显示数据（0–11；时/刻盘为天门地户，穿壬为十二支）
    std::string outer_ring_mode;  ///< 外环模式
    std::array<std::string, 9> hidden_stems{};  ///< 九宫暗干，0-based 九宫数组（下标 g-1 对应宫号 g）
    std::array<std::string, 4> ma_markers{};  ///< 驿马地支（4 个角槽，按 ma1–ma4 顺序；空串表示无）

    std::array<std::string, 9> earth_deities{};  ///< 地八神，0-based 九宫数组（下标 g-1 对应宫号 g）
    std::array<std::string, 9> human_deities{};  ///< 人八神，0-based 九宫数组（下标 g-1 对应宫号 g）
    std::array<std::string, 12> xuan_nv_ring{};  ///< 玄女十二字环，按十二地支索引 0–11
    std::array<std::string, 9> xuan_nv_corners{};  ///< 玄女四维字，0-based 九宫数组（下标 g-1 对应宫号 g）

    std::optional<JinKouPan> jin_kou;  ///< 金口诀数据
    std::optional<MingLiData> ming_li;  ///< 命理数据
    std::optional<ChuanRenData> chuan_ren;  ///< 穿壬数据
    std::optional<ShanXiangData> shan_xiang;  ///< 山向数据

    ChartData();

    std::string ju_label() const;
    int pillar_count() const { return static_cast<int>(pillars.size()); }
    /// int 版本接受 1–9；越界返回空对象。
    const PalaceData& operator[](int palace_number) const;
    PalaceData& operator[](int palace_number);
    /// 强类型版本；不会越界。
    const PalaceData& operator[](PalaceNumber palace) const {
        return (*this)[qimen::palace_number(palace)];
    }
    PalaceData& operator[](PalaceNumber palace) {
        return (*this)[qimen::palace_number(palace)];
    }
    std::string pillars_text() const;
    std::string to_accessible_summary() const;

    static std::array<PalaceData, 9> create_empty_palaces();
};

}  // namespace qimen
