// 阴盘奇门遁甲 · libqimen
// 宫内附加符号：地八神 / 人八神 / 玄女十六字诀
/// @file auxiliary.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

#include <array>
#include <string>

#include "qimen/model/chart_data.h"

namespace qimen::auxiliary {

/// 按值符宫与阴/阳遁推演地八神（9 宫数组，0-based 存储）。
std::array<std::string, 9> earth_deities(const ChartData& chart);
/// 按值使门与阴/阳遁推演人八神（9 宫数组）。
std::array<std::string, 9> human_deities(const ChartData& chart);
/// 玄女十二字环（按十二地支索引）。
std::array<std::string, 12> xuan_nv_ring(const ChartData& chart);
/// 玄女四维字（9 宫数组）。
std::array<std::string, 9> xuan_nv_corners(const ChartData& chart);

}  // namespace qimen::auxiliary
