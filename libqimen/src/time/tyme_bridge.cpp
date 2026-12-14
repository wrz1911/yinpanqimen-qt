#include "qimen/time/tyme_bridge.h"

#include <cmath>
#include <cstdlib>
#include <format>
#include <sstream>  // tyme.h 使用 istringstream 却未自行包含
#include <string>

#include "qimen/constants/names.h"
#include "qimen/format.h"

#include "tyme/tyme.h"  // 仅在 .cpp 中包含，避免 using namespace std 污染公开头

namespace qimen::time {

namespace {

std::string make_gongli(const CivilTime& t) {
    return std::format("{}年{}月{}日{}时{:02}分", t.year, t.month, t.day, t.hour, t.minute);
}

std::string make_nongli(int lunar_year, int lunar_month, int lunar_day, bool is_leap,
                       bool with_day_suffix = true) {
    std::string out = std::format("{}年", lunar_year);
    if (is_leap) out += "闰";
    // ⚠️ 参考实现用 LunarMonthNames[lunarMonth % 12]：
    //     农历十二月（12）取到下标 0 的空串，输出「2025年十七日」。
    //     历史行为予以保留；界面另有 lunar_text。
    out += names::kLunarMonthNames[static_cast<std::size_t>(lunar_month % 12)];
    out += names::kLunarDayNames[static_cast<std::size_t>(lunar_day)];
    if (with_day_suffix) out += "日";
    return out;
}

}  // namespace

std::expected<SolarContext, std::string> resolve_time(const ChartRequest& request) {
    int cal_year = request.year;
    int cal_month = request.month;
    int cal_day = request.day;
    int cal_hour = request.hour;

    try {
        // ① 晚子时进位：只有 23 点进位，0 点不算。
        if (request.hour >= 23) {
            const auto next = tyme::SolarDay::from_ymd(request.year, request.month, request.day).next(1);
            cal_year = next.get_year();
            cal_month = next.get_month();
            cal_day = next.get_day();
            cal_hour = 0;
        }

        const auto solar =
            tyme::SolarTime::from_ymd_hms(cal_year, cal_month, cal_day, cal_hour, request.minute, 0);
        const auto sch = solar.get_sixty_cycle_hour();
        const auto lunar_hour = solar.get_lunar_hour();
        const auto lunar_day = lunar_hour.get_lunar_day();
        const auto lunar_month = lunar_day.get_lunar_month();

        const int month_with_leap = lunar_month.get_month_with_leap();
        const bool is_leap = month_with_leap < 0;

        const auto term = solar.get_term();
        const int term_index = (term.get_index() % 24 + 24) % 24;
        const bool is_yin = term_index >= 12;

        const int yue_jiang_index = term_index / 2;
        const int jiang = names::kSixHarmony[static_cast<std::size_t>(yue_jiang_index % 12)];

        SolarContext ctx;
        ctx.effective = CivilTime{cal_year, cal_month, cal_day, cal_hour, request.minute, 0};
        ctx.gongli = make_gongli(ctx.effective);
        ctx.nongli = make_nongli(lunar_month.get_lunar_year().get_year(), std::abs(month_with_leap),
                                 lunar_day.get_day(), is_leap);
        ctx.year_gz = sch.get_year().get_name();
        ctx.month_gz = sch.get_month().get_name();
        ctx.day_gz = sch.get_day().get_name();
        ctx.hour_gz = sch.get_sixty_cycle().get_name();
        ctx.year_index = sch.get_year().get_index();
        ctx.hour_index = sch.get_sixty_cycle().get_index();
        ctx.hour_branch_index = sch.get_sixty_cycle().get_earth_branch().get_index();
        ctx.lunar_year = lunar_month.get_lunar_year().get_year();
        ctx.lunar_month = std::abs(month_with_leap);
        ctx.lunar_day = lunar_day.get_day();
        ctx.is_leap = is_leap;
        ctx.term_index = term_index;
        ctx.is_yin = is_yin;
        ctx.yue_jiang = std::string(names::kEarthBranches[static_cast<std::size_t>(jiang)]);
        ctx.yue_jiang_index = jiang;
        return ctx;
    } catch (const std::exception& e) {
        return std::unexpected(std::string("时间解析失败: ") + e.what());
    } catch (...) {
        return std::unexpected(std::string("时间解析失败"));
    }
}

std::expected<ChuanRenContext, std::string> resolve_chuanren_time(const ChartRequest& request) {
    try {
        const auto solar = tyme::SolarTime::from_ymd_hms(request.year, request.month, request.day,
                                                        request.hour, request.minute, 0);
        const auto sch = solar.get_sixty_cycle_hour();
        const auto lunar_hour = solar.get_lunar_hour();
        const auto lunar_day = lunar_hour.get_lunar_day();
        const auto lunar_month = lunar_day.get_lunar_month();
        const int month_with_leap = lunar_month.get_month_with_leap();
        const bool is_leap = month_with_leap < 0;
        const auto solar_day = tyme::SolarDay::from_ymd(request.year, request.month, request.day);
        const auto term = solar_day.get_term();
        const int term_index = (term.get_index() % 24 + 24) % 24;

        const auto d_gz = sch.get_day();
        const auto h_gz = sch.get_sixty_cycle();
        const auto y_gz = sch.get_year();
        const auto m_gz = sch.get_month();

        ChuanRenContext ctx;
        ctx.effective = CivilTime{request.year, request.month, request.day, request.hour,
                                  request.minute, 0};
        ctx.gongli = std::format("{}年{}月{}日 {}:{:02}", request.year, request.month, request.day,
                                 request.hour, request.minute);
        ctx.nongli = make_nongli(lunar_month.get_lunar_year().get_year(),
                                 std::abs(month_with_leap), lunar_day.get_day(), is_leap, false);
        ctx.year_gz = y_gz.get_name();
        ctx.month_gz = m_gz.get_name();
        ctx.day_gz = d_gz.get_name();
        ctx.hour_gz = h_gz.get_name();
        ctx.day_stem = d_gz.get_heaven_stem().get_name();
        ctx.day_branch = d_gz.get_earth_branch().get_name();
        ctx.jieqi_short = std::string(term.get_name()) + "~" + std::string(term.next(1).get_name());
        ctx.year_index = y_gz.get_index();
        ctx.hour_index = h_gz.get_index();
        ctx.day_stem_index = d_gz.get_heaven_stem().get_index();
        ctx.day_branch_index = d_gz.get_earth_branch().get_index();
        ctx.hour_branch_index = h_gz.get_earth_branch().get_index();
        ctx.lunar_year = lunar_month.get_lunar_year().get_year();
        ctx.lunar_month = std::abs(month_with_leap);
        ctx.lunar_day = lunar_day.get_day();
        ctx.is_leap = is_leap;
        ctx.term_index = term_index;
        return ctx;
    } catch (const std::exception& e) {
        return std::unexpected(std::string("时间解析失败: ") + e.what());
    } catch (...) {
        return std::unexpected(std::string("时间解析失败"));
    }
}

std::string jie_qi_text(const CivilTime& time) {
    try {
        const auto st = tyme::SolarTime::from_ymd_hms(time.year, time.month, time.day, time.hour,
                                                      time.minute, 0);
        const auto term = st.get_term();
        const auto next = term.next(1);
        const auto a = term.get_julian_day().get_solar_time();
        const auto b = next.get_julian_day().get_solar_time();

        return std::format("{} {}.{} {:02}:{:02} ～ {} {}.{} {:02}:{:02}", term.get_name(),
                           a.get_month(), a.get_day(), a.get_hour(), a.get_minute(),
                           next.get_name(), b.get_month(), b.get_day(), b.get_hour(),
                           b.get_minute());
    } catch (...) {
        return {};
    }
}

std::string lunar_short(const CivilTime& time) {
    try {
        const auto lh = tyme::SolarTime::from_ymd_hms(time.year, time.month, time.day, time.hour,
                                                      time.minute, 0)
                            .get_lunar_hour();
        const auto ld = lh.get_lunar_day();
        const auto lm = ld.get_lunar_month();
        return std::string(lm.get_name()) + std::string(ld.get_name());
    } catch (...) {
        return {};
    }
}

std::string lunar_full(const CivilTime& time) {
    try {
        const auto lh = tyme::SolarTime::from_ymd_hms(time.year, time.month, time.day, time.hour,
                                                      time.minute, 0)
                            .get_lunar_hour();
        const auto ld = lh.get_lunar_day();
        const auto lm = ld.get_lunar_month();
        // LunarYear::get_name() 已是「农历丙午年」，不要再加「年」。
        return std::string(lm.get_lunar_year().get_name()) + std::string(lm.get_name()) +
               std::string(ld.get_name()) + "日";
    } catch (...) {
        return {};
    }
}

}  // namespace qimen::time
