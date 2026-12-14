#include "tyme/tyme.h"

#include <cmath>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace tyme {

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

    namespace bazi {

    int jie_index_for_month(const int month) noexcept {
        return month == 1 ? 1 : (month - 1) * 2 + 1;
    }

    JieDate jie_of_month(const int year, const int month) {
        const int index = jie_index_for_month(month);
        const auto term = SolarTerm::from_index(year, index);
        const auto time = term.get_julian_day().get_solar_time();
        return JieDate{time.get_year(), time.get_month(), time.get_day(),
                      SolarTerm::NAMES[static_cast<std::size_t>(index)]};
    }

    int jie_days(const int year, const int month, const int day) {
        const auto birth = SolarDay::from_ymd(year, month, day);
        int best_days = -1;
        for (const int yy : {year - 1, year, year + 1}) {
            for (int k = 0; k < 12; ++k) {
                const int index = (k == 11 ? 1 : 3 + k * 2);
                const auto term = SolarTerm::from_index(yy, index);
                const auto t = term.get_julian_day().get_solar_time();
                const auto term_day = SolarDay::from_ymd(t.get_year(), t.get_month(), t.get_day());
                if (!birth.is_before(term_day)) {
                    const int diff = birth.subtract(term_day);
                    if (best_days < 0 || diff < best_days) best_days = diff;
                }
            }
        }
        return best_days < 0 ? 1 : best_days + 1;
    }

    std::string si_ling_of(const int year, const int month, const int day,
                           const std::string_view yue_zhi) {
        struct Segment {
            const char* gan;
            int days;
        };
        static const std::map<std::string, std::vector<Segment>, std::less<>> table = {
            {"寅", {{"戊", 7}, {"丙", 7}, {"甲", 16}}},
            {"卯", {{"甲", 10}, {"乙", 20}}},
            {"辰", {{"乙", 9}, {"癸", 3}, {"戊", 18}}},
            {"巳", {{"戊", 5}, {"庚", 9}, {"丙", 16}}},
            {"午", {{"丙", 10}, {"己", 9}, {"丁", 11}}},
            {"未", {{"丁", 9}, {"乙", 3}, {"己", 18}}},
            {"申", {{"戊", 7}, {"壬", 7}, {"庚", 16}}},
            {"酉", {{"庚", 10}, {"辛", 20}}},
            {"戌", {{"辛", 9}, {"丁", 3}, {"戊", 18}}},
            {"亥", {{"戊", 7}, {"甲", 7}, {"壬", 16}}},
            {"子", {{"壬", 10}, {"癸", 20}}},
            {"丑", {{"癸", 9}, {"辛", 3}, {"己", 18}}},
        };
        const auto it = table.find(yue_zhi);
        if (it == table.end()) return {};
        const int days = jie_days(year, month, day);
        int accumulated = 0;
        for (const auto& segment : it->second) {
            accumulated += segment.days;
            if (days <= accumulated) return segment.gan;
        }
        return it->second.back().gan;
    }

    std::string wang_xiang_of(const std::string_view month_element) {
        try {
            const auto element = Element::from_name(month_element);
            return std::string(element.get_name()) +
                   std::string(element.get_reinforce().get_name()) +
                   std::string(element.get_reinforced().get_name()) +
                   std::string(element.get_restrained().get_name()) +
                   std::string(element.get_restrain().get_name());
        } catch (const std::exception&) {
            return {};
        }
    }

    std::vector<LiuYue> liu_yue(const int year) {
        std::vector<LiuYue> out;
        for (int i = 0; i < 12; ++i) {
            int month = i + 2;
            int solar_year = year;
            if (month > 12) {
                month -= 12;
                solar_year = year + 1;
            }
            const auto jie = jie_of_month(solar_year, month);
            const auto time = SolarTime::from_ymd_hms(solar_year, month, 15, 12, 0, 0);
            const auto month_gz = time.get_lunar_hour().get_eight_char().get_month();
            out.push_back(LiuYue{month_gz.get_heaven_stem().get_name(),
                                 month_gz.get_earth_branch().get_name(), month_gz.get_name(),
                                 std::string(jie.name), jie.year, jie.month, jie.day, solar_year,
                                 month});
        }
        return out;
    }

    std::vector<LiuRi> liu_ri(const int year, const int month, const std::string_view month_gz) {
        const auto start = jie_of_month(year, month);
        const int next_year = month == 12 ? year + 1 : year;
        const int next_month = month == 12 ? 1 : month + 1;
        const auto end = jie_of_month(next_year, next_month);
        auto current = SolarDay::from_ymd(start.year, start.month, start.day);
        const auto end_day = SolarDay::from_ymd(end.year, end.month, end.day);
        std::vector<LiuRi> out;
        while (current.is_before(end_day)) {
            const auto time = SolarTime::from_ymd_hms(current.get_year(), current.get_month(),
                                                      current.get_day(), 12, 0, 0);
            const auto eight_char = time.get_lunar_hour().get_eight_char();
            if (month_gz.empty() || eight_char.get_month().get_name() == month_gz) {
                const auto day = eight_char.get_day();
                out.push_back(LiuRi{day.get_heaven_stem().get_name(),
                                    day.get_earth_branch().get_name(), day.get_name(),
                                    current.get_year(), current.get_month(), current.get_day()});
            }
            current = current.next(1);
        }
        if (!month_gz.empty() && out.empty()) {
            throw std::invalid_argument("流日月份干支不匹配: " + std::string(month_gz));
        }
        return out;
    }

    std::vector<LiuShi> liu_shi(const int year, const int month, const int day) {
        std::vector<LiuShi> out;
        for (int i = 0; i < 12; ++i) {
            const int hour = i * 2 % 24;
            const auto time = SolarTime::from_ymd_hms(year, month, day, hour, 0, 0);
            const auto hour_gz = time.get_lunar_hour().get_eight_char().get_hour();
            out.push_back(LiuShi{hour_gz.get_heaven_stem().get_name(),
                                 hour_gz.get_earth_branch().get_name(), hour_gz.get_name(), hour});
        }
        return out;
    }

    std::vector<std::string> xiaoyun(const std::string_view year_gan,
                                     const std::string_view hour_gan,
                                     const std::string_view hour_zhi,
                                     const std::string_view gender, const int count) {
        const auto year = HeavenStem::from_name(year_gan);
        const auto hour_stem = HeavenStem::from_name(hour_gan);
        const auto hour_branch = EarthBranch::from_name(hour_zhi);
        const bool yang = year.get_index() % 2 == 0;
        const bool forward = yang == (gender == "男");
        const int n = count > 0 ? count : 10;
        std::vector<std::string> out;
        out.reserve(static_cast<std::size_t>(n));
        for (int i = 1; i <= n; ++i) {
            const int k = forward ? i : -i;
            const int g = (hour_stem.get_index() + k + 100) % 10;
            const int z = (hour_branch.get_index() + k + 120) % 12;
            out.push_back(HeavenStem::from_index(g).get_name() +
                          EarthBranch::from_index(z).get_name());
        }
        return out;
    }

    }  // namespace bazi

}  // namespace tyme
