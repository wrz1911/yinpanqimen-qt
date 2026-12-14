#include "qimen/time/bazi_bridge.h"

#include <array>
#include <cmath>
#include <sstream>
#include <string>
#include <vector>

#include "qimen/constants/names.h"
#include "qimen/utf8.h"

#include "tyme/tyme.h"

namespace qimen::time {

namespace {

std::string ten_abbr(const tyme::HeavenStem& day_gan, const tyme::HeavenStem& target) {
    return std::string(names::ten_god_abbr(day_gan.get_ten_star(target).get_name()));
}

std::string na_yin_fix(const std::string& name) {
    if (name == "霹雳火") return "霹雷火";
    if (name == "砂中金") return "沙中金";
    if (name == "砂中土") return "沙中土";
    if (name == "砂石金") return "沙石金";
    return name;
}

std::string hour_text(int hour) {
    const int idx = (hour + 1) % 24 / 2;
    return std::string(names::kEarthBranches[static_cast<std::size_t>(idx)]);
}

std::string fmt_span(double days) {
    const long long h = std::llround(days * 24.0);
    return std::to_string(h / 24) + "天" + std::to_string(h % 24) + "小时";
}

std::string sheng_of(const std::string& w) {
    if (w == "木") return "火";
    if (w == "火") return "土";
    if (w == "土") return "金";
    if (w == "金") return "水";
    if (w == "水") return "木";
    return {};
}
std::string ke_of(const std::string& w) {
    if (w == "木") return "土";
    if (w == "土") return "水";
    if (w == "水") return "火";
    if (w == "火") return "金";
    if (w == "金") return "木";
    return {};
}
std::string sheng_me(const std::string& w) {
    for (const auto& [k, v] : std::vector<std::pair<std::string, std::string>>{
             {"木", "火"}, {"火", "土"}, {"土", "金"}, {"金", "水"}, {"水", "木"}}) {
        if (v == w) return k;
    }
    return {};
}
std::string ke_me(const std::string& w) {
    for (const auto& [k, v] : std::vector<std::pair<std::string, std::string>>{
             {"木", "土"}, {"土", "水"}, {"水", "火"}, {"火", "金"}, {"金", "木"}}) {
        if (v == w) return k;
    }
    return {};
}

std::string sexagenary_year(int year) {
    return tyme::SixtyCycleYear::from_year(year).get_sixty_cycle().get_name();
}

int jie_index_for_month(int month) {
    return month == 1 ? 1 : (month - 1) * 2 + 1;
}

struct JieDate {
    int y = 0, m = 0, d = 0;
    std::string name;
};

JieDate jie_of_month(int year, int month) {
    const int idx = jie_index_for_month(month);
    const auto term = tyme::SolarTerm::from_index(year, idx);
    const auto st = term.get_julian_day().get_solar_time();
    const auto& names_vec = tyme::SolarTerm::NAMES;
    std::string name = (idx >= 0 && static_cast<std::size_t>(idx) < names_vec.size())
                           ? std::string(names_vec[static_cast<std::size_t>(idx)])
                           : term.get_name();
    return JieDate{st.get_year(), st.get_month(), st.get_day(), name};
}

// 人元司令：出生日距最近一个不晚于它的十二节的天数（当天记 1）。
int jie_days(int year, int month, int day) {
    const auto birth = tyme::SolarDay::from_ymd(year, month, day);
    int best_days = -1;
    for (int yy : {year - 1, year, year + 1}) {
        for (int k = 0; k < 12; ++k) {
            const int idx = (k == 11 ? 1 : 3 + k * 2);
            const auto term = tyme::SolarTerm::from_index(yy, idx);
            const auto t = term.get_julian_day().get_solar_time();
            const auto term_day = tyme::SolarDay::from_ymd(t.get_year(), t.get_month(), t.get_day());
            if (!birth.is_before(term_day)) {
                const int diff = birth.subtract(term_day);
                if (best_days < 0 || diff < best_days) best_days = diff;
            }
        }
    }
    return best_days < 0 ? 1 : best_days + 1;
}

std::string si_ling_of(int year, int month, int day, const std::string& yue_zhi) {
    struct Seg { const char* gan; int days; };
    static const std::map<std::string, std::vector<Seg>> table = {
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
    int acc = 0;
    for (const auto& seg : it->second) {
        acc += seg.days;
        if (days <= acc) return seg.gan;
    }
    return it->second.back().gan;
}

}  // namespace

std::expected<RawBaziChart, std::string> compute_bazi_raw(int year, int month, int day, int hour,
                                                          int minute, const std::string& gender_in,
                                                          const std::string& name, int now_year) {
    try {
        const std::string gender = gender_in == "女" ? "女" : "男";
        const auto st = tyme::SolarTime::from_ymd_hms(year, month, day, hour, minute, 0);
        const auto lunar_hour = st.get_lunar_hour();
        const auto ec = lunar_hour.get_eight_char();
        const auto lunar_day = lunar_hour.get_lunar_day();
        const auto lunar_month = lunar_day.get_lunar_month();
        const std::array<tyme::SixtyCycle, 4> sc = {ec.get_year(), ec.get_month(), ec.get_day(),
                                                    ec.get_hour()};
        const auto day_gan = sc[2].get_heaven_stem();

        auto ten_of = [&](const tyme::HeavenStem& stem) { return ten_abbr(day_gan, stem); };

        RawBaziChart out;
        out.name = name;
        out.gender = gender;
        out.sy = year;
        out.sm = month;
        out.sd = day;
        out.sh = hour;
        out.smin = minute;
        out.gender = gender;
        out.zao = gender == "男" ? "乾造" : "坤造";

        for (int i = 0; i < 4; ++i) {
            const auto& p = sc[static_cast<std::size_t>(i)];
            const auto g = p.get_heaven_stem();
            const auto z = p.get_earth_branch();
            RawBaziPillar pillar;
            pillar.gz = p.get_name();
            pillar.gan = g.get_name();
            pillar.zhi = z.get_name();
            pillar.shi_shen = i == 2 ? "日元" : ten_of(g);
            for (const auto& hs : z.get_hide_heaven_stems()) {
                pillar.cang.push_back({hs.get_heaven_stem().get_name(), ten_of(hs.get_heaven_stem())});
            }
            pillar.na_yin = na_yin_fix(p.get_sound().get_name());
            pillar.di_shi = day_gan.get_terrain(z).get_name();
            pillar.zi_zuo = g.get_terrain(z).get_name();
            for (const auto& e : p.get_extra_earth_branches()) pillar.kong += e.get_name();
            out.pillars.push_back(std::move(pillar));
        }

        const std::string yue_wx = sc[1].get_earth_branch().get_element().get_name();
        out.wang_xiang = yue_wx + sheng_of(yue_wx) + sheng_me(yue_wx) + ke_me(yue_wx) +
                         ke_of(yue_wx);
        out.si_ling = si_ling_of(year, month, day, out.pillars[1].zhi);

        out.birth_gz_year = year;
        if (sexagenary_year(year) != out.pillars[0].gz) out.birth_gz_year = year - 1;

        const auto cl = tyme::ChildLimit::from_solar_time(
            st, gender == "男" ? tyme::Gender::MAN : tyme::Gender::WOMAN);
        out.qi_yun_year = cl.get_end_sixty_cycle_year().get_year();
        out.jiao_yun.y = cl.get_year_count();
        out.jiao_yun.m = cl.get_month_count();
        out.jiao_yun.d = cl.get_day_count();
        out.jiao_yun.year = cl.get_end_sixty_cycle_year().get_year();
        out.jiao_yun.gan = cl.get_end_sixty_cycle_year().get_sixty_cycle().get_heaven_stem().get_name();
        out.jiao_yun.month = cl.get_end_time().get_month();
        out.jiao_yun.day = cl.get_end_time().get_day();

        const auto jy_time = cl.get_end_time();
        auto gz_year_at = [&](int y) {
            try {
                const auto tt = tyme::SolarTime::from_ymd_hms(y, jy_time.get_month(), jy_time.get_day(),
                                                              12, 0, 0);
                return tt.get_lunar_hour().get_eight_char().get_year().get_name() ==
                               sexagenary_year(y)
                           ? y
                           : y - 1;
            } catch (...) {
                return y;
            }
        };

        RawDaYunStep first;
        first.gz = out.pillars[1].gz;
        first.gan = out.pillars[1].gan;
        first.zhi = out.pillars[1].zhi;
        first.year = out.birth_gz_year;
        for (const auto& c : out.pillars[1].cang) first.si_shen += c.shen;
        out.da_yun.push_back(first);

        auto df = cl.get_start_decade_fortune();
        for (int i = 0; i < 9; ++i) {
            const auto g2 = df.get_sixty_cycle().get_heaven_stem();
            const auto z2 = df.get_sixty_cycle().get_earth_branch();
            RawDaYunStep step;
            step.gz = df.get_sixty_cycle().get_name();
            step.gan = g2.get_name();
            step.zhi = z2.get_name();
            step.year = gz_year_at(jy_time.get_year() + i * 10);
            for (const auto& hs : z2.get_hide_heaven_stems()) step.si_shen += ten_of(hs.get_heaven_stem());
            out.da_yun.push_back(std::move(step));
            df = df.next(1);
        }

        for (int k = 0; k < 9; ++k) {
            for (int j = 0; j < 10; ++j) {
                const int yr = out.da_yun[static_cast<std::size_t>(k + 1)].year + j;
                if (yr < out.qi_yun_year) {
                    out.da_yun[static_cast<std::size_t>(k + 1)].liu_nian.push_back(sexagenary_year(yr));
                }
            }
        }
        for (int yy = out.birth_gz_year; yy < out.qi_yun_year; ++yy) {
            out.da_yun[0].liu_nian.push_back(sexagenary_year(yy));
        }

        out.cur_yun = 0;
        for (int q = 0; q < static_cast<int>(out.da_yun.size()); ++q) {
            if (out.da_yun[static_cast<std::size_t>(q)].year <= now_year) out.cur_yun = q;
        }

        for (int e = 0; e < 10; ++e) {
            const int y2 = out.da_yun[static_cast<std::size_t>(out.cur_yun)].year + e;
            const std::string gz2 = sexagenary_year(y2);
            const auto sc2 = tyme::SixtyCycle::from_name(gz2);
            RawLiuNian ln;
            ln.year = y2;
            ln.gz = gz2;
            ln.age = y2 - out.birth_gz_year + 1;
            ln.gan = sc2.get_heaven_stem().get_name();
            ln.zhi = sc2.get_earth_branch().get_name();
            for (const auto& hs : sc2.get_earth_branch().get_hide_heaven_stems()) {
                ln.si_shen += ten_of(hs.get_heaven_stem());
            }
            out.cur_fortune.push_back(std::move(ln));
        }

        const auto term = st.get_term();
        const auto next_term = term.next(1);
        const auto term_jd = term.get_julian_day();
        const auto next_jd = next_term.get_julian_day();
        const auto now_jd = st.get_julian_day();
        out.jie_qi = term.get_name() + "后" + fmt_span(now_jd.subtract(term_jd)) + "，" +
                     next_term.get_name() + "前" + fmt_span(next_jd.subtract(now_jd));

        const int lm = lunar_month.get_month_with_leap();
        static const char* kMonths[] = {"正月", "二月", "三月", "四月", "五月", "六月",
                                        "七月", "八月", "九月", "十月", "十一月", "十二月"};
        const int lm_abs = std::abs(lm);
        out.date_text = std::to_string(year) + "年" + std::to_string(month) + "月" +
                        std::to_string(day) + "日 " + hour_text(hour) + "时" +
                        std::to_string(minute) + "分(" + (lm < 0 ? "闰" : "") +
                        kMonths[lm_abs - 1] + lunar_day.get_name() + ")";

        out.tai_yuan = ec.get_fetal_origin().get_name();
        out.tai_yuan_na_yin = na_yin_fix(ec.get_fetal_origin().get_sound().get_name());
        out.ming_gong = ec.get_own_sign().get_name();
        out.ming_gong_na_yin = na_yin_fix(ec.get_own_sign().get_sound().get_name());
        out.shen_gong = ec.get_body_sign().get_name();
        out.shen_gong_na_yin = na_yin_fix(ec.get_body_sign().get_sound().get_name());

        const auto& zodiac_branch = out.pillars[0].zhi;
        static const char* kZodiac[] = {"鼠", "牛", "虎", "兔", "龙", "蛇",
                                        "马", "羊", "猴", "鸡", "狗", "猪"};
        out.zodiac = kZodiac[names::zhi_index(zodiac_branch)];

        // 大运顺逆：以年干阴阳判定
        const int y_gan_idx = names::gan_index(out.pillars[0].gan);
        const bool is_yang_year = y_gan_idx % 2 == 0;
        const bool is_male = gender == "男";
        out.shun = ((is_yang_year && is_male) || (!is_yang_year && !is_male)) ? "顺" : "逆";

        return out;
    } catch (const std::exception& e) {
        return std::unexpected(std::string("八字解析失败: ") + e.what());
    } catch (...) {
        return std::unexpected(std::string("八字解析失败"));
    }
}

std::expected<std::vector<RawLiuYueItem>, std::string> compute_liu_yue(int year) {
    try {
        std::vector<RawLiuYueItem> out;
        for (int i = 0; i < 12; ++i) {
            int mm = i + 2;
            int yy = year;
            if (mm > 12) {
                mm -= 12;
                yy = year + 1;
            }
            const auto jie = jie_of_month(yy, mm);
            const auto st = tyme::SolarTime::from_ymd_hms(yy, mm, 15, 12, 0, 0);
            const auto m_gz = st.get_lunar_hour().get_eight_char().get_month();
            out.push_back(RawLiuYueItem{m_gz.get_heaven_stem().get_name(),
                                        m_gz.get_earth_branch().get_name(), m_gz.get_name(),
                                        jie.name, jie.y, jie.m, jie.d, yy, mm});
        }
        return out;
    } catch (const std::exception& e) {
        return std::unexpected(std::string("流月解析失败: ") + e.what());
    }
}

std::expected<std::vector<RawLiuRiItem>, std::string> compute_liu_ri(int year, int month,
                                                                     const std::string& month_gz) {
    try {
        const auto a = jie_of_month(year, month);
        const int ny = month == 12 ? year + 1 : year;
        const int nm = month == 12 ? 1 : month + 1;
        const auto b = jie_of_month(ny, nm);
        auto cur = tyme::SolarDay::from_ymd(a.y, a.m, a.d);
        const auto end = tyme::SolarDay::from_ymd(b.y, b.m, b.d);
        std::vector<RawLiuRiItem> out;
        while (cur.is_before(end)) {
            const auto st = tyme::SolarTime::from_ymd_hms(cur.get_year(), cur.get_month(), cur.get_day(),
                                                          12, 0, 0);
            const auto ec = st.get_lunar_hour().get_eight_char();
            if (month_gz.empty() || ec.get_month().get_name() == month_gz) {
                const auto d_gz = ec.get_day();
                out.push_back(RawLiuRiItem{d_gz.get_heaven_stem().get_name(),
                                           d_gz.get_earth_branch().get_name(), d_gz.get_name(),
                                           cur.get_year(), cur.get_month(), cur.get_day()});
            }
            cur = cur.next(1);
        }
        if (!month_gz.empty() && out.empty()) {
            return std::unexpected("流日月份干支不匹配: " + month_gz);
        }
        return out;
    } catch (const std::exception& e) {
        return std::unexpected(std::string("流日解析失败: ") + e.what());
    }
}

std::expected<std::vector<RawLiuShiItem>, std::string> compute_liu_shi(int year, int month, int day) {
    try {
        std::vector<RawLiuShiItem> out;
        for (int i = 0; i < 12; ++i) {
            const int hh = i * 2 % 24;
            const auto st = tyme::SolarTime::from_ymd_hms(year, month, day, hh, 0, 0);
            const auto h_gz = st.get_lunar_hour().get_eight_char().get_hour();
            out.push_back(RawLiuShiItem{h_gz.get_heaven_stem().get_name(),
                                        h_gz.get_earth_branch().get_name(), h_gz.get_name(), hh});
        }
        return out;
    } catch (const std::exception& e) {
        return std::unexpected(std::string("流时解析失败: ") + e.what());
    }
}

}  // namespace qimen::time
