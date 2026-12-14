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
    int start_year = 0;
    std::string gan_zhi;
    std::string ten_god;
};

struct LiuNianItem {
    int year = 0;
    std::string gan_zhi;
    int age = 0;
    std::vector<std::pair<std::string, std::string>> shen_sha;
};

struct MingLiData {
    std::string name;
    std::string gender;
    std::string zodiac;
    std::array<std::string, 4> ten_gods{};
    std::array<std::string, 4> hidden_stems{};
    std::array<std::string, 4> na_yin{};
    std::array<std::string, 4> stage{};
    std::array<std::string, 4> self_sit{};
    std::array<std::string, 4> kong{};
    std::vector<std::pair<std::string, std::string>> shen_sha;
    std::array<std::vector<std::pair<std::string, std::string>>, 4> pillar_shen_sha{};
    std::string tai_yuan;
    std::string tai_yuan_na_yin;
    std::string ming_gong;
    std::string ming_gong_na_yin;
    std::string shen_gong;
    std::string shen_gong_na_yin;
    std::string wang_xiang;
    std::string si_ling;
    int birth_year = 0;
    std::string qi_yun_desc;
    std::vector<DaYunItem> da_yun;
    std::vector<LiuNianItem> liu_nian;
};
struct ChuanRenData {
    std::array<std::string, 12> ring_branches{};
    std::array<std::string, 12> ring_stems{};
    std::array<std::string, 12> ring_generals{};
    std::array<std::string, 12> ring_duty{};
    std::array<std::string, 5> san_chuan_stems{};
    std::array<std::string, 5> san_chuan_branches{};
    std::string gui_ren;
    std::string yong_shen;
    std::string nian_ming;
};
struct ShanXiangData {
    int degree = 0;
    int year = 0;
    std::string mountain_name;
    std::string huang_quan;
};

struct ChartData {
    PanType pan_type = PanType::Shi;

    std::string solar_text;            // 用户选择的时刻
    std::string effective_solar_text;  // 排盘实际采用的时刻（晚子时进位后）
    std::string lunar_text;
    std::string lunar_text_full;

    std::string yin_yang;
    int ju_number = 0;
    bool is_custom_ju = false;
    std::string jie_qi_text;
    std::string moon_general;

    std::vector<std::string> pillar_labels;
    std::vector<std::string> pillars;
    std::optional<std::string> life_style;

    std::string xun_shou;
    std::string zhi_fu;
    std::string zhi_shi;
    std::string ma_xing;
    std::string kong_wang;

    std::array<PalaceData, 9> palaces;
    std::optional<std::array<PalaceData, 9>> background_palaces;

    std::array<std::string, 12> outer_ring{};
    std::string outer_ring_mode;
    std::array<std::string, 9> hidden_stems{};
    std::array<std::string, 4> ma_markers{};

    std::array<std::string, 9> earth_deities{};
    std::array<std::string, 9> human_deities{};
    std::array<std::string, 12> xuan_nv_ring{};
    std::array<std::string, 9> xuan_nv_corners{};

    std::optional<JinKouPan> jin_kou;
    std::optional<MingLiData> ming_li;
    std::optional<ChuanRenData> chuan_ren;
    std::optional<ShanXiangData> shan_xiang;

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
