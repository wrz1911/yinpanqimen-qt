// 天文验收导出器：把 libqimen 使用的 tyme 日历结果导出为稳定文本，供 Python 对拍。
// 仅供开发验收，不进入应用运行时。
#include <cstdio>
#include <string>

#include "tyme/tyme.h"

int main() {
    // 节气：1900–2052，北京时间，精确到秒。
    for (int year = 1900; year <= 2053; ++year) {
        for (int index = 0; index < 24; ++index) {
            const auto term = tyme::SolarTerm::from_index(year, index);
            const auto time = term.get_julian_day().get_solar_time();
            std::printf("TERM,%d,%d,%04d-%02d-%02d,%02d:%02d:%02d,%s\n", year, index,
                        time.get_year(), time.get_month(), time.get_day(), time.get_hour(),
                        time.get_minute(), time.get_second(), term.get_name().c_str());
        }
    }

    // 公历日 → 农历日/干支日/节气：1901–2100。
    auto day = tyme::SolarDay::from_ymd(1901, 1, 1);
    const auto end = tyme::SolarDay::from_ymd(2101, 1, 1);
    while (day.is_before(end)) {
        const auto lunar = day.get_lunar_day();
        const int month_raw = lunar.get_month();
        const int month = month_raw < 0 ? -month_raw : month_raw;
        const int lunar_year = lunar.get_year();
        const int lunar_day = lunar.get_day();
        const bool leap = month_raw < 0;
        const auto ganzhi = day.get_sixty_cycle_day().get_sixty_cycle().get_name();
        const auto term = day.get_term();
        std::printf("DAY,%04d-%02d-%02d,%d,%d,%d,%d,%s,%d,%s\n", day.get_year(), day.get_month(),
                    day.get_day(), lunar_year, month, lunar_day, leap ? 1 : 0, ganzhi.c_str(),
                    term.get_index(), term.get_name().c_str());
        day = day.next(1);
    }
    return 0;
}
