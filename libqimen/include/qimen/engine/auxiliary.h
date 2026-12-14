// 阴盘奇门遁甲 · libqimen
// 宫内附加符号：地八神 / 人八神 / 玄女十六字诀
/// @file auxiliary.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

#include <array>
#include <string>

#include "qimen/model/chart_data.h"

namespace qimen::auxiliary {

std::array<std::string, 9> earth_deities(const ChartData& chart);
std::array<std::string, 9> human_deities(const ChartData& chart);
std::array<std::string, 12> xuan_nv_ring(const ChartData& chart);
std::array<std::string, 9> xuan_nv_corners(const ChartData& chart);

}  // namespace qimen::auxiliary
