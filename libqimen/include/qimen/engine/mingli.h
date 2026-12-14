// 阴盘奇门遁甲 · libqimen
// 命理奇门（九宫 + 八字 + 大运组合层）
#pragma once

#include <expected>
#include <map>
#include <optional>
#include <string>

#include "qimen/engine/bazi.h"
#include "qimen/model/chart_result.h"

namespace qimen {

struct MingLiRequest {
    int year = 2000;
    int month = 1;
    int day = 1;
    int hour = 0;
    int minute = 0;
    std::string gender = "男";
    std::string name = "未知";
    int now_year = 2026;
};

struct MingLiResult {
    std::optional<ChartResult> qr;
    std::optional<BaZiDaYunResult> bz;
    std::optional<BaziChart> bz_full;
    /// 四柱，键固定为 "nian" / "yue" / "ri" / "shi"。
    std::map<std::string, std::string> si_zhu;
    std::string gender;
    std::string sheng_xiao;
    std::string name;
    /// 四柱旬空，键与 si_zhu 相同。
    std::map<std::string, std::string> kong;
    std::string yue_jiang;
    std::string ju_label;
    std::string ring_kind = "none";
    int yun_idx = 0;
};

std::expected<MingLiResult, std::string> compute_mingli(const MingLiRequest& request);

/// 六十甲子某一柱的旬空（两位地支）。
std::string xun_kong_of(std::string_view gz);

}  // namespace qimen
