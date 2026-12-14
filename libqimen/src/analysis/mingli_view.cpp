#include "qimen/analysis/mingli_view.h"

#include "qimen/constants/names.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string_view>

namespace qimen::analysis {
namespace {

std::string year_gz(int year) {
    const int index = ((year - 4) % 60 + 60) % 60;
    const auto gz = names::sixty_jia_zi()[static_cast<std::size_t>(index)];
    return std::string(gz);
}

std::string strip_tags(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    bool in_tag = false;
    for (char ch : text) {
        if (ch == '<') {
            in_tag = true;
        } else if (ch == '>') {
            in_tag = false;
        } else if (!in_tag) {
            out.push_back(ch);
        }
    }
    return out;
}

void parse_birth_date(const ChartData& chart, int& month, int& day) {
    const std::string& text =
        chart.effective_solar_text.empty() ? chart.solar_text : chart.effective_solar_text;
    int y = 0;
    int mo = 0;
    int d = 0;
    if (std::sscanf(text.c_str(), "%d-%d-%d", &y, &mo, &d) == 3) {
        month = mo;
        day = d;
    }
}

}  // namespace

MingLiViewData build_mingli_view(const ChartData& chart, int dayun, int year, int month,
                                 int day, int current_year) {
    MingLiViewData view;
    if (!chart.ming_li) return view;
    const auto& data = *chart.ming_li;

    const int birth_year = data.birth_year > 0 ? data.birth_year : current_year;
    int birth_month = 0;
    int birth_day = 0;
    parse_birth_date(chart, birth_month, birth_day);

    // ── 大运/流年选择 ─────────────────────────────────────
    auto& dy = view.dayun;
    dy.dayuns = data.da_yun;
    dy.first_dayun_year = data.da_yun.empty() ? birth_year + 10
                                               : data.da_yun.front().start_year;
    dy.small_years = std::clamp(dy.first_dayun_year - birth_year + 1, 0, 10);

    int visual_yun = dayun;
    if (visual_yun < 0 && !data.da_yun.empty() && current_year >= dy.first_dayun_year) {
        for (int i = 0; i < static_cast<int>(data.da_yun.size()); ++i) {
            const auto& item = data.da_yun[static_cast<std::size_t>(i)];
            if (current_year >= item.start_year && current_year < item.start_year + 10) {
                visual_yun = i + 1;
                break;
            }
        }
    }
    dy.visual_yun = std::clamp(visual_yun < 0 ? 0 : visual_yun, 0, 9);
    const bool is_small = dy.visual_yun == 0;

    if (is_small) {
        for (int i = 0; i < dy.small_years; ++i) {
            const int target_year = birth_year + i;
            const LiuNianItem* found = nullptr;
            for (const auto& ln : data.liu_nian) {
                if (ln.year == target_year) {
                    found = &ln;
                    break;
                }
            }
            MingLiDayunYear item;
            item.year = target_year;
            item.age = i + 1;
            if (found) {
                item.gan_zhi = found->gan_zhi;
                item.shen_sha = found->shen_sha;
            } else {
                item.gan_zhi = year_gz(target_year);
            }
            dy.years.push_back(std::move(item));
        }
    } else {
        const int index = dy.visual_yun - 1;
        if (index >= 0 && index < static_cast<int>(data.da_yun.size())) {
            const auto& da_yun = data.da_yun[static_cast<std::size_t>(index)];
            for (const auto& ln : data.liu_nian) {
                if (ln.year >= da_yun.start_year && ln.year < da_yun.start_year + 10) {
                    MingLiDayunYear item;
                    item.year = ln.year;
                    item.age = std::max(1, ln.year - birth_year + 1);
                    item.gan_zhi = ln.gan_zhi;
                    item.shen_sha = ln.shen_sha;
                    dy.years.push_back(std::move(item));
                }
            }
        }
    }

    dy.selected_year = year > 0 ? year : current_year;
    if (!dy.years.empty() && (dy.selected_year < dy.years.front().year ||
                              dy.selected_year > dy.years.back().year)) {
        dy.selected_year = dy.years.front().year;
    }

    // ── 流月 ──────────────────────────────────────────────
    int show_year = year;
    if (show_year <= 0) {
        show_year = current_year;
        if (dy.visual_yun == 0) {
            const int end_year = birth_year + std::max(0, dy.small_years - 1);
            show_year = (current_year >= birth_year && current_year <= end_year) ? current_year
                                                                                : birth_year;
        } else {
            const int index = dy.visual_yun - 1;
            if (index >= 0 && index < static_cast<int>(data.da_yun.size())) {
                const int start = data.da_yun[static_cast<std::size_t>(index)].start_year;
                show_year = std::clamp(show_year, start, start + 9);
            }
        }
    }

    if (const auto months = compute_liu_yue(show_year)) {
        MingLiMonthView month_view;
        month_view.show_year = show_year;
        month_view.selected_month = month;
        if (show_year == birth_year && birth_month > 0) {
            const int birth_md = birth_month * 100 + birth_day;
            for (int i = 0; i < static_cast<int>(months->size()); ++i) {
                const auto& item = (*months)[static_cast<std::size_t>(i)];
                const int jie_md = item.jie_m * 100 + item.jie_d;
                if (jie_md > birth_md) {
                    month_view.start_index = std::max(0, i - 1);
                    break;
                }
                month_view.start_index = i;
            }
        }
        for (int i = month_view.start_index; i < static_cast<int>(months->size()); ++i) {
            month_view.months.push_back((*months)[static_cast<std::size_t>(i)]);
        }
        view.month = std::move(month_view);
    }

    // ── 流日/流时 ─────────────────────────────────────────
    if (month > 0 && year > 0) {
        std::string month_gz;
        if (const auto months = compute_liu_yue(year)) {
            for (const auto& item : *months) {
                if (item.solar_m == month) month_gz = item.gz;
            }
        }
        if (const auto days = compute_liu_ri(year, month, month_gz)) {
            MingLiDayView day_view;
            day_view.selected_day = day;
            day_view.days = *days;
            view.day = std::move(day_view);
        }
        if (const auto hours = compute_liu_shi(year, month, day)) {
            MingLiHourView hour_view;
            hour_view.hours = *hours;
            view.hour = std::move(hour_view);
        }
    }

    view.qi_yun_note = strip_tags(data.qi_yun_desc);
    return view;
}

}  // namespace qimen::analysis
