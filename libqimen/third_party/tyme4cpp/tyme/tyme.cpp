#include <string>
#include <map>
#include <optional>
#include <cmath>
#include <numbers>
#include <array>
#include <regex>
#include <iostream>
#include <sstream>
#include <format>
#include <unordered_map>
#include <tuple>
#include <algorithm>
#include "tyme.h"
#include "calendar_tables.h"


namespace tyme {

    namespace {

        // 确定性缓存：只缓存纯函数式结果，键包含完整输入；线程本地，避免锁。
        // 上限防止跨年份批量查询时无界增长。
        constexpr std::size_t kCacheLimit = 8192;

        template <typename K, typename V>
        void cache_put(std::unordered_map<K, V> &cache, const K &key, const V &value) {
            if (cache.size() >= kCacheLimit) {
                cache.clear();
            }
            cache.emplace(key, value);
        }

        constexpr int term_key(const int year, const int index) {
            return year * 24 + index;
        }

        constexpr int date_key(const int year, const int month, const int day) {
            return year * 10000 + month * 100 + day;
        }

        constexpr int lunar_month_key(const int year, const int month, const bool leap) {
            return year * 32 + (month - 1) * 2 + (leap ? 1 : 0);
        }

        constexpr bool table_year(const int year) {
#ifdef TYME_DISABLE_TABLES
            // 仅供表生成器：强制走原始天文算法，避免用旧表生成新表。
            (void)year;
            return false;
#else
            return year >= calendar_table::kFirstYear && year <= calendar_table::kLastYear;
#endif
        }

        constexpr std::size_t table_row(const int year) {
            return static_cast<std::size_t>(year - calendar_table::kFirstYear);
        }

        thread_local std::unordered_map<int, double> term_cursory_cache;
        thread_local std::unordered_map<int, double> term_julian_cache;
        thread_local std::unordered_map<int, SolarTermDay> term_day_cache;
        thread_local std::unordered_map<int, double> lunar_new_moon_cache;

    }  // namespace

    std::vector<std::vector<int>> LunarYear::LEAP = std::vector<std::vector<int>>();

    void LunarYear::validate(const int year) {
        validate_range(year, -1, 9999, "lunar year");
    }

    LunarYear LunarYear::from_year(const int year) {
        return LunarYear(year);
    }

    LunarYear& LunarYear::operator=(const LunarYear &other) {
        year = other.year;
        return *this;
    }

    SixtyCycle LunarYear::get_sixty_cycle() const {
        return SixtyCycle::from_index(year - 4);
    }

    int LunarYear::get_day_count() const {
        int n = 0;
        for (const LunarMonth& m: get_months()) {
            n += m.get_day_count();
        }
        return n;
    }

    int LunarYear::get_month_count() const {
        if (get_leap_month() < 1) {
            return 12;
        }
        return 13;
    }

    std::string LunarYear::get_name() const {
        return "农历" + get_sixty_cycle().to_string() + "年";
    }

    Twenty LunarYear::get_twenty() const {
        return Twenty::from_index(static_cast<int>(std::floor((year - 1864) / 20.0)));
    }

    NineStar LunarYear::get_nine_star() const {
        return NineStar::from_index(63 + get_twenty().get_sixty().get_index() * 3 - get_sixty_cycle().get_index());
    }

    Direction LunarYear::get_jupiter_direction() const {
        const int indices[] = {0, 7, 7, 2, 3, 3, 8, 1, 1, 6, 0, 0};
        return Direction::from_index(indices[get_sixty_cycle().get_earth_branch().get_index()]);
    }

    LunarYear LunarYear::next(const int n) const {
        return from_year(year + n);
    }

    int LunarYear::get_leap_month() const {
        if (year == -1) {
            return 11;
        }
        if (table_year(year)) {
            return calendar_table::kLunar[table_row(year)].leap;
        }
        for (int i = 0; i < 12; i++) {
            const auto &l = LEAP[i];
            if (std::ranges::find(l, year) != l.end()) {
                return i + 1;
            }
        }
        return 0;
    }

    KitchenGodSteed LunarYear::get_kitchen_god_steed() const {
        return KitchenGodSteed::from_lunar_year(year);
    }

    LunarMonth LunarYear::get_first_month() const {
        return LunarMonth::from_ym(year, 1);
    }

    std::vector<LunarMonth> LunarYear::get_months() const {
        auto l = std::vector<LunarMonth>();
        const int leap_month = get_leap_month();
        l.reserve(static_cast<std::size_t>(leap_month > 0 ? 13 : 12));
        for (int i = 1; i <= 12; i++) {
            l.push_back(LunarMonth::from_ym(year, i));
            if (i == leap_month) {
                l.push_back(LunarMonth::from_ym(year, -i));
            }
        }
        return l;
    }

    const std::vector<std::string> LunarSeason::NAMES = {"孟春", "仲春", "季春", "孟夏", "仲夏", "季夏", "孟秋", "仲秋", "季秋", "孟冬", "仲冬", "季冬"};

    LunarSeason LunarSeason::from_index(const int index) {
        return LunarSeason(index);
    }

    LunarSeason LunarSeason::from_name(const std::string &name) {
        return LunarSeason(name);
    }

    LunarSeason LunarSeason::next(const int n) const {
        return from_index(next_index(n));
    }

    const std::vector<std::string> LunarMonth::NAMES = {"正月", "二月", "三月", "四月", "五月", "六月", "七月", "八月", "九月", "十月", "十一月", "十二月"};

    void LunarMonth::validate(const int year, const int month) {
        if (month == 0 || month > 12 || month < -12) {
            throw std::invalid_argument("illegal lunar month: " + std::to_string(month));
        }
        if (month < 0 && -month != LunarYear::from_year(year).get_leap_month()) {
            throw std::invalid_argument("illegal leap month " + std::to_string(-month) + " in lunar year" + std::to_string(year));
        }
    }


    LunarMonth LunarMonth::from_ym(const int year, const int month) {
        return LunarMonth(year, month);
    }

    LunarMonth &LunarMonth::operator=(const LunarMonth &other) {
        year = other.year;
        month = other.month;
        leap = other.leap;
        return *this;
    }

    double LunarMonth::get_new_moon() const {
        const int key = lunar_month_key(year, month < 0 ? -month : month, leap);
        if (const auto it = lunar_new_moon_cache.find(key); it != lunar_new_moon_cache.end()) {
            return it->second;
        }
        // 冬至
        const double dong_zhi_jd = SolarTerm::from_index(year, 0).get_cursory_julian_day();

        // 冬至前的初一，今年首朔的日月黄经差
        double w = util::ShouXingUtil::calc_shuo(dong_zhi_jd);
        if (w > dong_zhi_jd) {
            w -= 29.53;
        }

        // 正常情况正月初一为第3个朔日，但有些特殊的
        int offset = 2;
        if (year > 8 && year < 24) {
            offset = 1;
        } else if (LunarYear::from_year(year - 1).get_leap_month() > 10 && year != 239 && year != 240) {
            offset = 3;
        }

        // 本月初一
        const double new_moon = w + 29.5306 * (offset + get_index_in_year());
        cache_put(lunar_new_moon_cache, key, new_moon);
        return new_moon;
    }


    LunarYear LunarMonth::get_lunar_year() const {
        return LunarYear::from_year(year);
    }

    int LunarMonth::get_month_with_leap() const {
        if (leap) {
            return -month;
        }
        return month;
    }

    int LunarMonth::get_day_count() const {
        if (table_year(year)) {
            const auto &row = calendar_table::kLunar[table_row(year)];
            const int index = leap ? 12 : month - 1;
            return row.days[static_cast<std::size_t>(index)];
        }
        const double w = get_new_moon();
        // 本月天数 = 下月初一 - 本月初一
        return static_cast<int>(util::ShouXingUtil::calc_shuo(w + 29.5306) - util::ShouXingUtil::calc_shuo(w));
    }

    int LunarMonth::get_index_in_year() const {
        int index = month - 1;
        if (leap) {
            index += 1;
        } else {
            if (const int leap_month = get_lunar_year().get_leap_month(); leap_month > 0 && month > leap_month) {
                index += 1;
            }
        }
        return index;
    }

    LunarSeason LunarMonth::get_season() const {
        return LunarSeason::from_index(month - 1);
    }

    JulianDay LunarMonth::get_first_julian_day() const {
        if (table_year(year)) {
            const auto &row = calendar_table::kLunar[table_row(year)];
            const int index = leap ? 12 : month - 1;
            return JulianDay::from_julian_day(row.starts[static_cast<std::size_t>(index)]);
        }
        return JulianDay::from_julian_day(JulianDay::J2000 + util::ShouXingUtil::calc_shuo(get_new_moon()));
    }

    bool LunarMonth::is_leap() const {
        return leap;
    }

    int LunarMonth::get_week_count(const int start) const {
        return static_cast<int>(std::ceil((index_of(get_first_julian_day().get_week().get_index() - start, 7) + get_day_count()) / 7.0));
    }

    std::string LunarMonth::get_name() const {
        std::string s = NAMES[month - 1];
        if (leap) {
            return "闰" + s;
        }
        return s;
    }

    std::string LunarMonth::to_string() const {
        return get_lunar_year().to_string() + get_name();
    }

    LunarMonth LunarMonth::next(const int n) const {
        if (n == 0) {
            return from_ym(year, get_month_with_leap());
        }
        int m = get_index_in_year() + 1 + n;
        LunarYear y = get_lunar_year();
        if (n > 0) {
            int month_count = y.get_month_count();
            while (m > month_count) {
                m -= month_count;
                y = y.next(1);
                month_count = y.get_month_count();
            }
        } else {
            while (m <= 0) {
                y = y.next(-1);
                m += y.get_month_count();
            }
        }
        bool is_leap = false;
        if (const int leap_month = y.get_leap_month(); leap_month > 0) {
            if (m == leap_month + 1) {
                is_leap = true;
            }
            if (m > leap_month) {
                m--;
            }
        }
        if (is_leap) {
            m = -m;
        }
        return from_ym(y.get_year(), m);
    }

    SixtyCycle LunarMonth::get_sixty_cycle() const {
        return SixtyCycle::from_index(year * 12 + month - 47);
    }

    NineStar LunarMonth::get_nine_star() const {
        int index = get_sixty_cycle().get_earth_branch().get_index();
        if (index < 2) {
            index += 3;
        }
        return NineStar::from_index(27 - get_lunar_year().get_sixty_cycle().get_earth_branch().get_index() % 3 * 3 - index);
    }

    Direction LunarMonth::get_jupiter_direction() const {
        const SixtyCycle sixty_cycle = get_sixty_cycle();
        constexpr int indices[] = {7, -1, 1, 3};
        if (const int n = indices[sixty_cycle.get_earth_branch().next(-2).get_index() % 4]; n != -1) {
            return Direction::from_index(n);
        }
        return sixty_cycle.get_heaven_stem().get_direction();
    }

    std::optional<FetusMonth> LunarMonth::get_fetus() const {
        return FetusMonth::from_lunar_month(*this);
    }

    MinorRen LunarMonth::get_minor_ren() const {
        return MinorRen::from_index((month - 1) % 6);
    }

    std::vector<LunarWeek> LunarMonth::get_weeks(const int start) const {
        const int size = get_week_count(start);
        const int m = get_month_with_leap();
        auto l = std::vector<LunarWeek>();
        for (int i = 0; i < size; i++) {
            l.push_back(LunarWeek::from_ym(year, m, i, start));
        }
        return l;
    }

    std::vector<LunarDay> LunarMonth::get_days() const {
        const int size = get_day_count();
        const int m = get_month_with_leap();
        auto l = std::vector<LunarDay>();
        for (int i = 1; i <= size; i++) {
            l.push_back(LunarDay::from_ymd(year, m, i));
        }
        return l;
    }

    LunarDay LunarMonth::get_first_day() const {
        return LunarDay::from_ymd(year, get_month_with_leap(), 1);
    }

    void LunarWeek::validate(const int year, const int month, const int index, const int start) {
        WeekUnit::validate(index, start);
        if (const LunarMonth m = LunarMonth::from_ym(year, month); index >= m.get_week_count(start)) {
            throw std::invalid_argument("illegal lunar week index: " + std::to_string(index) + " in month: " + m.to_string());
        }
    }

    LunarWeek LunarWeek::from_ym(const int year, const int month, const int index, const int start) {
        return LunarWeek(year, month, index, start);
    }

    LunarMonth LunarWeek::get_lunar_month() const {
        return LunarMonth::from_ym(year, month);
    }

    std::string LunarWeek::get_name() const {
        return NAMES[index];
    }

    std::string LunarWeek::to_string() const {
        return get_lunar_month().to_string() + get_name();
    }

    LunarWeek LunarWeek::next(const int n) const {
        int d = index + n;
        LunarMonth m = get_lunar_month();
        if (n > 0) {
            int weekCount = m.get_week_count(start);
            while (d >= weekCount) {
                d -= weekCount;
                m = m.next(1);
                if (m.get_first_day().get_week().get_index() != start) {
                    d += 1;
                }
                weekCount = m.get_week_count(start);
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
        return from_ym(m.get_year(), m.get_month_with_leap(), d, start);
    }

    LunarDay LunarWeek::get_first_day() const {
        const LunarDay first_day = LunarDay::from_ymd(year, month, 1);
        return first_day.next(index * 7 - index_of(first_day.get_week().get_index() - start, 7));
    }

    std::vector<LunarDay> LunarWeek::get_days() const {
        auto l = std::vector<LunarDay>();
        const LunarDay d = get_first_day();
        l.push_back(d);
        for (int i = 1; i < 7; i++) {
            l.push_back(d.next(i));
        }
        return l;
    }

    bool LunarWeek::equals(const LunarWeek &other) const {
        return get_first_day().equals(other.get_first_day());
    }

    const std::vector<std::string> LunarDay::NAMES = {
        "初一", "初二", "初三", "初四", "初五", "初六", "初七", "初八", "初九", "初十", "十一", "十二", "十三", "十四", "十五", "十六", "十七", "十八", "十九", "二十", "廿一", "廿二", "廿三", "廿四", "廿五", "廿六", "廿七", "廿八", "廿九", "三十"
    };

    void LunarDay::validate(const int year, const int month, const int day) {
        if (day < 1) {
            throw std::invalid_argument("illegal lunar day: " + std::to_string(day));
        }
        if (const LunarMonth m = LunarMonth::from_ym(year, month); day > m.get_day_count()) {
            throw std::invalid_argument("illegal day " + std::to_string(day) + " in " + m.to_string());
        }
    }

    LunarDay LunarDay::from_ymd(const int year, const int month, const int day) {
        return LunarDay(year, month, day);
    }

    LunarMonth LunarDay::get_lunar_month() const {
        return LunarMonth::from_ym(year, month);
    }

    std::string LunarDay::get_name() const {
        return NAMES[day - 1];
    }

    std::string LunarDay::to_string() const {
        return get_lunar_month().to_string() + get_name();
    }

    LunarDay LunarDay::next(const int n) const {
        return get_solar_day().next(n).get_lunar_day();
    }

    bool LunarDay::equals(const LunarDay& other) const {
        return to_string() == other.to_string();
    }

    bool LunarDay::is_before(const LunarDay& other) const {
        const auto index = [](const LunarDay &value) {
            return static_cast<std::int64_t>(value.year) * 10000 +
                   (value.month > 0 ? value.month * 2LL : -value.month * 2LL + 1) * 100 + value.day;
        };
        return index(*this) < index(other);
    }

    bool LunarDay::is_after(const LunarDay& other) const {
        const auto index = [](const LunarDay &value) {
            return static_cast<std::int64_t>(value.year) * 10000 +
                   (value.month > 0 ? value.month * 2LL : -value.month * 2LL + 1) * 100 + value.day;
        };
        return index(*this) > index(other);
    }

    Week LunarDay::get_week() const {
        return get_solar_day().get_week();
    }

    SixtyCycle LunarDay::get_sixty_cycle() const {
        return SixtyCycle::from_index(static_cast<int>(get_lunar_month().get_first_julian_day().next(day - 12).get_day()));
    }

    Duty LunarDay::get_duty() const {
        return get_sixty_cycle_day().get_duty();
    }

    TwelveStar LunarDay::get_twelve_star() const {
        return get_sixty_cycle_day().get_twelve_star();
    }

    NineStar LunarDay::get_nine_star() const {
        return get_solar_day().get_nine_star();
    }

    Direction LunarDay::get_jupiter_direction() const {
        if (const int index = get_sixty_cycle().get_index(); index % 12 < 6) {
            return Element::from_index(index / 12).get_direction();
        }
        return get_lunar_month().get_lunar_year().get_jupiter_direction();
    }

    FetusDay LunarDay::get_fetus_day() const {
        return FetusDay::from_lunar_day(*this);
    }

    PhaseDay LunarDay::get_phase_day() const {
        const SolarDay today = get_solar_day();
        const LunarMonth m = get_lunar_month().next(1);
        Phase p = Phase::from_index(m.get_year(), m.get_month_with_leap(), 0);
        SolarDay d = p.get_solar_day();
        while (d.is_after(today)) {
            p = p.next(-1);
            d = p.get_solar_day();
        }
        return PhaseDay(p, today.subtract(d));
    }

    Phase LunarDay::get_phase() const {
        return get_phase_day().get_phase();
    }

    SixStar LunarDay::get_six_star() const {
        return SixStar::from_index((std::abs(month) + day - 2) % 6);
    }

    SolarDay LunarDay::get_solar_day() const {
        return get_lunar_month().get_first_julian_day().next(day - 1).get_solar_day();
    }

    SixtyCycleDay LunarDay::get_sixty_cycle_day() const {
        return get_solar_day().get_sixty_cycle_day();
    }

    TwentyEightStar LunarDay::get_twenty_eight_star() const {
        const int indices[] = {10, 18, 26, 6, 14, 22, 2};
        return TwentyEightStar::from_index(indices[get_solar_day().get_week().get_index()]).next(-7 * get_sixty_cycle().get_earth_branch().get_index());
    }

    std::vector<God> LunarDay::get_gods() const {
        return get_sixty_cycle_day().get_gods();
    }

    std::vector<Taboo> LunarDay::get_recommends() const {
        return get_sixty_cycle_day().get_recommends();
    }

    std::vector<Taboo> LunarDay::get_avoids() const {
        return get_sixty_cycle_day().get_avoids();
    }

    MinorRen LunarDay::get_minor_ren() const {
        return get_lunar_month().get_minor_ren().next(day - 1);
    }

    std::optional<LunarFestival> LunarDay::get_festival() const {
        return LunarFestival::from_ymd(year, month, day);
    }

    ThreePillars LunarDay::get_three_pillars() const {
        return get_sixty_cycle_day().get_three_pillars();
    }

    LunarHour LunarHour::from_ymd_hms(const int year, const int month, const int day, const int hour, const int minute, const int second) {
        return LunarHour(year, month, day, hour, minute, second);
    }

    void LunarHour::validate(int year, int month, int day, int hour, int minute, int second) {
        SecondUnit::validate(hour, minute, second);
        LunarDay::validate(year, month, day);
    }

    LunarDay LunarHour::get_lunar_day() const {
        return LunarDay::from_ymd(year, month, day);
    }

    std::string LunarHour::get_name() const {
        return EarthBranch::from_index(get_index_in_day()).get_name() + "时";
    }

    std::string LunarHour::to_string() const {
        return get_lunar_day().to_string() + get_sixty_cycle().get_name() + "时";
    }

    int LunarHour::get_index_in_day() const {
        return (hour + 1) / 2;
    }

    LunarHour LunarHour::next(const int n) const {
        if (n == 0) {
            return from_ymd_hms(year, month, day, hour, minute, second);
        }
        const int h = hour + n * 2;
        const LunarDay d = get_lunar_day().next(floor_div(h, 24));
        return from_ymd_hms(d.get_year(), d.get_month(), d.get_day(), index_of(h, 24), minute, second);
    }

    bool LunarHour::is_before(const LunarHour &other) const {
        const auto index = [](const LunarHour &value) {
            return (static_cast<std::int64_t>(value.year) * 10000 +
                    (value.month > 0 ? value.month * 2LL : -value.month * 2LL + 1) * 100 + value.day) *
                       86400 +
                   value.get_seconds_in_day();
        };
        return index(*this) < index(other);
    }

    bool LunarHour::is_after(const LunarHour &other) const {
        const auto index = [](const LunarHour &value) {
            return (static_cast<std::int64_t>(value.year) * 10000 +
                    (value.month > 0 ? value.month * 2LL : -value.month * 2LL + 1) * 100 + value.day) *
                       86400 +
                   value.get_seconds_in_day();
        };
        return index(*this) > index(other);
    }

    SixtyCycle LunarHour::get_sixty_cycle() const {
        int e = get_index_in_day();
        HeavenStem h = get_lunar_day().get_sixty_cycle().get_heaven_stem();
        if (hour >= 23) {
            h = h.next(1);
            e = 0;
        }
        return SixtyCycle::from_index(h.get_index() * 12 + e);
    }

    TwelveStar LunarHour::get_twelve_star() const {
        return TwelveStar::from_index(get_sixty_cycle().get_earth_branch().get_index() + (8 - get_sixty_cycle_hour().get_day().get_earth_branch().get_index() % 6) * 2);
    }

    NineStar LunarHour::get_nine_star() const {
        const LunarDay d = get_lunar_day();
        const SolarDay solar = d.get_solar_day();
        const SolarTerm dong_zhi = SolarTerm::from_index(solar.get_year(), 0);
        const int earth_branch_index = get_index_in_day() % 12;
        constexpr int indices[] = {8, 5, 2};
        int index = indices[d.get_sixty_cycle().get_earth_branch().get_index() % 3];
        if (!solar.is_before(dong_zhi.get_julian_day().get_solar_day()) && solar.is_before(dong_zhi.next(12).get_julian_day().get_solar_day())) {
            index = 8 + earth_branch_index - index;
        } else {
            index -= earth_branch_index;
        }
        return NineStar::from_index(index);
    }

    SolarTime LunarHour::get_solar_time() const {
        const SolarDay d = get_lunar_day().get_solar_day();
        return SolarTime::from_ymd_hms(d.get_year(), d.get_month(), d.get_day(), hour, minute, second);
    }

    SixtyCycleHour LunarHour::get_sixty_cycle_hour() const {
        return get_solar_time().get_sixty_cycle_hour();
    }

    std::vector<Taboo> LunarHour::get_recommends() const {
        return Taboo::get_hour_recommends(get_sixty_cycle_hour().get_day(), get_sixty_cycle());
    }

    std::vector<Taboo> LunarHour::get_avoids() const {
        return Taboo::get_hour_avoids(get_sixty_cycle_hour().get_day(), get_sixty_cycle());
    }

    MinorRen LunarHour::get_minor_ren() const {
        return get_lunar_day().get_minor_ren().next(get_index_in_day());
    }

    EightChar LunarHour::get_eight_char() const {
        return provider->get_eight_char(*this);
    }

    EightCharProvider* LunarHour::provider = new DefaultEightCharProvider();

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
        if (const auto it = term_cursory_cache.find(key); it != term_cursory_cache.end()) {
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
        cache_put(term_cursory_cache, key, cursory_julian_day);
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
        if (const auto it = term_julian_cache.find(key); it != term_julian_cache.end()) {
            return JulianDay::from_julian_day(it->second + JulianDay::J2000);
        }
        const double jd = util::ShouXingUtil::qi_accurate2(cursory_julian_day);
        cache_put(term_julian_cache, key, jd);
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
        if (const auto it = term_day_cache.find(key); it != term_day_cache.end()) {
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
        cache_put(term_day_cache, key, result);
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

    SixtyCycle EightChar::get_year() const {
        return three_pillars.get_year();
    }

    SixtyCycle EightChar::get_month() const {
        return three_pillars.get_month();
    }

    SixtyCycle EightChar::get_day() const {
        return three_pillars.get_day();
    }

    SixtyCycle EightChar::get_hour() const {
        return hour;
    }

    SixtyCycle EightChar::get_fetal_origin() const {
        const SixtyCycle m = get_month();
        return SixtyCycle::from_index(m.get_heaven_stem().next(1).get_index() * 6 - m.get_earth_branch().next(3).get_index() * 5);
    }

    SixtyCycle EightChar::get_fetal_breath() const {
        const SixtyCycle d = get_day();
        return SixtyCycle::from_index(d.get_heaven_stem().next(5).get_index() * 6 + d.get_earth_branch().get_index() * 5 - 65);
    }

    SixtyCycle EightChar::get_own_sign() const {
        return SixtyCycle::from_index(get_year().get_heaven_stem().get_index() * 12 + (27 - get_month().get_earth_branch().get_index() - hour.get_earth_branch().get_index()) % 12 + 2);
    }

    SixtyCycle EightChar::get_body_sign() const {
        return SixtyCycle::from_index(get_year().get_heaven_stem().get_index() * 12 + (11 + get_month().get_earth_branch().get_index() + hour.get_earth_branch().get_index()) % 12 + 2);
    }

    std::vector<SolarTime> EightChar::get_solar_times(const int start_year, const int end_year) const {
        const SixtyCycle year = get_year();
        const SixtyCycle month = get_month();
        const SixtyCycle day = get_day();
        auto l = std::vector<SolarTime>();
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
        // 时辰地支转时刻
        const int h = hour.get_earth_branch().get_index() * 2;
        // 兼容子时多流派
        auto hours = std::vector<int>();
        hours.push_back(h);
        if (h == 0) {
            hours.push_back(23);
        }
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
            if (SolarTime solar_time = term.get_julian_day().get_solar_time(); solar_time.get_year() >= start_year) {
                // 日干支和节令干支的偏移值
                SolarDay solar_day = solar_time.get_solar_day();
                const int d = day.next(-solar_day.get_lunar_day().get_sixty_cycle().get_index()).get_index();
                if (d > 0) {
                    // 从节令推移天数
                    solar_day = solar_day.next(d);
                }
                for (const int hr: hours) {
                    int mi = 0;
                    int s = 0;
                    // 如果正好是节令当天，且小时和节令的小时数相等的极端情况，把分钟和秒钟带上
                    if (d == 0 && hr == solar_time.get_hour()) {
                        mi = solar_time.get_minute();
                        s = solar_time.get_second();
                    }
                    SolarTime time = SolarTime::from_ymd_hms(solar_day.get_year(), solar_day.get_month(), solar_day.get_day(), hr, mi, s);
                    if (d == 30) {
                        time = time.next(-3600);
                    }
                    // 验证一下
                    if (time.get_lunar_hour().get_eight_char().equals(this)) {
                        l.push_back(time);
                    }
                }
            }
            y += 60;
        }
        return l;
    }

    std::string EightChar::get_name() const {
        return three_pillars.to_string() + " " + hour.to_string();
    }

    EightChar DefaultEightCharProvider::get_eight_char(const LunarHour hour) const {
        return hour.get_sixty_cycle_hour().get_eight_char();
    }

    EightChar LunarSect2EightCharProvider::get_eight_char(const LunarHour hour) const {
        const SixtyCycleHour h = hour.get_sixty_cycle_hour();
        return EightChar(h.get_year(), h.get_month(), hour.get_lunar_day().get_sixty_cycle(), h.get_sixty_cycle());
    }

    SolarTime ChildLimitInfo::get_start_time() const {
        return start_time;
    }

    SolarTime ChildLimitInfo::get_end_time() const {
        return end_time;
    }

    int ChildLimitInfo::get_year_count() const {
        return year_count;
    }

    int ChildLimitInfo::get_month_count() const {
        return month_count;
    }

    int ChildLimitInfo::get_day_count() const {
        return day_count;
    }

    int ChildLimitInfo::get_hour_count() const {
        return hour_count;
    }

    int ChildLimitInfo::get_minute_count() const {
        return minute_count;
    }

    bool ChildLimit::get_forward(const EightChar &ec, const Gender g) {
        // 阳男阴女顺推，阴男阳女逆推
        const bool yang = YinYang::YANG == ec.get_year().get_heaven_stem().get_yin_yang();
        const bool man = Gender::MAN == g;
        return (yang && man) || (!yang && !man);
    }

    ChildLimitProvider* ChildLimit::provider = new DefaultChildLimitProvider();

    ChildLimitInfo ChildLimit::get_info(const SolarTime &birth_time, const bool f) {
        SolarTerm term = birth_time.get_term();
        if (!term.is_jie()) {
            term = term.next(-1);
        }
        if (f) {
            term = term.next(2);
        }
        return provider->get_info(birth_time, term);
    }

    Fortune Fortune::from_child_limit(const ChildLimit& child_limit, const int index) {
        return Fortune(child_limit, index);
    }

    int Fortune::get_age() const {
        return child_limit.get_end_sixty_cycle_year().get_year() - child_limit.get_start_sixty_cycle_year().get_year() + 1 + index;
    }

    SixtyCycleYear Fortune::get_sixty_cycle_year() const {
        return child_limit.get_end_sixty_cycle_year().next(index);
    }

    SixtyCycle Fortune::get_sixty_cycle() const {
        const int n = get_age();
        return child_limit.get_eight_char().get_hour().next(child_limit.is_forward() ? n: -n);
    }

    std::string Fortune::get_name() const {
        return get_sixty_cycle().get_name();
    }

    Fortune Fortune::next(const int n) const {
        return from_child_limit(child_limit, index + n);
    }

    DecadeFortune DecadeFortune::from_child_limit(const ChildLimit& child_limit, const int index) {
        return DecadeFortune(child_limit, index);
    }

    int DecadeFortune::get_start_age() const {
        return child_limit.get_end_sixty_cycle_year().get_year() - child_limit.get_start_sixty_cycle_year().get_year() + 1 + index * 10;
    }

    int DecadeFortune::get_end_age() const {
        return get_start_age() + 9;
    }

    SixtyCycle DecadeFortune::get_sixty_cycle() const {
        return child_limit.get_eight_char().get_month().next(child_limit.is_forward() ? index + 1 : -index - 1);
    }

    SixtyCycleYear DecadeFortune::get_start_sixty_cycle_year() const {
        return child_limit.get_end_sixty_cycle_year().next(index * 10);
    }

    SixtyCycleYear DecadeFortune::get_end_sixty_cycle_year() const {
        return get_start_sixty_cycle_year().next(9);
    }

    std::string DecadeFortune::get_name() const {
        return get_sixty_cycle().get_name();
    }

    DecadeFortune DecadeFortune::next(const int n) const {
        return from_child_limit(child_limit, index + n);
    }

    Fortune DecadeFortune::get_start_fortune() const {
        return Fortune::from_child_limit(child_limit, index * 10);
    }

    ChildLimit ChildLimit::from_solar_time(const SolarTime& birth_time, const Gender gender) {
        return ChildLimit(birth_time, gender);
    }

    EightChar ChildLimit::get_eight_char() const {
        return eight_char;
    }

    Gender ChildLimit::get_gender() const {
        return gender;
    }

    bool ChildLimit::is_forward() const {
        return forward;
    }

    int ChildLimit::get_year_count() const {
        return info.get_year_count();
    }

    int ChildLimit::get_month_count() const {
        return info.get_month_count();
    }

    int ChildLimit::get_day_count() const {
        return info.get_day_count();
    }

    int ChildLimit::get_hour_count() const {
        return info.get_hour_count();
    }

    int ChildLimit::get_minute_count() const {
        return info.get_minute_count();
    }

    SolarTime ChildLimit::get_start_time() const {
        return info.get_start_time();
    }

    SolarTime ChildLimit::get_end_time() const {
        return info.get_end_time();
    }

    DecadeFortune ChildLimit::get_start_decade_fortune() const {
        return DecadeFortune::from_child_limit(*this, 0);
    }

    DecadeFortune ChildLimit::get_decade_fortune() const {
        return DecadeFortune::from_child_limit(*this, -1);
    }

    Fortune ChildLimit::get_start_fortune() const {
        return Fortune::from_child_limit(*this, 0);
    }

    SixtyCycleYear ChildLimit::get_start_sixty_cycle_year() const {
        return SixtyCycleYear::from_year(get_start_time().get_year());
    }

    SixtyCycleYear ChildLimit::get_end_sixty_cycle_year() const {
        return SixtyCycleYear::from_year(get_end_time().get_year());
    }

    int ChildLimit::get_start_age() const {
        return 1;
    }

    int ChildLimit::get_end_age() const {
        if (const int n = get_end_sixty_cycle_year().get_year() - get_start_sixty_cycle_year().get_year(); n > 1) {
            return n;
        }
        return 1;
    }

    ChildLimitInfo AbstractChildLimitProvider::next(const SolarTime& birth_time, const int add_year, const int add_month, const int add_day, const int add_hour, const int add_minute, const int add_second) const {
        int d = birth_time.get_day() + add_day;
        int h = birth_time.get_hour() + add_hour;
        int mi = birth_time.get_minute() + add_minute;
        int s = birth_time.get_second() + add_second;
        mi += s / 60;
        s %= 60;
        h += mi / 60;
        mi %= 60;
        d += h / 24;
        h %= 24;

        SolarMonth sm = SolarMonth::from_ym(birth_time.get_year() + add_year, birth_time.get_month()).next(add_month);

        int dc = sm.get_day_count();
        while (d > dc) {
            d -= dc;
            sm = sm.next(1);
            dc = sm.get_day_count();
        }

        return ChildLimitInfo(birth_time, SolarTime::from_ymd_hms(sm.get_year(), sm.get_month(), d, h, mi, s), add_year, add_month, add_day, add_hour, add_minute);
    }

    ChildLimitInfo DefaultChildLimitProvider::get_info(const SolarTime birth_time, const SolarTerm term) const {
        // 出生时刻和节令时刻相差的秒数
        int seconds = std::abs(term.get_julian_day().get_solar_time().subtract(birth_time));
        // 3天 = 1年，3天=60*60*24*3秒=259200秒 = 1年
        const int year = seconds / 259200;
        seconds %= 259200;
        // 1天 = 4月，1天=60*60*24秒=86400秒 = 4月，85400秒/4=21600秒 = 1月
        const int month = seconds / 21600;
        seconds %= 21600;
        // 1时 = 5天，1时=60*60秒=3600秒 = 5天，3600秒/5=720秒 = 1天
        const int day = seconds / 720;
        seconds %= 720;
        // 1分 = 2时，60秒 = 2时，60秒/2=30秒 = 1时
        const int hour = seconds / 30;
        seconds %= 30;
        // 1秒 = 2分，1秒/2=0.5秒 = 1分
        const int minute = seconds * 2;

        return next(birth_time, year, month, day, hour, minute, 0);
    }

    ChildLimitInfo China95ChildLimitProvider::get_info(const SolarTime birth_time, const SolarTerm term) const {
        // 出生时刻和节令时刻相差的分钟数
        int minutes = std::abs(term.get_julian_day().get_solar_time().subtract(birth_time)) / 60;
        const int year = minutes / 4320;
        minutes %= 4320;
        const int month = minutes / 360;
        minutes %= 360;
        const int day = minutes / 12;

        return next(birth_time, year, month, day, 0, 0, 0);
    }

    ChildLimitInfo LunarSect1ChildLimitProvider::get_info(const SolarTime birth_time, const SolarTerm term) const {
        const SolarTime term_time = term.get_julian_day().get_solar_time();
        SolarTime end = term_time;
        SolarTime start = birth_time;
        if (birth_time.is_after(term_time)) {
            end = birth_time;
            start = term_time;
        }
        const int end_time_zhi_index = end.get_hour() == 23 ? 11 : end.get_lunar_hour().get_index_in_day();
        const int start_time_zhi_index = start.get_hour() == 23 ? 11 : start.get_lunar_hour().get_index_in_day();
        // 时辰差
        int hour_diff = end_time_zhi_index - start_time_zhi_index;
        // 天数差
        int day_diff = end.get_solar_day().subtract(start.get_solar_day());
        if (hour_diff < 0) {
            hour_diff += 12;
            day_diff--;
        }
        const int month_diff = hour_diff * 10 / 30;
        int month = day_diff * 4 + month_diff;
        const int day = hour_diff * 10 - month_diff * 30;
        const int year = month / 12;
        month = month - year * 12;

        return next(birth_time, year, month, day, 0, 0, 0);
    }

    ChildLimitInfo LunarSect2ChildLimitProvider::get_info(const SolarTime birth_time, const SolarTerm term) const {
        // 出生时刻和节令时刻相差的分钟数
        int minutes = std::abs(term.get_julian_day().get_solar_time().subtract(birth_time)) / 60;
        const int year = minutes / 4320;
        minutes %= 4320;
        const int month = minutes / 360;
        minutes %= 360;
        const int day = minutes / 12;
        minutes %= 12;
        const int hour = minutes * 2;

        return next(birth_time, year, month, day, hour, 0, 0);
    }

    const std::vector<std::string> LegalHoliday::NAMES = {
        "元旦", "春节", "清明节", "劳动节", "端午节", "中秋节", "国庆节", "国庆中秋", "抗战胜利日"
    };

    std::string LegalHoliday::DATA = "2001122900+032001123000+022002010110+002002010210-012002010310-022002020901+032002021001+022002021211+002002021311-012002021411-022002021511-032002021611-042002021711-052002021811-062002042703+042002042803+032002050113+002002050213-012002050313-022002050413-032002050513-042002050613-052002050713-062002092806+032002092906+022002100116+002002100216-012002100316-022002100416-032002100516-042002100616-052002100716-062003010110+002003020111+002003020211-012003020311-022003020411-032003020511-042003020611-052003020711-062003020801-072003020901-082003042603+052003042703+042003050113+002003050213-012003050313-022003050413-032003050513-042003050613-052003050713-062003092706+042003092806+032003100116+002003100216-012003100316-022003100416-032003100516-042003100616-052003100716-062004010110+002004011701+052004011801+042004012211+002004012311-012004012411-022004012511-032004012611-042004012711-052004012811-062004050113+002004050213-012004050313-022004050413-032004050513-042004050613-052004050713-062004050803-072004050903-082004100116+002004100216-012004100316-022004100416-032004100516-042004100616-052004100716-062004100906-082004101006-092005010110+002005010210-012005010310-022005020501+042005020601+032005020911+002005021011-012005021111-022005021211-032005021311-042005021411-052005021511-062005043003+012005050113+002005050213-012005050313-022005050413-032005050513-042005050613-052005050713-062005050803-072005100116+002005100216-012005100316-022005100416-032005100516-042005100616-052005100716-062005100806-072005100906-082005123100+012006010110+002006010210-012006010310-022006012801+012006012911+002006013011-012006013111-022006020111-032006020211-042006020311-052006020411-062006020501-072006042903+022006043003+012006050113+002006050213-012006050313-022006050413-032006050513-042006050613-052006050713-062006093006+012006100116+002006100216-012006100316-022006100416-032006100516-042006100616-052006100716-062006100806-072006123000+022006123100+012007010110+002007010210-012007010310-022007021701+012007021811+002007021911-012007022011-022007022111-032007022211-042007022311-052007022411-062007022501-072007042803+032007042903+022007050113+002007050213-012007050313-022007050413-032007050513-042007050613-052007050713-062007092906+022007093006+012007100116+002007100216-012007100316-022007100416-032007100516-042007100616-052007100716-062007122900+032007123010+022007123110+012008010110+002008020201+042008020301+032008020611+002008020711-012008020811-022008020911-032008021011-042008021111-052008021211-062008040412+002008040512-012008040612-022008050113+002008050213-012008050313-022008050403-032008060714+012008060814+002008060914-012008091315+012008091415+002008091515-012008092706+042008092806+032008092916+022008093016+012008100116+002008100216-012008100316-022008100416-032008100516-042009010110+002009010210-012009010310-022009010400-032009012401+012009012511+002009012611-012009012711-022009012811-032009012911-042009013011-052009013111-062009020101-072009040412+002009040512-012009040612-022009050113+002009050213-012009050313-022009052814+002009052914-012009053014-022009053104-032009092706+042009100116+002009100216-012009100316-022009100416-032009100515-022009100615-032009100715-042009100815-052009101005-072010010110+002010010210-012010010310-022010021311+002010021411-012010021511-022010021611-032010021711-042010021811-052010021911-062010022001-072010022101-082010040312+022010040412+012010040512+002010050113+002010050213-012010050313-022010061204+042010061304+032010061414+022010061514+012010061614+002010091905+032010092215+002010092315-012010092415-022010092505-032010092606+052010100116+002010100216-012010100316-022010100416-032010100516-042010100616-052010100716-062010100906-082011010110+002011010210-012011010310-022011013001+042011020211+012011020311+002011020411-012011020511-022011020611-032011020711-042011020811-052011021201-092011040202+032011040312+022011040412+012011040512+002011043013+012011050113+002011050213-012011060414+022011060514+012011060614+002011091015+022011091115+012011091215+002011100116+002011100216-012011100316-022011100416-032011100516-042011100616-052011100716-062011100806-072011100906-082011123100+012012010110+002012010210-012012010310-022012012101+022012012211+012012012311+002012012411-012012012511-022012012611-032012012711-042012012811-052012012901-062012033102+042012040102+032012040212+022012040312+012012040412+002012042803+032012042913+022012043013+012012050113+002012050203-012012062214+012012062314+002012062414-012012092905+012012093015+002012100116+002012100216-012012100316-022012100416-032012100516-042012100616-052012100716-062012100806-072013010110+002013010210-012013010310-022013010500-042013010600-052013020911+012013021011+002013021111-012013021211-022013021311-032013021411-042013021511-052013021601-062013021701-072013040412+002013040512-012013040612-022013042703+042013042803+032013042913+022013043013+012013050113+002013060804+042013060904+032013061014+022013061114+012013061214+002013091915+002013092015-012013092115-022013092205-032013092906+022013100116+002013100216-012013100316-022013100416-032013100516-042013100616-052013100716-062014010110+002014012601+052014013111+002014020111-012014020211-022014020311-032014020411-042014020511-052014020611-062014020801-082014040512+002014040612-012014040712-022014050113+002014050213-012014050313-022014050403-032014053114+022014060114+012014060214+002014090615+022014090715+012014090815+002014092806+032014100116+002014100216-012014100316-022014100416+002014100516-042014100616-052014100716-062014101106-102015010110+002015010210-012015010310-022015010400-032015021501+042015021811+012015021911+002015022011-012015022111-022015022211-032015022311-042015022411-052015022801-092015040412+012015040512+002015040612-012015050113+002015050213-012015050313-022015062014+002015062114-012015062214-022015090318+002015090418-012015090518-022015090608-032015092615+012015092715+002015100116+002015100216-012015100316-022015100416+002015100516-042015100616-052015100716-062015101006-092016010110+002016010210-012016010310-022016020601+022016020711+012016020811+002016020911-012016021011-022016021111-032016021211-042016021311-052016021401-062016040212+022016040312+012016040412+002016043013+012016050113+002016050213-012016060914+002016061014-012016061114-022016061204-032016091515+002016091615-012016091715-022016091805-032016100116+002016100216-012016100316-022016100416-032016100516-042016100616-052016100716-062016100806-072016100906-082016123110+012017010110+002017010210-012017012201+062017012711+012017012811+002017012911-012017013011-022017013111-032017020111-042017020211-052017020401-072017040102+032017040212+022017040312+012017040412+002017042913+022017043013+012017050113+002017052704+032017052814+022017052914+012017053014+002017093006+012017100116+002017100216-012017100316-022017100415+002017100516-042017100616-052017100716-062017100816-072017123010+022017123110+012018010110+002018021101+052018021511+012018021611+002018021711-012018021811-022018021911-032018022011-042018022111-052018022401-082018040512+002018040612-012018040712-022018040802-032018042803+032018042913+022018043013+012018050113+002018061614+022018061714+012018061814+002018092215+022018092315+012018092415+002018092906+022018093006+012018100116+002018100216-012018100316-022018100416-032018100516-042018100616-052018100716-062018122900+032018123010+022018123110+012019010110+002019020201+032019020301+022019020411+012019020511+002019020611-012019020711-022019020811-032019020911-042019021011-052019040512+002019040612-012019040712-022019042803+032019050113+002019050213-012019050313-022019050413-032019050503-042019060714+002019060814-012019060914-022019091315+002019091415-012019091515-022019092906+022019100116+002019100216-012019100316-022019100416-032019100516-042019100616-052019100716-062019101206-112020010110+002020011901+062020012411+012020012511+002020012611-012020012711-022020012811-032020012911-042020013011-052020013111-062020020111-072020020211-082020040412+002020040512-012020040612-022020042603+052020050113+002020050213-012020050313-022020050413-032020050513-042020050903-082020062514+002020062614-012020062714-022020062804-032020092707+042020100117+002020100216-012020100316-022020100416-032020100516-042020100616-052020100716-062020100816-072020101006-092021010110+002021010210-012021010310-022021020701+052021021111+012021021211+002021021311-012021021411-022021021511-032021021611-042021021711-052021022001-082021040312+012021040412+002021040512-012021042503+062021050113+002021050213-012021050313-022021050413-032021050513-042021050803-072021061214+022021061314+012021061414+002021091805+032021091915+022021092015+012021092115+002021092606+052021100116+002021100216-012021100316-022021100416-032021100516-042021100616-052021100716-062021100906-082022010110+002022010210-012022010310-022022012901+032022013001+022022013111+012022020111+002022020211-012022020311-022022020411-032022020511-042022020611-052022040202+032022040312+022022040412+012022040512+002022042403+072022043013+012022050113+002022050213-012022050313-022022050413-032022050703-062022060314+002022060414-012022060514-022022091015+002022091115-012022091215-022022100116+002022100216-012022100316-022022100416-032022100516-042022100616-052022100716-062022100806-072022100906-082022123110+012023010110+002023010210-012023012111+012023012211+002023012311-012023012411-022023012511-032023012611-042023012711-052023012801-062023012901-072023040512+002023042303+082023042913+022023043013+012023050113+002023050213-012023050313-022023050603-052023062214+002023062314-012023062414-022023062504-032023092915+002023093016+012023100116+002023100216-012023100316-022023100416-032023100516-042023100616-052023100706-062023100806-072023123010+022023123110+012024010110+002024020401+062024021011+002024021111-012024021211-022024021311-032024021411-042024021511-052024021611-062024021711-072024021801-082024040412+002024040512-012024040612-022024040702-032024042803+032024050113+002024050213-012024050313-022024050413-032024050513-042024051103-102024060814+022024060914+012024061014+002024091405+032024091515+022024091615+012024091715+002024092906+022024100116+002024100216-012024100316-022024100416-032024100516-042024100616-052024100716-062024101206-112025010110+002025012601+032025012811+012025012911+002025013011-012025013111-022025020111-032025020211-032025020311-042025020411-052025020801-092025040412+002025040512-012025040612-022025042703+042025050113+002025050213-012025050313-022025050413-032025050513-042025053114+002025060114-012025060214-022025092807+032025100117+002025100217-012025100317-022025100417-032025100517-042025100617-052025100717-062025100817-072025101107-102026010110+002026010210-012026010310-022026010400-032026021401+032026021511+022026021611+012026021711+002026021811-012026021911-022026022011-032026022111-042026022211-052026022311-062026022801-112026040412+012026040512+002026040612-012026050113+002026050213-012026050313-022026050413-032026050513-042026050903-082026061914+002026062014-012026062114-022026092006+112026092515+002026092615-012026092715-022026100116+002026100216-012026100316-022026100416-032026100516-042026100616-052026100716-062026101006-092027010110+002027010210-012027010310-022027013101+062027020511+012027020611+002027020711-012027020811-022027020911-032027021011-042027021111-052027021211-062027021311-072027021401-082027040312+022027040412+012027040512+002027050113+002027050213-012027050313-022027050413-032027050513-042027050803-072027060914+002027091515+002027092606+052027100116+002027100216-012027100316-022027100416-032027100516-042027100616-052027100716-062027100906-08";

    SolarDay LegalHoliday::compute_target(const std::string &data) const {
        const int offset = std::stoi(data.substr(data.length()-2));
        return day.next('-' == data[10] ? -offset : offset);
    }

    std::optional<LegalHoliday> LegalHoliday::from_ymd(const int year, const int month, const int day) {
        const std::string buffer = std::format("{:04}{:02}{:02}", year, month, day);
        const std::regex re(buffer + "[0-1][0-8][\\+|-]\\d{2}");
        if (std::smatch match; std::regex_search(DATA, match, re)) {
            const std::string data= match[0];
            return LegalHoliday(year, month, day, data);
        }
        return std::nullopt;
    }

    SolarDay LegalHoliday::get_day() const {
        return day;
    }

    SolarDay LegalHoliday::get_target() const {
        return target;
    }

    bool LegalHoliday::is_work() const {
        return work;
    }

    std::string LegalHoliday::get_name() const {
        return name;
    }

    std::string LegalHoliday::to_string() const {
        return day.to_string() + " " + name + "(" + (work ? "班" : "休") + ")";
    }

    std::optional<LegalHoliday> LegalHoliday::next(int n) const {
        int year = day.get_year();
        int month = day.get_month();
        if (n == 0) {
            return from_ymd(year, month, day.get_day()).value();
        }
        auto data = std::vector<std::string>();
        auto today = std::format("{:04}{:02}{:02}", year, month, day.get_day());
        std::string buffer_y = std::format("{:04}", year);
        std::regex re(buffer_y + R"(\d{4}[0-1][0-8][\+|-]\d{2})");
        std::smatch match;
        auto search_start(DATA.cbegin());
        while (std::regex_search(search_start, DATA.cend(), match, re)) {
            data.push_back(match[0]);
            search_start = match[0].second;
        }
        int index = -1;
        int size = static_cast<int>(data.size());
        for (int i = 0; i < size; i++) {
            if (equal(today.begin(), today.end(), data[i].begin())) {
                index = i;
                break;
            }
        }
        if (index == -1) {
            return std::nullopt;
        }
        index += n;
        int y = year;
        if (n > 0) {
            while (index >= size) {
                index -= size;
                y += 1;
                data.clear();
                buffer_y = std::format("{:04}", y);
                std::regex r(buffer_y + R"(\d{4}[0-1][0-8][\+|-]\d{2})");
                auto start(DATA.cbegin());
                while (std::regex_search(start, DATA.cend(), match, r)) {
                    data.push_back(match[0]);
                    start = match[0].second;
                }
                size = static_cast<int>(data.size());
                if (size < 1) {
                    return std::nullopt;
                }
            }
        } else {
            while (index < 0) {
                y -= 1;
                data.clear();
                buffer_y = std::format("{:04}", y);
                std::regex r(buffer_y + R"(\d{4}[0-1][0-8][\+|-]\d{2})");
                auto start(DATA.cbegin());
                while (std::regex_search(start, DATA.cend(), match, r)) {
                    data.push_back(match[0]);
                    start = match[0].second;
                }
                size = static_cast<int>(data.size());
                if (size < 1) {
                    return std::nullopt;
                }
                index += size;
            }
        }
        std::string d = data[index];
        return LegalHoliday(std::stoi(d.substr(0, 4)), std::stoi(d.substr(4, 2)), std::stoi(d.substr(6, 2)), d);
    }

    int AbstractFestival::get_index() const {
        return index;
    }

    DayUnit AbstractFestival::get_day() const {
        return day;
    }

    std::string AbstractFestival::get_name() const {
        return event.get_name();
    }

    const std::vector<std::string> SolarFestival::NAMES = {
        "元旦", "妇女节", "植树节", "劳动节", "青年节", "儿童节", "建党节", "建军节", "教师节", "国庆节"
    };

    std::string SolarFestival::DATA = "0VV__0Ux0Xc__0Ux0Xg__0_Q0ZV__0Ux0ZY__0Ux0aV__0Ux0bV__0Uo0cV__0Ug0de__0_V0eV__0Ux";

    std::optional<SolarFestival> SolarFestival::from_index(const int year, const int index) {
        if (index < 0 || static_cast<std::size_t>(index) >= NAMES.size()) {
            return std::nullopt;
        }
        const int start = index * 8;
        const auto e = Event(NAMES[index], "@" + DATA.substr(start, 8));
        if (year < e.get_start_year()) {
            return std::nullopt;
        }
        return SolarFestival(index, e, SolarDay::from_ymd(year, e.get_value(2), e.get_value(3)));
    }

    std::optional<SolarFestival> SolarFestival::from_ymd(const int year, const int month, const int day) {
        const SolarDay d = SolarDay::from_ymd(year, month, day);
        const int size = static_cast<int>(NAMES.size());
        for (int i = 0; i < size; i++) {
            const int start = i * 8;
            if (const auto e = Event(NAMES[i], "@" + DATA.substr(start, 8)); d.get_year() >= e.get_start_year() && d.get_month() == e.get_value(2) && d.get_day() == e.get_value(3)) {
                return SolarFestival(i, e, d);
            }
        }
        return std::nullopt;
    }

    std::optional<SolarFestival> SolarFestival::next(const int n) const {
        const int size = static_cast<int>(NAMES.size());
        const int i = index + n;
        return from_index((day.get_year() * size + i) / size, index_of(i, size));
    }

    SolarDay SolarFestival::get_day() const {
        return SolarDay::from_ymd(day.get_year(), day.get_month(), day.get_day());
    }

    int SolarFestival::get_start_year() const {
        return event.get_start_year();
    }

    std::string SolarFestival::to_string() const {
        return get_day().to_string() + " " + get_name();
    }

    const std::vector<std::string> LunarFestival::NAMES = {
        "春节", "元宵节", "龙头节", "上巳节", "清明节", "端午节", "七夕节", "中元节", "中秋节", "重阳节", "冬至节", "腊八节", "除夕"
    };

    std::string LunarFestival::DATA = "2VV__0002Vj__0002WW__0002XX__0003b___0002ZZ__0002bb__0002bj__0002cj__0002dd__0003s___0002gc__0002hV_U000";

    std::optional<LunarFestival> LunarFestival::from_index(const int year, const int index) {
        if (index < 0 || static_cast<std::size_t>(index) >= NAMES.size()) {
            return std::nullopt;
        }
        const int start = index * 8;
        const auto e = Event(NAMES[index], "@" + DATA.substr(start, 8));
        const EventType t = e.get_type();
        if (t == EventType::LUNAR_DAY) {
            const std::array<int, 2> m = e.get_month(year);
            const LunarDay d = LunarDay::from_ymd(m[0], m[1], e.get_value(3));
            const int offset = e.get_value(5);
            return LunarFestival(index, e, 0 == offset ? d : d.next(offset));
        }
        if (t == EventType::TERM_DAY) {
            return LunarFestival(index, e, SolarTerm::from_index(year, e.get_value(2)).get_solar_day().get_lunar_day());
        }
        return std::nullopt;
    }

    std::optional<LunarFestival> LunarFestival::from_ymd(int year, int month, int day) {
        const LunarDay d = LunarDay::from_ymd(year, month, day);
        const int size = static_cast<int>(NAMES.size());
        for (int i = 0; i < size; i++) {
            const int start = i * 8;
            const auto e = Event(NAMES[i], "@" + DATA.substr(start, 8));
            const EventType t = e.get_type();
            if (t == EventType::LUNAR_DAY) {
                if (const int offset = e.get_value(5); 0 == offset) {
                    if (d.get_month() == e.get_value(2) && d.get_day() == e.get_value(3)) {
                        return LunarFestival(i, e, d);
                    }
                } else {
                    std::array<int, 2> m = e.get_month(d.get_year());
                    if (LunarDay next = d.next(-offset); next.get_year() == m[0] && next.get_month() == m[1] && next.get_day() == e.get_value(3)) {
                        return LunarFestival(i, e, d);
                    }
                }
            }
            if (t == EventType::TERM_DAY) {
                if (SolarTermDay term = d.get_solar_day().get_term_day(); term.get_day_index() == 0 && term.get_solar_term().get_index() == e.get_value(2) % 24) {
                    return LunarFestival(i, e, d);
                }
            }
        }
        return std::nullopt;
    }

    std::optional<LunarFestival> LunarFestival::next(const int n) const {
        const int size = static_cast<int>(NAMES.size());
        const int i = index + n;
        return from_index((day.get_year() * size + i) / size, index_of(i, size));
    }

    LunarDay LunarFestival::get_day() const {
        return LunarDay::from_ymd(day.get_year(), day.get_month(), day.get_day());
    }

    std::optional<SolarTerm> LunarFestival::get_solar_term() const {
        if (const SolarTermDay t = get_day().get_solar_day().get_term_day(); t.get_day_index() == 0) {
            return t.get_solar_term();
        }
        return std::nullopt;
    }

    std::string LunarFestival::to_string() const {
        return get_day().to_string() + " " + get_name();
    }

    const std::vector<std::string> RabByungElement::NAMES = {
        "木", "火", "土", "铁", "水"
    };

    RabByungElement RabByungElement::from_index(const int index) {
        return RabByungElement(index);
    }

    RabByungElement RabByungElement::from_name(const std::string &name) {
        return RabByungElement(name);
    }

    RabByungElement RabByungElement::next(const int n) const {
        return from_index(next_index(n));
    }

    bool RabByungElement::equals(const RabByungElement &other) const {
        return to_string() == other.to_string();
    }

    RabByungElement RabByungElement::get_reinforce() const {
        return next(1);
    }

    RabByungElement RabByungElement::get_restrain() const {
        return next(2);
    }

    RabByungElement RabByungElement::get_reinforced() const {
        return next(-1);
    }

    RabByungElement RabByungElement::get_restrained() const {
        return next(-2);
    }

    void RabByungYear::validate(const int year) {
        validate_range(year, 1027, 9999, "rab-byung year");
    }

    RabByungYear RabByungYear::from_sixty_cycle(const int rab_byung_index, const SixtyCycle& sixty_cycle) {
        return RabByungYear(rab_byung_index, sixty_cycle.get_heaven_stem().get_element().get_index(), sixty_cycle.get_earth_branch().get_zodiac().get_index());
    }

    RabByungYear RabByungYear::from_element_zodiac(const int rab_byung_index, const RabByungElement& element, const Zodiac& zodiac) {
        return RabByungYear(rab_byung_index, element.get_index(), zodiac.get_index());
    }

    RabByungYear RabByungYear::from_year(const int year) {
        validate(year);
        return from_sixty_cycle((year - 1024) / 60, SixtyCycle::from_index(year - 4));
    }

    int RabByungYear::get_rab_byung_index() const {
        return rab_byung_index;
    }

    SixtyCycle RabByungYear::get_sixty_cycle() const {
        return SixtyCycle::from_index(6 * (element_index * 2 + zodiac_index % 2) - 5 * zodiac_index);
    }

    Zodiac RabByungYear::get_zodiac() const {
        return Zodiac::from_index(zodiac_index);
    }

    RabByungElement RabByungYear::get_element() const {
        return RabByungElement::from_index(element_index);
    }

    std::string RabByungYear::get_name() const {
        int n = rab_byung_index + 1;
        std::string s;
        int pos = 0;
        while (n > 0) {
            const std::string digits[] = {"零", "一", "二", "三", "四", "五", "六", "七", "八", "九"};
            if (const int digit = n % 10; digit > 0) {
                const std::string units[] = {"", "十", "百"};
                s.insert(0, digits[digit] + units[pos]);
            } else if (!s.empty()) {
                s.insert(0, digits[digit]);
            }
            n /= 10;
            pos++;
        }
        if (s.rfind("一十", 0) == 0) {
            const std::string target = "一";
            s.erase(0, target.length());
        }
        return "第" + s + "饶迥" + get_element().to_string() + get_zodiac().to_string() + "年";
    }

    RabByungYear RabByungYear::next(const int n) const {
        return from_year(get_year() + n);
    }

    int RabByungYear::get_year() const {
        return 1024 + rab_byung_index * 60 + get_sixty_cycle().get_index();
    }

    int RabByungYear::get_leap_month() const {
        int y = 1;
        int m = 4;
        int t = 1;
        const int current_year = get_year();
        while (y < current_year) {
            const int i = m + 31 + t;
            y += 2;
            m = i - 23;
            if (i > 35) {
                y += 1;
                m -= 12;
            }
            t = 1 - t;
        }
        return y == current_year ? m : 0;
    }

    SolarYear RabByungYear::get_solar_year() const {
        return SolarYear::from_year(get_year());
    }

    int RabByungYear::get_month_count() const {
        return get_leap_month() < 1 ? 12 : 13;
    }

    RabByungMonth RabByungYear::get_first_month() const {
        return RabByungMonth(get_year(), 1);
    }

    std::vector<RabByungMonth> RabByungYear::get_months() const {
        auto l = std::vector<RabByungMonth>();
        const int leap_month = get_leap_month();
        const int y = get_year();
        for (int i = 1; i < 13; i++) {
            l.emplace_back(y, i);
            if (i == leap_month) {
                l.emplace_back(y, -i);
            }
        }
        return l;
    }

    std::map<int, std::vector<int>> RabByungMonth::DAYS = std::map<int, std::vector<int>>();

    const std::vector<std::string> RabByungMonth::ALIAS = {
        "神变月", "苦行月", "具香月", "萨嘎月", "作净月", "明净月", "具醉月", "具贤月", "天降月", "持众月", "庄严月", "满意月"
    };

    void RabByungMonth::validate(const int year, const int month) {
        if (month == 0 || month > 12 || month < -12) {
            throw std::invalid_argument("illegal rab-byung month: " + std::to_string(month));
        }
        if (year < 1950 || year > 2050) {
            throw std::invalid_argument("rab-byung year " + std::to_string(year) + " must between 1950 and 2050");
        }
        const bool leap = month < 0;
        const int m = std::abs(month);
        if (year == 1950 && m < 12) {
            throw std::invalid_argument("month " + std::to_string(month) + " must be 12 in rab-byung year " + std::to_string(year));
        }
        if (leap && m != RabByungYear::from_year(year).get_leap_month()) {
            throw std::invalid_argument("illegal leap month " + std::to_string(m) + " in rab-byung year " + std::to_string(year));
        }
    }

    RabByungMonth RabByungMonth::from_ym(const int year, const int month) {
        return RabByungMonth(year, month);
    }

    RabByungYear RabByungMonth::get_rab_byung_year() const {
        return RabByungYear::from_year(year);
    }

    int RabByungMonth::get_month_with_leap() const {
        return leap ? -month : month;
    }

    int RabByungMonth::get_index_in_year() const {
        int index = month - 1;
        if (leap) {
            index += 1;
        } else {
            if (const int leap_month = get_rab_byung_year().get_leap_month(); leap_month > 0 && month > leap_month) {
                index += 1;
            }
        }
        return index;
    }

    bool RabByungMonth::is_leap() const {
        return leap;
    }

    std::string RabByungMonth::get_name() const {
        return (leap ? "闰" : "") + LunarMonth::NAMES[month - 1];
    }

    std::string RabByungMonth::get_alias() const {
        return (leap ? "闰" : "") + ALIAS[month - 1];
    }

    std::string RabByungMonth::to_string() const {
        return get_rab_byung_year().to_string() + get_name();
    }

    RabByungMonth RabByungMonth::next(const int n) const {
        if (n == 0) {
            return from_ym(get_year(), get_month_with_leap());
        }
        int m = get_index_in_year() + 1 + n;
        RabByungYear y = get_rab_byung_year();
        if (n > 0) {
            int month_count = y.get_month_count();
            while (m > month_count) {
                m -= month_count;
                y = y.next(1);
                month_count = y.get_month_count();
            }
        } else {
            while (m <= 0) {
                y = y.next(-1);
                m += y.get_month_count();
            }
        }
        bool is_leap = false;
        if (const int leap_month = y.get_leap_month(); leap_month > 0) {
            if (m == leap_month + 1) {
                is_leap = true;
            }
            if (m > leap_month) {
                m--;
            }
        }
        return from_ym(y.get_year(), is_leap ? -m : m);
    }

    int RabByungMonth::get_day_count() const {
        return 30 + static_cast<int>(get_leap_days().size()) - static_cast<int>(get_miss_days().size());
    }

    std::vector<int> RabByungMonth::get_special_days() const {
        if (const auto it = DAYS.find(get_year() * 13 + get_index_in_year()); it != DAYS.end()) {
            return it->second;
        }
        return {};
    }

    std::vector<int> RabByungMonth::get_leap_days() const {
        auto l = std::vector<int>();
        const auto days = get_special_days();
        for (const int d : days) {
            if (d > 0) {
                l.push_back(d);
            }
        }
        return l;
    }

    std::vector<int> RabByungMonth::get_miss_days() const {
        auto l = std::vector<int>();
        const auto days = get_special_days();
        for (const int d : days) {
            if (d < 0) {
                l.push_back(-d);
            }
        }
        return l;
    }

    bool RabByungMonth::equals(const RabByungMonth &other) const {
        return to_string() == other.to_string();
    }

    RabByungDay RabByungMonth::get_first_day() const {
        return RabByungDay(get_year(), get_month_with_leap(), 1);
    }

    std::vector<RabByungDay> RabByungMonth::get_days() const {
        auto l = std::vector<RabByungDay>();
        auto miss_days = get_miss_days();
        auto leap_days = get_leap_days();
        const int y = get_year();
        const int m = get_month_with_leap();
        for (int i = 1; i < 31; i++) {
            if (std::find(miss_days.begin(), miss_days.end(), i) != miss_days.end()) {
                continue;
            }
            l.emplace_back(y, m, i);
            if (std::find(leap_days.begin(), leap_days.end(), i) != leap_days.end()) {
                l.emplace_back(y, m, -i);
            }
        }
        return l;
    }

    const std::vector<std::string> RabByungDay::NAMES = {
        "初一", "初二", "初三", "初四", "初五", "初六", "初七", "初八", "初九", "初十", "十一", "十二", "十三", "十四", "十五", "十六", "十七", "十八", "十九", "二十", "廿一", "廿二", "廿三", "廿四", "廿五", "廿六", "廿七", "廿八", "廿九", "三十"
    };

    void RabByungDay::validate(const int year, const int month, const int day) {
        if (day == 0 || day < -30 || day > 30) {
            throw std::invalid_argument("illegal day " + std::to_string(day) + " in " + std::to_string(month));
        }
        const RabByungMonth m = RabByungMonth::from_ym(year, month);
        const bool leap = day < 0;
        const int d = std::abs(day);
        if (leap) {
            if (std::vector<int> l = m.get_leap_days(); std::find(l.begin(), l.end(), d) == l.end()) {
                throw std::invalid_argument("illegal leap day " + std::to_string(d) + " in " + m.to_string());
            }
        }
        if (!leap) {
            if (std::vector<int> l = m.get_miss_days(); std::find(l.begin(), l.end(), d) != l.end()) {
                throw std::invalid_argument("illegal day " + std::to_string(d) + " in " + m.to_string());
            }
        }
    }

    RabByungDay RabByungDay::from_ymd(const int year, const int month, const int day) {
        return RabByungDay(year, month, day);
    }

    RabByungDay RabByungDay::from_solar_day(const SolarDay& solar_day) {
        int days = solar_day.subtract(SolarDay::from_ymd(1951, 1, 8));
        RabByungMonth m = RabByungMonth::from_ym(1950, 12);
        int count = m.get_day_count();
        while (days >= count) {
            days -= count;
            m = m.next(1);
            count = m.get_day_count();
        }
        int day = days + 1;
        for (const int d : m.get_special_days()) {
            if (d < 0) {
                if (day >= -d) {
                    day++;
                }
            } else if (d > 0) {
                if (day == d + 1) {
                    day = -d;
                    break;
                }
                if (day > d + 1) {
                    day--;
                }
            }
        }
        return RabByungDay(m.get_year(), m.get_month_with_leap(), day);
    }

    RabByungMonth RabByungDay::get_rab_byung_month() const {
        return RabByungMonth::from_ym(year, month);
    }

    bool RabByungDay::is_leap() const {
        return leap;
    }

    int RabByungDay::get_day_with_leap() const {
        return leap ? -day : day;
    }

    std::string RabByungDay::get_name() const {
        return (leap ? "闰" : "") + NAMES[day - 1];
    }

    std::string RabByungDay::to_string() const {
        return get_rab_byung_month().to_string() + get_name();
    }

    int RabByungDay::subtract(const RabByungDay& target) const {
        return get_solar_day().subtract(target.get_solar_day());
    }

    SolarDay RabByungDay::get_solar_day() const {
        RabByungMonth m = RabByungMonth::from_ym(1950, 12);
        const RabByungMonth cm = get_rab_byung_month();
        int n = 0;
        while (!m.equals(cm)) {
            n += m.get_day_count();
            m = m.next(1);
        }
        int t = day;
        for (const int d : m.get_special_days()) {
            if (d < 0) {
                if (t > -d) {
                    t--;
                }
            } else if (d > 0) {
                if (t > d) {
                    t++;
                }
            }
        }
        if (leap) {
            t++;
        }
        return SolarDay::from_ymd(1951, 1, 7).next(n + t);
    }

    RabByungDay RabByungDay::next(const int n) const {
        return get_solar_day().next(n).get_rab_byung_day();
    }

    int Event::get_char_index(const int index) const {
        return static_cast<int>(EventManager::CHARS.find(data[index]));
    }

    int Event::get_value(const int index) const {
        return get_char_index(index) - 31;
    }

    std::array<int, 2> Event::get_month(const int year) const {
        int y = year;
        int m = get_value(2);
        if (m > 12) {
            m = 1;
            y += 1;
        }
        return {y, m};
    }

    void Event::validate(const std::string &data) {
        if (data.empty()) {
            throw std::invalid_argument("illegal event data: empty");
        }
        if (data.length() != 9) {
            throw std::invalid_argument("illegal event data: " + data);
        }
    }

    EventBuilder Event::builder() {
        return {};
    }

    std::optional<Event> Event::from_name(const std::string &name) {
        const std::regex re(EventManager::REGEX + name);
        if (std::smatch match; std::regex_search(EventManager::DATA, match, re) && match.size() > 1) {
            return Event(name, match.str(1));
        }
        return std::nullopt;
    }

    std::vector<Event> Event::from_solar_day(const SolarDay &d) {
        std::vector<Event> l;
        for (const auto &e: all()) {
            if (auto t = e.get_solar_day(d.get_year()); t && d.equals(t.value())) {
                l.push_back(e);
            }
        }
        return l;
    }

    std::vector<Event> Event::all() {
        std::vector<Event> l;
        const std::regex re(EventManager::REGEX + ".[^@]+");
        std::smatch match;
        auto start = EventManager::DATA.cbegin();
        while (std::regex_search(start, EventManager::DATA.cend(), match, re)) {
            if (match.size() > 2) {
                l.emplace_back(match.str(2), match.str(1));
            }
            start = match[0].second;
        }
        return l;
    }

    EventType Event::get_type() const {
        switch (get_char_index(1)) {
            case 1:
                return EventType::SOLAR_WEEK;
            case 2:
                return EventType::LUNAR_DAY;
            case 3:
                return EventType::TERM_DAY;
            case 4:
                return EventType::TERM_HS;
            case 5:
                return EventType::TERM_EB;
            default: ;
        }
        return EventType::SOLAR_DAY;
    }

    std::string Event::get_name() const {
        return name;
    }

    std::string Event::get_data() const {
        return data;
    }

    int Event::get_start_year() const {
        int n = 0;
        const int size = static_cast<int>(EventManager::CHARS.length());
        for (int i = 0; i < 3; ++i) {
            n = n * size + get_char_index(6 + i);
        }
        return n;
    }

    std::optional<SolarDay> Event::get_solar_day(int year) const {
        if (year < get_start_year()) {
            return std::nullopt;
        }
        std::optional<SolarDay> d;
        switch (get_type()) {
            case EventType::SOLAR_DAY:
                d = get_solar_day_by_solar_day(year);
                break;
            case EventType::SOLAR_WEEK:
                d = get_solar_day_by_week(year);
                break;
            case EventType::LUNAR_DAY:
                d = get_solar_day_by_lunar_day(year);
                break;
            case EventType::TERM_DAY:
                d = get_solar_day_by_term(year);
                break;
            case EventType::TERM_HS:
                d = get_solar_day_by_term_heaven_stem(year);
                break;
            case EventType::TERM_EB:
                d = get_solar_day_by_term_earth_branch(year);
                break;
        }
        if (!d) {
            return std::nullopt;
        }
        const int offset = get_value(5);
        return offset == 0 ? d : d->next(offset);
    }

    std::optional<SolarDay> Event::get_solar_day_by_solar_day(const int year) const {
        const std::array<int, 2> month = get_month(year);
        const int y = month[0];
        const int m = month[1];
        const int d = get_value(3);
        const int delay = get_value(4);
        if (const int last_day = SolarMonth::from_ym(y, m).get_day_count(); d > last_day) {
            if (delay == 0) {
                return std::nullopt;
            }
            if (delay < 0) {
                return SolarDay::from_ymd(y, m, d + delay);
            }
            return SolarDay::from_ymd(y, m, last_day).next(delay);
        }
        return SolarDay::from_ymd(y, m, d);
    }

    std::optional<SolarDay> Event::get_solar_day_by_lunar_day(const int year) const {
        const std::array<int, 2> month = get_month(year);
        const int y = month[0];
        const int m = month[1];
        const int d = get_value(3);
        const int delay = get_value(4);
        if (const int last_day = LunarMonth::from_ym(y, m).get_day_count(); d > last_day) {
            if (delay == 0) {
                return std::nullopt;
            }
            if (delay < 0) {
                return LunarDay::from_ymd(y, m, d + delay).get_solar_day();
            }
            return LunarDay::from_ymd(y, m, last_day).get_solar_day().next(delay);
        }
        return LunarDay::from_ymd(y, m, d).get_solar_day();
    }

    std::optional<SolarDay> Event::get_solar_day_by_week(const int year) const {
        // 第几个星期
        const int n = get_value(3);
        if (n == 0) {
            return std::nullopt;
        }
        const SolarMonth m = SolarMonth::from_ym(year, get_value(2));
        // 星期几
        const int w = get_value(4);
        if (n > 0) {
            const SolarDay d = m.get_first_day();
            return d.next(d.get_week().steps_to(w) + 7 * n - 7);
        }
        const SolarDay d = SolarDay::from_ymd(year, m.get_month(), m.get_day_count());
        return d.next(d.get_week().steps_back_to(w) + 7 * n + 7);
    }

    std::optional<SolarDay> Event::get_solar_day_by_term(const int year) const {
        const SolarDay d = SolarTerm::from_index(year, get_value(2)).get_solar_day();
        const int offset = get_value(4);
        return offset == 0 ? d : d.next(offset);
    }

    std::optional<SolarDay> Event::get_solar_day_by_term_heaven_stem(const int year) const {
        const auto d = get_solar_day_by_term(year);
        if (!d) return std::nullopt;
        return d->next(d->get_lunar_day().get_sixty_cycle().get_heaven_stem().steps_to(get_value(3)));
    }

    std::optional<SolarDay> Event::get_solar_day_by_term_earth_branch(const int year) const {
        const auto d = get_solar_day_by_term(year);
        if (!d) return std::nullopt;
        return d->next(d->get_lunar_day().get_sixty_cycle().get_earth_branch().steps_to(get_value(3)));
    }

    EventBuilder EventBuilder::name(const std::string &name) {
        this->_name = name;
        return *this;
    }

    char EventBuilder::get_char(const int index) {
        return EventManager::CHARS[index];
    }

    EventBuilder &EventBuilder::set_value(const int index, const int n) {
        data[index] = EventManager::CHARS[31 + n];
        return *this;
    }

    char EventBuilder::encode_type(const EventType &type) {
        int i = 0;
        switch (type) {
            case EventType::SOLAR_WEEK:
                i = 1;
                break;
            case EventType::LUNAR_DAY:
                i = 2;
                break;
            case EventType::TERM_DAY:
                i = 3;
                break;
            case EventType::TERM_HS:
                i = 4;
                break;
            case EventType::TERM_EB:
                i = 5;
                break;
            default: ;
        }
        return get_char(i);
    }

    EventBuilder &EventBuilder::content(const EventType type, const int a, const int b, const int c) {
        data[1] = encode_type(type);
        return set_value(2, a).set_value(3, b).set_value(4, c);
    }

    EventBuilder EventBuilder::solar_day(const int solar_month, const int solar_day, const int delay_days) {
        return content(EventType::SOLAR_DAY, solar_month, solar_day, delay_days);
    }

    EventBuilder EventBuilder::lunar_day(const int lunar_month, const int lunar_day, const int delay_days) {
        return content(EventType::LUNAR_DAY, lunar_month, lunar_day, delay_days);
    }

    EventBuilder EventBuilder::solar_week(const int solar_month, const int week_index, const int week) {
        return content(EventType::SOLAR_WEEK, solar_month, week_index, week);
    }

    EventBuilder EventBuilder::term_day(const int term_index, const int delay_days) {
        return content(EventType::TERM_DAY, term_index, 0, delay_days);
    }

    EventBuilder EventBuilder::term_heaven_stem(const int term_index, const int heaven_stem_index,
                                                 const int delay_days) {
        return content(EventType::TERM_HS, term_index, heaven_stem_index, delay_days);
    }

    EventBuilder EventBuilder::term_earth_branch(const int term_index, const int earth_branch_index,
                                                  const int delay_days) {
        return content(EventType::TERM_EB, term_index, earth_branch_index, delay_days);
    }

    EventBuilder EventBuilder::start_year(const int year) {
        const int size = static_cast<int>(EventManager::CHARS.length());
        int n = year;
        for (int i = 0; i < 3; ++i) {
            data[8 - i] = get_char(n % size);
            n /= size;
        }
        return *this;
    }

    EventBuilder EventBuilder::offset(const int days) {
        return set_value(5, days);
    }

    Event EventBuilder::build() const {
        return Event(_name, std::string(data.data(), data.size()));
    }

    const std::string EventManager::CHARS = "0123456789ABCDEFGHIJKLMNOPQRSTU_VWXYZabcdefghijklmnopqrstuvwxyz";
    const std::string EventManager::REGEX = "(@[0-9A-Za-z_]{8})";
    std::string EventManager::DATA;

    void EventManager::remove(const std::string &name) {
        const std::regex re(REGEX + name);
        DATA = std::regex_replace(DATA, re, "");
    }

    void EventManager::save_or_update(const std::string &name, const std::string &data) {
        if (const std::regex re(REGEX + name); std::regex_search(DATA, re)) {
            DATA = std::regex_replace(DATA, re, data);
        } else {
            DATA += data;
        }
    }

    void EventManager::update(const std::string &name, const Event &event) {
        const std::string data = event.get_data() + (event.get_name().empty() ? name : event.get_name());
        save_or_update(name, data);
    }

    void EventManager::update_data(const std::string &name, const std::string &data) {
        Event::validate(data);
        save_or_update(name, data);
    }

    void HijriYear::validate(const int year) {
        validate_range(year, -640, 9666, "hijri year");
    }

    HijriYear HijriYear::from_year(const int year) {
        return HijriYear(year);
    }

    int HijriYear::get_day_count() const {
        return is_leap() ? 355 : 354;
    }

    bool HijriYear::is_leap() const {
        const int i = index_of(year - 1, 30);
        return i == 1 || i == 4 || i == 6 || i == 9 || i == 12 || i == 15 || i == 17 || i == 20 || i == 23 || i == 25 || i == 28;
    }

    std::string HijriYear::get_name() const {
        return std::to_string(year) + "年";
    }

    HijriYear HijriYear::next(const int n) const {
        return from_year(year + n);
    }

    std::vector<HijriMonth> HijriYear::get_months() const {
        auto l = std::vector<HijriMonth>();
        for (int i = 1; i < 13; i++) {
            l.push_back(HijriMonth::from_ym(year, i));
        }
        return l;
    }

    HijriMonth HijriYear::get_first_month() const {
        return HijriMonth::from_ym(year, 1);
    }

    const std::vector<std::string> HijriMonth::NAMES = {
        "穆哈兰姆月", "色法尔月", "赖比尔·敖外鲁月", "赖比尔·阿色尼月", "主马达·敖外鲁月", "主马达·阿色尼月", "赖哲卜月", "舍尔邦月", "赖买丹月", "闪瓦鲁月", "都尔喀尔德月", "都尔黑哲月"
    };

    void HijriMonth::validate(const int year, const int month) {
        validate_range(month, 1, 12, "hijri month");
        HijriYear::validate(year);
    }

    HijriMonth HijriMonth::from_ym(const int year, const int month) {
        return HijriMonth(year, month);
    }

    HijriYear HijriMonth::get_hijri_year() const {
        return HijriYear::from_year(year);
    }

    int HijriMonth::get_day_count() const {
        int d = month % 2 == 0 ? 29 : 30;
        if (month == 12 && get_hijri_year().is_leap()) {
            d++;
        }
        return d;
    }

    int HijriMonth::get_index_in_year() const {
        return month - 1;
    }

    std::string HijriMonth::get_name() const {
        return NAMES[get_index_in_year()];
    }

    std::string HijriMonth::to_string() const {
        return get_hijri_year().to_string() + get_name();
    }

    HijriMonth HijriMonth::next(const int n) const {
        const int i = month - 1 + n;
        return from_ym((year * 12 + i) / 12, index_of(i, 12) + 1);
    }

    std::vector<HijriDay> HijriMonth::get_days() const {
        const int size = get_day_count();
        auto l = std::vector<HijriDay>();
        for (int i = 1; i <= size; i++) {
            l.push_back(HijriDay::from_ymd(year, month, i));
        }
        return l;
    }

    HijriDay HijriMonth::get_first_day() const {
        return HijriDay::from_ymd(year, month, 1);
    }

    const std::vector<std::string> HijriDay::NAMES = {
        "1日", "2日", "3日", "4日", "5日", "6日", "7日", "8日", "9日", "10日", "11日", "12日", "13日", "14日", "15日", "16日", "17日", "18日", "19日", "20日", "21日", "22日", "23日", "24日", "25日", "26日", "27日", "28日", "29日", "30日"
    };

    void HijriDay::validate(const int year, const int month, const int day) {
        if (day < 1 || day > HijriMonth::from_ym(year, month).get_day_count()) {
            throw std::invalid_argument("illegal hijri day: " + std::to_string(year) + "-" + std::to_string(month) + "-" + std::to_string(day));
        }
    }

    HijriDay HijriDay::from_ymd(const int year, const int month, const int day) {
        return HijriDay(year, month, day);
    }

    HijriMonth HijriDay::get_hijri_month() const {
        return HijriMonth::from_ym(year, month);
    }

    std::string HijriDay::get_name() const {
        return NAMES[day - 1];
    }

    std::string HijriDay::to_string() const {
        return get_hijri_month().to_string() + get_name();
    }

    JulianDay HijriDay::get_julian_day() const {
        return JulianDay::from_julian_day(floor_div(11 * year + 3, 30) + 354 * year + 30 * month - floor_div(month - 1, 2) + day + 1948055);
    }

    SolarDay HijriDay::get_solar_day() const {
        return SolarDay::from_ymd(622, 7, 16).next(subtract(from_ymd(1, 1, 1)));
    }

    HijriDay HijriDay::next(const int n) const {
        return get_solar_day().next(n).get_hijri_day();
    }

    bool HijriDay::is_before(const HijriDay &other) const {
        return get_compare_index() < other.get_compare_index();
    }

    bool HijriDay::is_after(const HijriDay &other) const {
        return get_compare_index() > other.get_compare_index();
    }

    int HijriDay::get_index_in_year() const {
        return subtract(from_ymd(year, 1, 1));
    }

    int HijriDay::subtract(const HijriDay &other) const {
        return static_cast<int>(get_julian_day().subtract(other.get_julian_day()));
    }

    bool HijriDay::equals(const HijriDay &other) const {
        return to_string() == other.to_string();
    }
}
