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
    int year = 0;
    int age = 0;
    std::string gan_zhi;
    std::vector<std::pair<std::string, std::string>> shen_sha;
};

struct MingLiDayunView {
    int visual_yun = 0;  // 0 = 小运；1..9 = 大运序号
    int small_years = 0;
    int first_dayun_year = 0;
    int selected_year = 0;
    std::vector<DaYunItem> dayuns;
    std::vector<MingLiDayunYear> years;
};

struct MingLiMonthView {
    int show_year = 0;
    int start_index = 0;
    int selected_month = 0;
    std::vector<LiuYueItem> months;
};

struct MingLiDayView {
    int selected_day = 0;
    std::vector<LiuRiItem> days;
};

struct MingLiHourView {
    std::vector<LiuShiItem> hours;
};

struct MingLiViewData {
    MingLiDayunView dayun;
    std::optional<MingLiMonthView> month;
    std::optional<MingLiDayView> day;
    std::optional<MingLiHourView> hour;
    std::string qi_yun_note;
};

// current_year 显式传入，领域层不依赖系统时钟。
MingLiViewData build_mingli_view(const ChartData& chart, int dayun, int year, int month,
                                 int day, int current_year);

}  // namespace qimen::analysis
