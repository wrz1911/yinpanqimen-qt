// 阴盘奇门遁甲 · libqimen
// 山向排盘（按向角度；一次 13 张副盘）
#pragma once

#include <map>
#include <string>
#include <vector>

namespace qimen {

/// 山向盘的一宫。
struct ShanXiangPalace {
    std::string shen;
    std::string tian;
    std::string di;
    std::string xing;
    std::string men;
    std::string an_gan;
    bool is_men_po = false;  // 参考基准恒 false；界面门迫另算
};

/// 山向盘的渲染辅助值。
struct ShanXiangExpect {
    std::string shen;
    std::string tian;
    std::string di;
    std::string xing;
    std::string men;
};

/// 13 张副盘中的一张。
struct ShanXiangItem {
    int deg = 0;
    int deg_start = 0;
    int deg_end = 0;
    std::string sx_name;
    std::string sx_year_gan;
    std::string sx_year_zhi;
    std::string sx_shi_zhu;
    std::vector<std::string> sx_shi_zhu_parts;
    std::string ju_label;
    std::string xun_shou_gz;
    std::string kong_wang_str;
    std::string ma_str;
    int ma_gong = 0;
    std::string ma_pos_id;
    std::string zhi_fu;
    std::string zhi_shi;
    std::string sx_hq;
    std::map<std::string, ShanXiangPalace> pals_t;  // gong1…gong9
    std::map<std::string, bool> kong_gongs_t;       // 宫号字符串 → true
    std::map<int, ShanXiangExpect> exp;             // _exp
};

/// 按向角度计算 13 张副盘（偏移 −30°…+30°，步长 5°）。
std::vector<ShanXiangItem> compute_shanxiang(int degree, int year);

}  // namespace qimen
