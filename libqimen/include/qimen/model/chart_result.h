// 阴盘奇门遁甲 · libqimen
// 算法层结果：字段命名稳定，供 UI/测试使用。
#pragma once

#include <array>
#include <optional>
#include <string>

#include "qimen/types.h"

namespace qimen {

struct PillarResult {
    std::string gan_zhi;
};

struct SiZhuResult {
    PillarResult year;
    PillarResult month;
    PillarResult day;
    PillarResult hour;

    /// 刻柱（仅刻盘有值；上游历史片段字段）。
    std::optional<std::string> minute;
};

struct LocatedResult {
    std::string name;   // 全名，如「天蓬星」
    std::string short_name;  // 简称，如「蓬」
    int palace = 0;
};

struct MaResult {
    std::string zhi;
    int palace = 0;
    std::string position_id;  // ma1–ma4
};

struct PalaceResult {
    std::string shen;
    std::string tian;
    std::string di;
    std::string xing;
    std::string men;
    std::string an_gan;
    bool kong = false;
    bool ma = false;
    bool tx = false;
    bool tm = false;
    bool dx = false;
    bool dm = false;
    bool mp = false;
};

struct GzResult {
    std::string gz;
};

struct ChartResult {
    std::string gongli;
    std::string nongli;
    std::string yin_yang;  // "阴"/"阳"
    int ju_num = 0;
    std::string ju_label;
    std::string jieqi;
    std::string yue_jiang;
    SiZhuResult si_zhu;
    GzResult xs;
    GzResult kw;
    MaResult ma;
    LocatedResult zf;
    LocatedResult zs;
    std::array<std::string, 10> ag_m{};  // 1–9 宫；0 未用
    int dgg = 0;
    int sgg = 0;
    int mg = 0;
    std::array<std::string, 12> tian_men{};  // 0–11 位
    std::array<std::string, 12> di_hu{};

    /// 九宫；键 1–9，中宫 5 为 nullopt（约定显式 null）。
    std::array<std::optional<PalaceResult>, 10> pals{};  // 1–9 宫；0 未用

    bool is_fu_all = false;
    bool is_y = false;
};

}  // namespace qimen
