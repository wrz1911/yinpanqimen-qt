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

/// 计算一盘奇门。
///
/// @param request 民用时间、盘型、自定义局等输入；盘型仅支持 PanType::Shi、
///   PanType::Ke、PanType::Xin。
/// @return 成功返回算法结果；其他盘型、非法输入或时间解析失败返回错误文本。
/// @note 不抛业务异常；即使输入错误也通过 expected 返回。山向/穿壬/命理分别用
///   compute_shanxiang/compute_chuanren/compute_mingli；统一分发用 create_chart_data。
std::expected<ChartResult, std::string> compute_chart(const ChartRequest& request);

}  // namespace qimen
