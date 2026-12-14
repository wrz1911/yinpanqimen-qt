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
    CivilTime time;  ///< 民用时间
    PanType pan_type = PanType::Shi;  ///< 盘型
    int custom_ju = 0;  ///< 自选局
    std::optional<std::string> custom_ju_yinyang;  ///< 自选局阴阳

    std::string gender = "乾造";  ///< 性别
    std::optional<std::string> name;  ///< 名称

    int degree = 0;  ///< 向角度
    int shanxiang_variant = 6;  ///< 山向副盘索引
    int shanxiang_year = 0;  ///< 山向年份

    std::optional<std::string> yong_shen;  ///< 用神
    std::string gui_ren = "自动";  ///< 贵人：自动（按昼夜）/ 阳贵 / 阴贵
    std::string shi_ke = "时家";  ///< 时/刻家
    std::string zi_ju = "自动";  ///< 自选局
    int jinkou_jiang_mode = 1;  // 1=交节，0=中气
    std::optional<std::string> nian_ming;  ///< 年命

    /// 命理出生时间；未设置时退回 time（兼容旧调用）。
    std::optional<CivilTime> mingli_time;

    /// 当前年份（命理 CurYun 等使用；由应用层传入，测试可固定）。
    int now_year = 2026;
};

/// 排一盘并转成界面/外部数据。
///
/// @param options 时间、盘型、视角/命理等选项。
/// @return 成功返回 ChartData；算法或时间失败返回错误文本。
/// @note 结果中的宫位数组是 0-based 存储，宫号访问请用 `operator[](int)`。
std::expected<ChartData, std::string> create_chart_data(const ChartDataOptions& options);

/// 算法结果 → 界面数据（时/刻/心路径；也可供穿壬/命理复用九宫）。
///
/// @param result 已成功计算的 ChartResult。
/// @param options 只影响展示/附加数据，不重新计算主盘。
ChartData create_chart_data_from_result(const ChartResult& result,
                                        const ChartDataOptions& options);

/// 起一盘金口诀，并挂到 ChartData.jin_kou（UI 面板用）。
///
/// @param options 时间与金口诀选项。
/// @param yue_jiang_mode 1=交节，0=中气。
/// @param difen 可选地分索引；`nullopt` 自动取。
/// @return 成功返回包含 `jin_kou` 的数据；主盘/时间失败返回错误。
std::expected<ChartData, std::string> create_jinkou_panel(
    const ChartDataOptions& options, int yue_jiang_mode = 1,
    std::optional<int> difen = std::nullopt);

/// 解析算法层公历文本「2026年9月23日0时06分」→「2026-09-23 00:06:00」。
/// @return 格式不符合时返回 nullopt；不抛异常。
std::optional<std::string> parse_gongli(std::string_view gongli);

}  // namespace qimen
