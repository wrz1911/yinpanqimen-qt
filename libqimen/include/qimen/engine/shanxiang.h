// 阴盘奇门遁甲 · libqimen
// 山向排盘（按向角度；一次 13 张副盘）
/// @file shanxiang.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

// 山向入口。palaces/kong_palaces/expectations 均以 1–9 宫号索引，0 未用。

#include <array>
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
    bool is_men_po = false;  // 引擎恒为 false；界面门迫另算
};

/// 山向盘的渲染辅助值。
struct ShanXiangExpect {
    std::string shen;
    std::string tian;
    std::string di;
    std::string xing;
    std::string men;
};

/// 山向盘的一张副盘。
///
/// 下标约定：
/// - `palaces` / `expectations` 使用宫号 1–9；
/// - 下标 0 保留不用；
/// - 中宫 5 不参与山向八宫，默认空对象；
/// - `kong_palaces[g] == true` 表示该宫空亡。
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
    /// 九宫内容，下标 1–9；0 未用。
    std::array<ShanXiangPalace, 10> palaces{};
    /// 宫号 1–9 的空亡标记；0 未用。
    std::array<bool, 10> kong_palaces{};
    /// 九宫渲染辅助值，下标 1–9；0 未用。
    std::array<ShanXiangExpect, 10> expectations{};
};

/// 按向角度计算 13 张副盘（偏移 −30°…+30°，步长 5°）。
///
/// @param degree 向角度；函数内部按 0–359 归一化。
/// @param year 山向年份。
/// @return 13 张副盘；每张的 palaces/kong_palaces/expectations 用 1–9 下标。
std::vector<ShanXiangItem> compute_shanxiang(int degree, int year);

}  // namespace qimen
