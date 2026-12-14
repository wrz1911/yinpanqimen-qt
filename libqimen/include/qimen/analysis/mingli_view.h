#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "qimen/engine/bazi.h"
#include "qimen/model/chart_data.h"

namespace qimen::analysis {

// 大运/流年视图：只含领域数据，不含颜色/字体/布局。
struct MingLiDayunYear {
    int year = 0;  ///< 年
    int age = 0;  ///< 年龄
    std::string gan_zhi;  ///< 干支
    std::vector<std::pair<std::string, std::string>> shen_sha;  ///< 神煞
};

struct MingLiDayunView {
    int visual_yun = 0;  // 0 = 小运；1..9 = 大运序号
    int small_years = 0;  ///< 小运起始年龄
    int first_dayun_year = 0;  ///< 首个大运起始年
    int selected_year = 0;  ///< 当前选中流年
    std::vector<DaYunItem> dayuns;  ///< 大运列表
    std::vector<MingLiDayunYear> years;  ///< 流年列表
};

struct MingLiMonthView {
    int show_year = 0;  ///< 显示年份
    int start_index = 0;  ///< 起始索引
    int selected_month = 0;  ///< 当前选中流月
    std::vector<LiuYueItem> months;  ///< 流月列表
};

struct MingLiDayView {
    int selected_day = 0;  ///< 当前选中流日
    std::vector<LiuRiItem> days;  ///< 流日列表
};

struct MingLiHourView {
    std::vector<LiuShiItem> hours;  ///< 流时列表
};

struct MingLiViewData {
    MingLiDayunView dayun;  ///< 大运视图
    std::optional<MingLiMonthView> month;  ///< 月
    std::optional<MingLiDayView> day;  ///< 日
    std::optional<MingLiHourView> hour;  ///< 时
    std::string qi_yun_note;  ///< 起运说明
};

// current_year 显式传入，领域层不依赖系统时钟。
/// 构建命理大运/流年/流月/流日/流时选择视图。
/// @param current_year 显式传入当前年，领域层不读取系统时钟。
MingLiViewData build_mingli_view(const ChartData& chart, int dayun, int year, int month,
                                 int day, int current_year);

}  // namespace qimen::analysis
