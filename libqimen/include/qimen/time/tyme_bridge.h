// 阴盘奇门遁甲 · libqimen
// tyme4cpp 桥：时间口径解析（公共头不暴露 tyme）
/// @file tyme_bridge.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

// 时间桥：输入民用时间，输出历法/四柱/节气上下文；失败返回 std::expected。

#include <expected>
#include <string>

#include "qimen/model/chart_request.h"
#include "qimen/types.h"

namespace qimen::time {

/// 时间解析结果。
struct SolarContext {
    CivilTime effective;  // 晚子时进位后的时间
    std::string gongli;   // 「2026年9月23日0时06分」
    std::string nongli;   // 「2026年八月十二日」（保留历史 bug；准确文本用 lunar_texts）

    std::string year_gz;  ///< 年柱干支
    std::string month_gz;  ///< 月柱干支
    std::string day_gz;  ///< 日柱干支
    std::string hour_gz;  ///< 时柱干支

    int year_index = 0;  ///< 年柱六十甲子序号（0–59）
    int hour_index = 0;  ///< 时柱六十甲子序号（0–59）
    int hour_branch_index = 0;  ///< 时支索引（0–11）

    int lunar_year = 0;  ///< 农历年
    int lunar_month = 0;  ///< 农历月
    int lunar_day = 0;  ///< 农历日
    bool is_leap = false;  ///< 是否闰月

    SolarTermIndex term_index = SolarTermIndex::WinterSolstice;  ///< 节气索引
    bool is_yin = false;  ///< 是否阴遁

    std::string yue_jiang;  ///< 月将
    int yue_jiang_index = 0;  ///< 月将索引
};

/// 解析排盘时间。
///
/// @param request 民用时间（本地北京时间口径）。
/// @return 历法/四柱/节气上下文；非法日期或范围返回错误文本。
/// @note 这是 libqimen 的公共时间解析入口；其他实现文件可包含 tyme，但不得把
///       tyme 类型暴露到公共头。
/// @note 默认按晚子时进位；穿壬请用 `resolve_chuanren_time`。
std::expected<SolarContext, std::string> resolve_time(const ChartRequest& request);

/// 穿壬时间上下文：**不做晚子时进位**，与主引擎刻意不同。
struct ChuanRenContext {
    CivilTime effective;  ///< 有效时间
    std::string gongli;   // 「2026年10月19日 19:47」
    std::string nongli;  ///< 农历文本（历史字段：十二月月名可能为空；准确文本用 lunar_texts）
    std::string year_gz;  ///< 年柱干支
    std::string month_gz;  ///< 月柱干支
    std::string day_gz;  ///< 日柱干支
    std::string hour_gz;  ///< 时柱干支
    std::string day_stem;  ///< 日干
    std::string day_branch;  ///< 日支
    std::string jieqi_short;  // 「小雪~大雪」
    int year_index = 0;  ///< 年柱六十甲子序号（0–59）
    int hour_index = 0;  ///< 时柱六十甲子序号（0–59）
    int day_stem_index = 0;  ///< 日干索引
    int day_branch_index = 0;  ///< 日支索引
    int hour_branch_index = 0;  ///< 时支索引（0–11）
    int lunar_year = 0;  ///< 农历年
    int lunar_month = 0;  ///< 农历月
    int lunar_day = 0;  ///< 农历日
    bool is_leap = false;  ///< 是否闰月
    SolarTermIndex term_index = SolarTermIndex::WinterSolstice;  ///< 节气索引
};

/// 穿壬专用时间解析；不推晚子时。
/// @return 失败返回 expected 错误，不返回空盘/空上下文。
std::expected<ChuanRenContext, std::string> resolve_chuanren_time(const ChartRequest& request);

/// 节气区间文本：「白露 9.7 22:41 ～ 秋分 9.23 08:05」。
std::string jie_qi_text(const CivilTime& time);

/// 农历简式：「八月十三」。
std::string lunar_short(const CivilTime& time);

/// 农历全式：「农历丙午年八月十三日」。
std::string lunar_full(const CivilTime& time);

/// 农历简式/全式一次计算，避免重复构造同一套 tyme 对象。
struct LunarTexts {
    std::string short_text;  ///< 农历简式
    std::string full_text;  ///< 农历全式
};
/// 一次解析返回农历简式与全式，避免工厂层重复构造历法对象。
LunarTexts lunar_texts(const CivilTime& time);


}  // namespace qimen::time
