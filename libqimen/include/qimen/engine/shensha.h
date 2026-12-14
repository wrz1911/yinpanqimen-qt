// 阴盘奇门遁甲 · libqimen
// 神煞判定
/// @file shensha.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "qimen/engine/bazi.h"

namespace qimen {

/// 六个槽位：0–3 四柱，4 大运，5 流年。
std::array<std::vector<std::string>, 6> compute_shensha(
    const std::vector<BaziPillar>& pillars, const std::string& gender,
    const std::optional<std::string>& yun_gz = std::nullopt,
    const std::optional<std::string>& ln_gz = std::nullopt);

}  // namespace qimen
