// 阴盘奇门遁甲 · libqimen
// 主盘引擎（时/刻/心）
/// @file chart_engine.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

// 排盘入口：输入无效或时间解析失败时返回 std::unexpected(error)。

#include <expected>
#include <string>

#include "qimen/model/chart_request.h"
#include "qimen/model/chart_result.h"

namespace qimen {

/// 排盘。输入非法/时间解析失败返回 nullopt。
std::expected<ChartResult, std::string> compute_chart(const ChartRequest& request);

}  // namespace qimen
