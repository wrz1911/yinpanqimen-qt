#include <cstdio>
#include "tyme/tyme.h"

int main() {
    constexpr int first = 1890;
    constexpr int last = 2210;
    std::printf("#pragma once\n#include <array>\n#include <cstddef>\n\n");
    std::printf("namespace tyme::calendar_table {\n");
    std::printf("inline constexpr int kFirstYear = %d;\n", first);
    std::printf("inline constexpr int kLastYear = %d;\n", last);
    std::printf("inline constexpr std::size_t kYearCount = %d;\n", last - first + 1);
    std::printf("struct TermRow { std::array<double, 24> cursory; std::array<double, 24> accurate; };\n");
    std::printf("struct LunarRow { std::array<double, 13> starts; std::array<unsigned char, 13> days; int leap; };\n");
    std::printf("inline constexpr std::array<TermRow, kYearCount> kTerms = {{\n");
    for (int y = first; y <= last; ++y) {
        std::printf("  {{");
        for (int i = 0; i < 24; ++i) {
            const auto t = tyme::SolarTerm::from_index(y, i);
            std::printf("%a,", t.get_cursory_julian_day());
        }
        std::printf("},{");
        for (int i = 0; i < 24; ++i) {
            const auto t = tyme::SolarTerm::from_index(y, i);
            std::printf("%a,", t.get_julian_day().get_day());
        }
        std::printf("}},\n");
    }
    std::printf("}};\n");
    std::printf("inline constexpr std::array<LunarRow, kYearCount> kLunar = {{\n");
    for (int y = first; y <= last; ++y) {
        const int leap = tyme::LunarYear::from_year(y).get_leap_month();
        std::printf("  {{");
        for (int m = 1; m <= 12; ++m) {
            const auto lm = tyme::LunarMonth::from_ym(y, m);
            std::printf("%a,", lm.get_first_julian_day().get_day());
        }
        if (leap > 0) {
            std::printf("%a,", tyme::LunarMonth::from_ym(y, -leap).get_first_julian_day().get_day());
        } else {
            std::printf("0.0,");
        }
        std::printf("},{");
        for (int m = 1; m <= 12; ++m) {
            std::printf("%d,", tyme::LunarMonth::from_ym(y, m).get_day_count());
        }
        if (leap > 0) {
            std::printf("%d,", tyme::LunarMonth::from_ym(y, -leap).get_day_count());
        } else {
            std::printf("0,");
        }
        std::printf("},%d},\n", leap);
    }
    std::printf("}};\n");
    std::printf("}  // namespace tyme::calendar_table\n");
}
