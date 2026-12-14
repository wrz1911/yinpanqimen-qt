// 阴盘奇门遁甲 · libqimen
// 排盘请求
/// @file chart_request.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

#include <optional>
#include <string>

#include "qimen/types.h"

namespace qimen {

/// 排盘请求。
struct ChartRequest {
    int year = 2000;  ///< 年
    int month = 1;  ///< 月
    int day = 1;  ///< 日
    int hour = 0;  ///< 时
    int minute = 0;  ///< 分
    PanType pan_type = PanType::Shi;  ///< 盘型

    /// 自选局数（0 = 自动）。
    int custom_ju = 0;

    /// 自选局阴阳（"阴"/"阳"）；nullopt 表示按局数推断。
    std::optional<std::string> custom_ju_yinyang;
};

}  // namespace qimen
