// tyme 回归/性能探针。
//
// 只使用上游 v1.2.1 与当前 fork 共有的历法/八字 API；新增的 bazi_shensha、
// SolarTermIndex 等不参与对比。分别对上/下游静态库编译同一文件，再比较输出。
//
//   scan    输出 1901-2100 每日农历/干支/四柱/节气
//   terms   输出 1900-2100 每个节气的精确公历时刻
//   bench   运行农历/节气/八字/童限基准，输出 CSV
#include <sstream>
#include "tyme/tyme.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;
using tyme::ChildLimit;
using tyme::EightChar;
using tyme::Gender;
using tyme::SolarDay;
using tyme::SolarTerm;
using tyme::SolarTime;

std::uint64_t hash_add(std::uint64_t h, std::uint64_t v) {
    return (h ^ v) * 1099511628211ULL;
}

std::uint64_t hash_text(std::uint64_t h, const std::string& text) {
    for (const unsigned char c : text) h = hash_add(h, c);
    return h;
}

std::uint64_t hash_solar_time(std::uint64_t h, const SolarTime& time) {
    h = hash_add(h, static_cast<std::uint64_t>(time.get_year()));
    h = hash_add(h, static_cast<std::uint64_t>(time.get_month()));
    h = hash_add(h, static_cast<std::uint64_t>(time.get_day()));
    h = hash_add(h, static_cast<std::uint64_t>(time.get_hour()));
    h = hash_add(h, static_cast<std::uint64_t>(time.get_minute()));
    h = hash_add(h, static_cast<std::uint64_t>(time.get_second()));
    return h;
}

void run_scan() {
    std::cout << "date,lunar_y,lunar_m,lunar_d,leap,gz_day,term,"
                 "year_gz,month_gz,day_gz,hour_gz\n";
    for (int year = 1901; year <= 2100; ++year) {
        for (int month = 1; month <= 12; ++month) {
            const int dim = tyme::SolarYear::from_year(year).get_months()
                                [static_cast<std::size_t>(month - 1)].get_day_count();
            for (int day = 1; day <= dim; ++day) {
                const auto solar = SolarDay::from_ymd(year, month, day);
                const auto lunar = solar.get_lunar_day();
                const auto lunar_month = lunar.get_lunar_month();
                const auto gz_day = lunar.get_sixty_cycle().get_name();
                const auto term = solar.get_term().get_name();
                const auto ec = SolarTime::from_ymd_hms(year, month, day, 12, 0, 0)
                                    .get_lunar_hour().get_eight_char();
                std::cout << year << '-' << (month < 10 ? "0" : "") << month << '-'
                          << (day < 10 ? "0" : "") << day << ',' << lunar.get_year() << ','
                          << lunar.get_month() << ',' << lunar.get_day() << ','
                          << (lunar_month.is_leap() ? 1 : 0) << ',' << gz_day << ',' << term
                          << ',' << ec.get_year().get_name() << ',' << ec.get_month().get_name()
                          << ',' << ec.get_day().get_name() << ','
                          << ec.get_hour().get_name() << '\n';
            }
        }
    }
}

void run_terms() {
    std::cout << "year,index,name,datetime\n";
    for (int year = 1900; year <= 2100; ++year) {
        for (int index = 0; index < 24; ++index) {
            const auto term = SolarTerm::from_index(year, index);
            const auto time = term.get_julian_day().get_solar_time();
            std::cout << year << ',' << index << ',' << term.get_name() << ','
                      << time.get_year() << '-' << (time.get_month() < 10 ? "0" : "")
                      << time.get_month() << '-' << (time.get_day() < 10 ? "0" : "")
                      << time.get_day() << ' ' << (time.get_hour() < 10 ? "0" : "")
                      << time.get_hour() << ':' << (time.get_minute() < 10 ? "0" : "")
                      << time.get_minute() << ':' << (time.get_second() < 10 ? "0" : "")
                      << time.get_second() << '\n';
        }
    }
}

void run_children() {
    std::cout << "date,child_y,child_m,child_d,child_h,child_min,"
                 "end_y,end_m,end_d,end_h,end_min,end_s\n";
    for (int year = 1901; year <= 2100; ++year) {
        for (int month = 1; month <= 12; ++month) {
            const int dim = tyme::SolarYear::from_year(year).get_months()
                                [static_cast<std::size_t>(month - 1)].get_day_count();
            for (int day = 1; day <= dim; ++day) {
                const auto birth = SolarTime::from_ymd_hms(year, month, day, 12, 30, 0);
                const auto child = ChildLimit::from_solar_time(birth, Gender::MAN);
                const auto end = child.get_end_time();
                std::cout << year << '-' << (month < 10 ? "0" : "") << month << '-'
                          << (day < 10 ? "0" : "") << day << ',' << child.get_year_count() << ','
                          << child.get_month_count() << ',' << child.get_day_count() << ','
                          << child.get_hour_count() << ',' << child.get_minute_count() << ','
                          << end.get_year() << ',' << end.get_month() << ',' << end.get_day() << ','
                          << end.get_hour() << ',' << end.get_minute() << ',' << end.get_second()
                          << '\n';
            }
        }
    }
}

struct BenchResult {
    std::string name;
    double median_us = 0;
    double min_us = 0;
    double cold_us = 0;
    std::uint64_t checksum = 0;
};

template <typename Fn>
BenchResult benchmark(const std::string& name, int repeats, Fn&& fn) {
    std::uint64_t checksum = 0;
    std::vector<double> samples;
    double cold = 0;
    for (int r = 0; r < repeats; ++r) {
        const auto start = Clock::now();
        checksum += fn();
        const auto end = Clock::now();
        const double us = std::chrono::duration<double, std::micro>(end - start).count();
        if (r == 0) cold = us;
        else samples.push_back(us);
    }
    if (samples.empty()) samples.push_back(cold);
    std::sort(samples.begin(), samples.end());
    BenchResult out;
    out.name = name;
    out.median_us = samples[samples.size() / 2];
    out.min_us = samples.front();
    out.cold_us = cold;
    out.checksum = checksum;
    return out;
}

void run_bench(int repeats) {
    const auto lunar_job = [] {
        std::uint64_t h = 0;
        for (int year = 1900; year <= 2100; ++year) {
            for (int month = 1; month <= 12; ++month) {
                const auto solar_month = tyme::SolarMonth::from_ym(year, month);
                for (int day = 1; day <= solar_month.get_day_count(); ++day) {
                    const auto lunar = SolarDay::from_ymd(year, month, day).get_lunar_day();
                    h = hash_add(h, static_cast<std::uint64_t>(lunar.get_year()));
                    h = hash_add(h, static_cast<std::uint64_t>(lunar.get_month()));
                    h = hash_add(h, static_cast<std::uint64_t>(lunar.get_day()));
                    h = hash_add(h, lunar.get_sixty_cycle().get_name().size());
                }
            }
        }
        return h;
    };
    const auto term_job = [] {
        std::uint64_t h = 0;
        for (int year = 1900; year <= 2100; ++year) {
            for (int index = 0; index < 24; ++index) {
                h = hash_solar_time(h, SolarTerm::from_index(year, index)
                                           .get_julian_day().get_solar_time());
            }
        }
        return h;
    };
    const auto bazi_job = [] {
        std::uint64_t h = 0;
        for (int year = 1900; year <= 2100; ++year) {
            for (int month : {1, 3, 5, 7, 9, 11}) {
                const auto ec = SolarTime::from_ymd_hms(year, month, 15, 12, 30, 0)
                                    .get_lunar_hour().get_eight_char();
                h = hash_text(h, ec.get_year().get_name());
                h = hash_text(h, ec.get_month().get_name());
                h = hash_text(h, ec.get_day().get_name());
                h = hash_text(h, ec.get_hour().get_name());
            }
        }
        return h;
    };
    const auto child_job = [] {
        std::uint64_t h = 0;
        for (int year = 1900; year <= 2100; ++year) {
            for (int month : {1, 3, 5, 7, 9, 11}) {
                const auto birth = SolarTime::from_ymd_hms(year, month, 15, 12, 30, 0);
                const auto child = ChildLimit::from_solar_time(birth, Gender::MAN);
                h = hash_add(h, static_cast<std::uint64_t>(child.get_year_count()));
                h = hash_add(h, static_cast<std::uint64_t>(child.get_month_count()));
                h = hash_add(h, static_cast<std::uint64_t>(child.get_day_count()));
                h = hash_solar_time(h, child.get_end_time());
            }
        }
        return h;
    };

    std::vector<BenchResult> results;
    results.push_back(benchmark("lunar_1900_2100", repeats, lunar_job));
    results.push_back(benchmark("terms_1900_2100", repeats, term_job));
    results.push_back(benchmark("bazi_1900_2100_6pa", repeats, bazi_job));
    results.push_back(benchmark("child_limit_1900_2100_6pa", repeats, child_job));
    std::cout << "benchmark,median_us,min_us,cold_us,checksum\n";
    for (const auto& result : results) {
        std::cout << result.name << ',' << result.median_us << ',' << result.min_us << ','
                  << result.cold_us << ',' << result.checksum << '\n';
    }
}

}  // namespace

int main(int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "scan";
    if (mode == "scan") {
        run_scan();
    } else if (mode == "terms") {
        run_terms();
    } else if (mode == "child") {
        run_children();
    } else if (mode == "bench") {
        run_bench(argc > 2 ? std::stoi(argv[2]) : 5);
    } else {
        std::cerr << "usage: tyme_regression_probe scan|terms|child|bench [repeat]\n";
        return 2;
    }
    return 0;
}
