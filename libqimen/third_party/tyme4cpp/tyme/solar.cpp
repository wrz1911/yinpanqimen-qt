#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <map>
#include <numbers>
#include <optional>
#include <regex>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include "tyme.h"
#include "internal/calendar_helpers.h"
#include "internal/cache.h"

namespace tyme {

    const std::vector<std::string> SolarTerm::NAMES = {
        "冬至", "小寒", "大寒", "立春", "雨水", "惊蛰", "春分", "清明", "谷雨", "立夏", "小满", "芒种", "夏至", "小暑", "大暑", "立秋", "处暑", "白露", "秋分", "寒露", "霜降", "立冬", "小雪", "大雪"
    };

    void SolarTerm::init_by_year(const int y, const int offset) {
        if (table_year(y)) {
            year = y;
            cursory_julian_day = calendar_table::kTerms[table_row(y)].cursory[static_cast<std::size_t>(offset)];
            return;
        }
        const int key = term_key(y, offset);
        if (const auto it = detail::calendar_cache().term_cursory.find(key); it != detail::calendar_cache().term_cursory.end()) {
            year = y;
            cursory_julian_day = it->second;
            return;
        }
        const double jd = std::floor((y - 2000) * 365.2422 + 180);
        // 355是2000.12冬至，得到较靠近jd的冬至估计值
        double w = std::floor((jd - 355 + 183) / 365.2422) * 365.2422 + 355;
        if (util::ShouXingUtil::calc_qi(w) > jd) {
            w -= 365.2422;
        }
        this->year = y;
        cursory_julian_day = util::ShouXingUtil::calc_qi(w + 15.2184 * offset);
        detail::cache_put(detail::calendar_cache().term_cursory, key, cursory_julian_day);
    }

    SolarTerm SolarTerm::from_index(const int year, const int index) {
        return SolarTerm(year, index);
    }

    SolarTerm SolarTerm::from_name(const int year, const std::string &name) {
        return SolarTerm(year, name);
    }

    SolarTerm SolarTerm::next(const int n) const {
        const int size = get_size();
        const int i = index + n;
        return from_index((year * size + i) / size, index_of(i));
    }

    bool SolarTerm::is_jie() const {
        return index % 2 == 1;
    }

    bool SolarTerm::is_qi() const {
        return index % 2 == 0;
    }

    JulianDay SolarTerm::get_julian_day() const {
        if (table_year(year)) {
            return JulianDay::from_julian_day(
                calendar_table::kTerms[table_row(year)].accurate[static_cast<std::size_t>(index)]);
        }
        const int key = term_key(year, index);
        if (const auto it = detail::calendar_cache().term_julian.find(key); it != detail::calendar_cache().term_julian.end()) {
            return JulianDay::from_julian_day(it->second + JulianDay::J2000);
        }
        const double jd = util::ShouXingUtil::qi_accurate2(cursory_julian_day);
        detail::cache_put(detail::calendar_cache().term_julian, key, jd);
        return JulianDay::from_julian_day(jd + JulianDay::J2000);
    }

    SolarDay SolarTerm::get_solar_day() const {
        return JulianDay::from_julian_day(cursory_julian_day + JulianDay::J2000).get_solar_day();
    }

    int SolarTerm::get_year() const {
        return year;
    }

    double SolarTerm::get_cursory_julian_day() const {
        return cursory_julian_day;
    }

    SolarTerm SolarTermDay::get_solar_term() const {
        return solar_term;
    }

    int SolarTermDay::get_day_index() const {
        return day_index;
    }

    std::string SolarTermDay::get_name() const {
        return solar_term.get_name();
    }

    std::string SolarTermDay::to_string() const {
        return solar_term.to_string() + "第" + std::to_string(day_index + 1) + "天";
    }

    void SolarYear::validate(const int year) {
        validate_range(year, 1, 9999, "solar year");
    }

    SolarYear SolarYear::from_year(const int year) {
        return SolarYear(year);
    }

    int SolarYear::get_day_count() const {
        if (1582 == year) {
            return 355;
        }
        if (is_leap()) {
            return 366;
        }
        return 365;
    }

    bool SolarYear::is_leap() const {
        if (year < 1600) {
            return year % 4 == 0;
        }
        return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    }

    std::string SolarYear::get_name() const {
        return std::to_string(year) + "年";
    }

    SolarYear SolarYear::next(const int n) const {
        return from_year(year + n);
    }

    std::vector<SolarMonth> SolarYear::get_months() const {
        auto l = std::vector<SolarMonth>();
        for (int i = 1; i < 13; i++) {
            l.push_back(SolarMonth::from_ym(year, i));
        }
        return l;
    }

    std::vector<SolarSeason> SolarYear::get_seasons() const {
        auto l = std::vector<SolarSeason>();
        for (int i = 0; i < 4; i++) {
            l.push_back(SolarSeason::from_index(year, i));
        }
        return l;
    }

    std::vector<SolarHalfYear> SolarYear::get_half_years() const {
        auto l = std::vector<SolarHalfYear>();
        for (int i = 0; i < 2; i++) {
            l.push_back(SolarHalfYear::from_index(year, i));
        }
        return l;
    }

    const std::vector<std::string> SolarHalfYear::NAMES = {
        "上半年", "下半年"
    };

    void SolarHalfYear::validate(const int year, const int index) {
        validate_range(index, 0, 1, "solar half year index");
        SolarYear::validate(year);
    }

    SolarHalfYear SolarHalfYear::from_index(const int year, const int index) {
        return SolarHalfYear(year, index);
    }

    SolarYear SolarHalfYear::get_solar_year() const {
        return SolarYear::from_year(year);
    }

    int SolarHalfYear::get_index() const {
        return index;
    }

    std::string SolarHalfYear::get_name() const {
        return NAMES[index];
    }

    std::string SolarHalfYear::to_string() const {
        return get_solar_year().to_string() + get_name();
    }

    SolarHalfYear SolarHalfYear::next(const int n) const {
        const int i = index + n;
        return from_index((year * 2 + i) / 2, index_of(i, 2));
    }

    std::vector<SolarSeason> SolarHalfYear::get_seasons() const {
        auto l = std::vector<SolarSeason>();
        for (int i = 0; i < 2; i++) {
            l.push_back(SolarSeason::from_index(year, index * 2 + i));
        }
        return l;
    }

    std::vector<SolarMonth> SolarHalfYear::get_months() const {
        auto l = std::vector<SolarMonth>();
        for (int i = 1; i < 7; i++) {
            l.push_back(SolarMonth::from_ym(year, index * 6 + i));
        }
        return l;
    }

    const std::vector<std::string> SolarSeason::NAMES = {
        "一季度", "二季度", "三季度", "四季度"
    };

    void SolarSeason::validate(const int year, const int index) {
        validate_range(index, 0, 3, "solar season index");
        SolarYear::validate(year);
    }

    SolarSeason SolarSeason::from_index(const int year, const int index) {
        return SolarSeason(year, index);
    }

    SolarYear SolarSeason::get_solar_year() const {
        return SolarYear::from_year(year);
    }

    int SolarSeason::get_index() const {
        return index;
    }

    std::string SolarSeason::get_name() const {
        return NAMES[index];
    }

    std::string SolarSeason::to_string() const {
        return get_solar_year().to_string() + get_name();
    }

    SolarSeason SolarSeason::next(const int n) const {
        const int i = index + n;
        return from_index((year * 4 + i) / 4, index_of(i, 4));
    }

    std::vector<SolarMonth> SolarSeason::get_months() const {
        auto l = std::vector<SolarMonth>();
        for (int i = 1; i < 4; i++) {
            l.push_back(SolarMonth::from_ym(year, index * 3 + i));
        }
        return l;
    }

    const std::vector<std::string> SolarMonth::NAMES = {
        "1月", "2月", "3月", "4月", "5月", "6月", "7月", "8月", "9月", "10月", "11月", "12月"
    };

    const int SolarMonth::DAYS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    void SolarMonth::validate(const int year, const int month) {
        validate_range(month, 1, 12, "solar month");
        SolarYear::validate(year);
    }

    SolarMonth SolarMonth::from_ym(const int year, const int month) {
        return SolarMonth(year, month);
    }

    SolarYear SolarMonth::get_solar_year() const {
        return SolarYear::from_year(year);
    }

    int SolarMonth::get_day_count() const {
        if (1582 == year && 10 == month) {
            return 21;
        }
        int d = DAYS[get_index_in_year()];
        //公历闰年2月多一天
        if (2 == month && get_solar_year().is_leap()) {
            d++;
        }
        return d;
    }

    int SolarMonth::get_index_in_year() const {
        return month - 1;
    }

    SolarSeason SolarMonth::get_season() const {
        return SolarSeason::from_index(year, get_index_in_year() / 3);
    }

    int SolarMonth::get_week_count(const int start) const {
        return static_cast<int>(std::ceil((index_of(SolarDay::from_ymd(year, month, 1).get_week().get_index() - start, 7) + get_day_count()) / 7.0));
    }

    std::string SolarMonth::get_name() const {
        return NAMES[get_index_in_year()];
    }

    std::string SolarMonth::to_string() const {
        return get_solar_year().to_string() + get_name();
    }

    SolarMonth SolarMonth::next(const int n) const {
        const int i = month - 1 + n;
        return from_ym((year * 12 + i) / 12, index_of(i, 12) + 1);
    }

    std::vector<SolarWeek> SolarMonth::get_weeks(const int start) const {
        const int size = get_week_count(start);
        auto l = std::vector<SolarWeek>();
        for (int i = 0; i < size; i++) {
            l.push_back(SolarWeek::from_ym(year, month, i, start));
        }
        return l;
    }

    std::vector<SolarDay> SolarMonth::get_days() const {
        const int size = get_day_count();
        auto l = std::vector<SolarDay>();
        for (int i = 1; i <= size; i++) {
            l.push_back(SolarDay::from_ymd(year, month, i));
        }
        return l;
    }

    SolarDay SolarMonth::get_first_day() const {
        return SolarDay::from_ymd(year, month, 1);
    }

    void SolarWeek::validate(const int year, const int month, const int index, const int start) {
        WeekUnit::validate(index, start);
        if (const SolarMonth m = SolarMonth::from_ym(year, month); index >= m.get_week_count(start)) {
            throw std::invalid_argument("illegal solar week index: " + std::to_string(index) + " in month: " + m.to_string());
        }
    }

    SolarWeek SolarWeek::from_ym(const int year, const int month, const int index, const int start) {
        return SolarWeek(year, month, index, start);
    }

    SolarMonth SolarWeek::get_solar_month() const {
        return SolarMonth::from_ym(year, month);
    }

    int SolarWeek::get_index_in_year() const {
        int i = 0;
        const SolarDay first_day = get_first_day();
        // 今年第1周
        SolarWeek w = from_ym(year, 1, 0, start);
        while (!w.get_first_day().equals(first_day)) {
            w = w.next(1);
            i++;
        }
        return i;
    }

    std::string SolarWeek::get_name() const {
        return NAMES[index];
    }

    std::string SolarWeek::to_string() const {
        return get_solar_month().to_string() + get_name();
    }

    SolarWeek SolarWeek::next(const int n) const {
        int d = index + n;
        SolarMonth m = get_solar_month();
        if (n > 0) {
            int week_count = m.get_week_count(start);
            while (d >= week_count) {
                d -= week_count;
                m = m.next(1);
                if (m.get_first_day().get_week().get_index() != start) {
                    d += 1;
                }
                week_count = m.get_week_count(start);
            }
        } else if (n < 0) {
            while (d < 0) {
                if (m.get_first_day().get_week().get_index() != start) {
                    d -= 1;
                }
                m = m.next(-1);
                d += m.get_week_count(start);
            }
        }
        return from_ym(m.get_year(), m.get_month(), d, start);
    }

    SolarDay SolarWeek::get_first_day() const {
        const SolarDay first_day = SolarDay::from_ymd(year, month, 1);
        return first_day.next(index * 7 - index_of(first_day.get_week().get_index() - start, 7));
    }

    std::vector<SolarDay> SolarWeek::get_days() const {
        auto l = std::vector<SolarDay>();
        const SolarDay d = get_first_day();
        l.push_back(d);
        for (int i = 1; i < 7; i++) {
            l.push_back(d.next(i));
        }
        return l;
    }

    bool SolarWeek::equals(const SolarWeek &other) const {
        return get_first_day().equals(other.get_first_day());
    }

    const std::vector<std::string> SolarDay::NAMES = {
        "1日", "2日", "3日", "4日", "5日", "6日", "7日", "8日", "9日", "10日", "11日", "12日", "13日", "14日", "15日", "16日", "17日", "18日", "19日", "20日", "21日", "22日", "23日", "24日", "25日", "26日", "27日", "28日", "29日", "30日", "31日"
    };

    void SolarDay::validate(const int year, const int month, const int day) {
        bool illegal = day < 1;
        if (!illegal) {
            if (year == 1582 && month == 10) {
                illegal = (day > 4 && day < 15) || day > 31;
            } else {
                illegal = day > SolarMonth::from_ym(year, month).get_day_count();
            }
        }
        if (illegal) {
            throw std::invalid_argument("illegal solar day: " + std::to_string(year) + "-" + std::to_string(month) + "-" + std::to_string(day));
        }
    }

    SolarDay SolarDay::from_ymd(const int year, const int month, const int day) {
        return SolarDay(year, month, day);
    }

    SolarMonth SolarDay::get_solar_month() const {
        return SolarMonth::from_ym(year, month);
    }

    Week SolarDay::get_week() const {
        return get_julian_day().get_week();
    }

    Constellation SolarDay::get_constellation() const {
        const int days[] = {19, 18, 20, 19, 20, 21, 22, 22, 22, 23, 22, 21};
        const int m = month - 1;
        const int offset = day > days[m] ? 1 : 0;
        return Constellation::from_index(9 + m + offset);
    }

    std::string SolarDay::get_name() const {
        return NAMES[day - 1];
    }

    std::string SolarDay::to_string() const {
        return get_solar_month().to_string() + get_name();
    }

    JulianDay SolarDay::get_julian_day() const {
        return JulianDay::from_ymd_hms(year, month, day, 0, 0, 0);
    }

    SolarDay SolarDay::next(const int n) const {
        return get_julian_day().next(n).get_solar_day();
    }

    bool SolarDay::is_before(const SolarDay &other) const {
        return std::tie(year, month, day) < std::tie(other.year, other.month, other.day);
    }

    bool SolarDay::is_after(const SolarDay &other) const {
        return std::tie(year, month, day) > std::tie(other.year, other.month, other.day);
    }

    SolarTerm SolarDay::get_term() const {
        return get_term_day().get_solar_term();
    }

    SolarTermDay SolarDay::get_term_day() const {
        const int key = date_key(year, month, day);
        if (const auto it = detail::calendar_cache().term_day.find(key); it != detail::calendar_cache().term_day.end()) {
            return it->second;
        }
        int y = year;
        int i = month * 2;
        if (i == 24) {
            y += 1;
            i = 0;
        }
        SolarTerm term = SolarTerm::from_index(y, i + 1);
        SolarDay d = term.get_solar_day();
        while (is_before(d)) {
            term = term.next(-1);
            d = term.get_solar_day();
        }
        SolarTermDay result(term, subtract(d));
        detail::cache_put(detail::calendar_cache().term_day, key, result);
        return result;
    }

    SolarWeek SolarDay::get_solar_week(const int start) const {
        return SolarWeek::from_ym(year, month, static_cast<int>(std::ceil((day + from_ymd(year, month, 1).get_week().next(-start).get_index()) / 7.0)) - 1, start);
    }

    Phenology SolarDay::get_phenology() const {
        return get_phenology_day().get_phenology();
    }

    PhenologyDay SolarDay::get_phenology_day() const {
        const SolarTermDay d = get_term_day();
        const int day_index = d.get_day_index();
        int index = day_index / 5;
        if (index > 2) {
            index = 2;
        }
        const SolarTerm term = d.get_solar_term();
        return PhenologyDay(Phenology::from_index(term.get_year(), term.get_index() * 3 + index), day_index - index * 5);
    }

    std::optional<DogDay> SolarDay::get_dog_day() const {
        // 初伏，夏至后第3个庚日
        const SolarDay d0 = Event::builder().term_heaven_stem(12, 6, 20).build().get_solar_day(year).value();
        // 中伏，夏至后第4个庚日
        const SolarDay d1 = Event::builder().term_heaven_stem(12, 6, 30).build().get_solar_day(year).value();
        // 末伏，立秋后第1个庚日
        const SolarDay d2 = Event::builder().term_heaven_stem(15, 6, 0).build().get_solar_day(year).value();
        if (is_before(d0) || is_after(d2.next(9))) {
            return std::nullopt;
        }
        if (!is_before(d2)) {
            return DogDay(Dog::from_index(2), subtract(d2));
        }
        return is_before(d1) ? DogDay(Dog::from_index(0), subtract(d0)) : DogDay(Dog::from_index(1), subtract(d1));
    }

    std::optional<NineDay> SolarDay::get_nine_day() const {
        SolarDay start = SolarTerm::from_index(year + 1, 0).get_solar_day();
        if (is_before(start)) {
            start = SolarTerm::from_index(year, 0).get_solar_day();
        }
        if (const SolarDay end = start.next(81); is_before(start) || !is_before(end)) {
            return std::nullopt;
        }
        const int days = subtract(start);
        return NineDay(Nine::from_index(days / 9), days % 9);
    }

    std::optional<PlumRainDay> SolarDay::get_plum_rain_day() const {
        // 入梅，芒种后第1个丙日
        const SolarDay start = Event::builder().term_heaven_stem(11, 2, 0).build().get_solar_day(year).value();
        // 出梅，小暑后第1个未日
        const SolarDay end = Event::builder().term_earth_branch(13, 7, 0).build().get_solar_day(year).value();
        if (is_before(start) || is_after(end)) {
            return std::nullopt;
        }
        return equals(end) ? PlumRainDay(PlumRain::from_index(1), 0) : PlumRainDay(PlumRain::from_index(0), subtract(start));
    }

    HideHeavenStemDay SolarDay::get_hide_heaven_stem_day() const {
        SolarTerm term = get_term();
        if (term.is_qi()) {
            term = term.next(-1);
        }
        int day_index = subtract(term.get_solar_day());
        const int start_index = (term.get_index() - 1) * 3;
        std::string data = "93705542220504xx1513904541632524533533105544806564xx7573304542018584xx95";
        data = data.substr(start_index, 6);
        int days = 0;
        int heaven_stem_index = 0;
        int type_index = 0;
        while (type_index < 3) {
            const int i = type_index * 2;
            std::string d = data.substr(i, 1);
            int count = 0;
            if (d != "x") {
                const int day_counts[] = {3, 5, 7, 9, 10, 30};
                heaven_stem_index = std::stoi(d);
                count = day_counts[std::stoi(data.substr(i + 1, 1))];
                days += count;
            }
            if (day_index <= days) {
                day_index -= days - count;
                break;
            }
            type_index++;
        }
        HideHeavenStemType type;
        switch (type_index) {
            case 1:
                type = HideHeavenStemType::MIDDLE;
                break;
            case 2:
                type = HideHeavenStemType::MAIN;
                break;
            default:
                type = HideHeavenStemType::RESIDUAL;
        }
        return HideHeavenStemDay(HideHeavenStem(heaven_stem_index, type), day_index);
    }

    int SolarDay::get_index_in_year() const {
        return subtract(from_ymd(year, 1, 1));
    }

    int SolarDay::subtract(const SolarDay &other) const {
        return static_cast<int>(get_julian_day().subtract(other.get_julian_day()));
    }

    bool SolarDay::equals(const SolarDay &other) const {
        return to_string() == other.to_string();
    }

    LunarDay SolarDay::get_lunar_day() const {
        LunarMonth m = LunarMonth::from_ym(year, month);
        int days = subtract(m.get_first_julian_day().get_solar_day());
        while (days < 0) {
            m = m.next(-1);
            days += m.get_day_count();
        }
        return LunarDay::from_ymd(m.get_year(), m.get_month_with_leap(), days + 1);
    }

    SixtyCycleDay SolarDay::get_sixty_cycle_day() const {
        return SixtyCycleDay::from_solar_day(*this);
    }

    RabByungDay SolarDay::get_rab_byung_day() const {
        return RabByungDay::from_solar_day(*this);
    }

    std::optional<SolarFestival> SolarDay::get_festival() const {
        return SolarFestival::from_ymd(year, month, day);
    }

    PhaseDay SolarDay::get_phase_day() const {
        const LunarMonth m = get_lunar_day().get_lunar_month().next(1);
        Phase p = Phase::from_index(m.get_year(), m.get_month_with_leap(), 0);
        SolarDay d = p.get_solar_day();
        while (d.is_after(*this)) {
            p = p.next(-1);
            d = p.get_solar_day();
        }
        return PhaseDay(p, subtract(d));
    }

    Phase SolarDay::get_phase() const {
        return get_phase_day().get_phase();
    }

    NineStar SolarDay::get_nine_star() const {
        const int y = get_year();
        const SolarDay winter_solstice = SolarTerm::from_index(y, 0).get_solar_day();
        const SolarDay summer_solstice = SolarTerm::from_index(y, 12).get_solar_day();
        const SolarDay next_winter_solstice =SolarTerm::from_index(y + 1, 0).get_solar_day();
        // 距冬至最近的甲子日
        const SolarDay w = winter_solstice.next(winter_solstice.get_lunar_day().get_sixty_cycle().steps_close_to(0));
        // 距夏至最近的甲子日
        const SolarDay s = summer_solstice.next(summer_solstice.get_lunar_day().get_sixty_cycle().steps_close_to(0));
        // 距下个冬至最近的甲子日
        const SolarDay n = next_winter_solstice.next(next_winter_solstice.get_lunar_day().get_sixty_cycle().steps_close_to(0));
        // 43210012345678876543210012345
        //      w        s        n
        //     冬至     夏至      冬至
        if (is_before(w)) {
            return NineStar::from_index(w.subtract(*this) - 1);
        }
        if (is_before(s)) {
            return NineStar::from_index(subtract(w));
        }
        return NineStar::from_index(is_before(n) ? n.subtract(*this) - 1 : subtract(n));
    }

    HijriDay SolarDay::get_hijri_day() const {
        int d = subtract(SolarDay::from_ymd(622, 7, 16));
        const int z = floor_div(d, 10631);
        d -= z * 10631;
        const int y = static_cast<int>(std::floor((d + 0.5) / 354.366));
        d -= static_cast<int>(std::floor(y * 354.366 + 0.5));
        const int m = static_cast<int>(std::floor((d + 0.11) / 29.51));
        d -= static_cast<int>(std::floor(m * 29.5 + 0.5));
        return HijriDay::from_ymd(z * 30 + y + 1, m + 1, d + 1);
    }

    SolarTime &SolarTime::operator=(const SolarTime &other) {
        year = other.year;
        month = other.month;
        day = other.day;
        hour = other.hour;
        minute = other.minute;
        second = other.second;
        term_cache.reset();
        lunar_hour_cache.reset();
        return *this;
    }

    void SolarTime::validate(int year, int month, int day, int hour, int minute, int second) {
        SecondUnit::validate(hour, minute, second);
        SolarDay::validate(year, month, day);
    }

    SolarTime SolarTime::from_ymd_hms(const int year, const int month, const int day, const int hour, const int minute, const int second) {
        return SolarTime(year, month, day, hour, minute, second);
    }

    SolarDay SolarTime::get_solar_day() const {
        return SolarDay::from_ymd(year, month, day);
    }

    std::string SolarTime::get_name() const {
        return std::format("{:02}:{:02}:{:02}", hour, minute, second);
    }

    std::string SolarTime::to_string() const {
        return get_solar_day().to_string() + " " + get_name();
    }

    SolarTime SolarTime::next(const int n) const {
        if (n == 0) {
            return from_ymd_hms(year, month, day, hour, minute, second);
        }
        const int t = get_seconds_in_day() + n;
        const int s = index_of(t, 86400);
        const SolarDay d = get_solar_day().next(floor_div(t, 86400));
        return from_ymd_hms(d.get_year(), d.get_month(), d.get_day(), s / 3600, s % 3600 / 60, s % 60);
    }

    bool SolarTime::is_before(const SolarTime &other) const {
        return std::tie(year, month, day, hour, minute, second) <
               std::tie(other.year, other.month, other.day, other.hour, other.minute, other.second);
    }

    bool SolarTime::is_after(const SolarTime &other) const {
        return std::tie(year, month, day, hour, minute, second) >
               std::tie(other.year, other.month, other.day, other.hour, other.minute, other.second);
    }

    SolarTerm SolarTime::get_term() const {
        if (term_cache) {
            return *term_cache;
        }
        SolarTerm term = get_solar_day().get_term();
        if (is_before(term.get_julian_day().get_solar_time())) {
            term = term.next(-1);
        }
        term_cache = term;
        return term;
    }

    Phenology SolarTime::get_phenology() const {
        Phenology p = get_solar_day().get_phenology();
        if (is_before(p.get_julian_day().get_solar_time())) {
            p = p.next(-1);
        }
        return p;
    }

    JulianDay SolarTime::get_julian_day() const {
        return JulianDay::from_ymd_hms(year, month, day, hour, minute, second);
    }

    int SolarTime::subtract(const SolarTime &other) const {
        return get_solar_day().subtract(other.get_solar_day()) * 86400 + get_seconds_in_day() - other.get_seconds_in_day();
    }

    bool SolarTime::equals(const SolarTime &other) const {
        return to_string() == other.to_string();
    }

    SixtyCycleHour SolarTime::get_sixty_cycle_hour() const {
        return SixtyCycleHour::from_solar_time(*this);
    }

    LunarHour SolarTime::get_lunar_hour() const {
        if (lunar_hour_cache) {
            return *lunar_hour_cache;
        }
        const LunarDay d = get_solar_day().get_lunar_day();
        lunar_hour_cache = LunarHour::from_ymd_hms(d.get_year(), d.get_month(), d.get_day(), hour, minute, second);
        return *lunar_hour_cache;
    }

    Phase SolarTime::get_phase() const {
        const LunarMonth month = get_lunar_hour().get_lunar_day().get_lunar_month().next(1);
        Phase p = Phase::from_index(month.get_year(), month.get_month_with_leap(), 0);
        while (p.get_solar_time().is_after(*this)) {
            p = p.next(-1);
        }
        return p;
    }

    SixtyCycle ThreePillars::get_year() const {
        return year;
    }

    SixtyCycle ThreePillars::get_month() const {
        return month;
    }

    SixtyCycle ThreePillars::get_day() const {
        return day;
    }

    std::vector<SolarDay> ThreePillars::get_solar_days(const int start_year, const int end_year) const {
        auto l = std::vector<SolarDay>();
        // 月地支距寅月的偏移值
        int m = month.get_earth_branch().next(-2).get_index();
        // 月天干要一致
        if (!HeavenStem::from_index((year.get_heaven_stem().get_index() + 1) * 2 + m).equals(month.get_heaven_stem())) {
            return l;
        }
        // 1年的立春是辛酉，序号57
        int y = year.next(-57).get_index() + 1;
        // 节令偏移值
        m *= 2;
        if (const int base_year = start_year - 1; base_year > y) {
            y += 60 * static_cast<int>(std::ceil((base_year - y) / 60.0));
        }
        while (y <= end_year) {
            // 立春为寅月的开始
            SolarTerm term = SolarTerm::from_index(y, 3);
            // 节令推移，年干支和月干支就都匹配上了
            if (m > 0) {
                term = term.next(m);
            }
            if (SolarDay solar_day = term.get_solar_day(); solar_day.get_year() >= start_year) {
                // 日干支和节令干支的偏移值
                int d = day.next(-solar_day.get_lunar_day().get_sixty_cycle().get_index()).get_index();
                if (d > 0) {
                    // 从节令推移天数
                    solar_day = solar_day.next(d);
                }
                // 验证一下
                if (solar_day.get_sixty_cycle_day().get_three_pillars().equals(this)) {
                    l.push_back(solar_day);
                }
            }
            y += 60;
        }
        return l;
    }

    std::string ThreePillars::get_name() const {
        return year.to_string() + " " + month.to_string() + " " + day.to_string();
    }

}  // namespace tyme
