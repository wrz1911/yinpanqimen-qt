// 阴盘奇门遁甲 · libqimen
// 算法结果 → 界面契约（ChartDataFactory）
/// @file chart_data_factory.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

// 算法结果 -> 界面/外部数据契约。create_chart_data 失败返回 std::unexpected(error)；
// 数组下标和可选值见 docs/API-REFERENCE.md。

#include <expected>
#include <optional>
#include <string>

#include "qimen/model/chart_data.h"
#include "qimen/model/chart_result.h"
#include "qimen/types.h"

namespace qimen {

/// 排盘选项（界面收集，交给工厂）。
struct ChartDataOptions {
    CivilTime time;
    PanType pan_type = PanType::Shi;
    int custom_ju = 0;
    std::optional<std::string> custom_ju_yinyang;

    std::string gender = "乾造";
    std::optional<std::string> name;

    int degree = 0;
    int shanxiang_variant = 6;
    int shanxiang_year = 0;

    std::optional<std::string> yong_shen;
    std::string gui_ren = "阳贵";
    std::string shi_ke = "时家";
    std::string zi_ju = "自动";
    int jinkou_jiang_mode = 1;  // 1=交节，0=中气
    std::optional<std::string> nian_ming;

    /// 命理出生时间；未设置时退回 time（兼容旧调用）。
    std::optional<CivilTime> mingli_time;

    /// 当前年份（命理 CurYun 等使用；由应用层传入，测试可固定）。
    int now_year = 2026;
};

/// 排一盘并转成界面数据。
std::expected<ChartData, std::string> create_chart_data(const ChartDataOptions& options);

/// 算法结果 → 界面数据（时/刻/心路径；也可供穿壬/命理复用九宫）。
ChartData create_chart_data_from_result(const ChartResult& result,
                                        const ChartDataOptions& options);

/// 起一盘金口诀，并挂到 ChartData.jin_kou（UI 面板用）。
std::expected<ChartData, std::string> create_jinkou_panel(
    const ChartDataOptions& options, int yue_jiang_mode = 1,
    std::optional<int> difen = std::nullopt);

/// 解析算法层公历文本「2026年9月23日0时06分」→「2026-09-23 00:06:00」。
std::optional<std::string> parse_gongli(std::string_view gongli);

}  // namespace qimen
