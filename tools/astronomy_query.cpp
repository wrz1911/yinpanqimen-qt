// 单日日期/时间查询：供实时 API 对拍使用。
#include <cstdio>
#include <cstdlib>
#include <string>

#include "qimen/time/tyme_bridge.h"
#include "tyme/tyme.h"

int main(int argc, char **argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: astronomy_query YYYY-MM-DD\n");
        return 2;
    }
    const std::string text = argv[1];
    int year = 0, month = 0, day = 0;
    if (std::sscanf(text.c_str(), "%d-%d-%d", &year, &month, &day) != 3) {
        std::fprintf(stderr, "invalid date\n");
        return 2;
    }
    try {
        const auto solar = tyme::SolarDay::from_ymd(year, month, day);
        const auto lunar = solar.get_lunar_day();
        const int month_raw = lunar.get_month();
        const auto ganzhi = solar.get_sixty_cycle_day().get_sixty_cycle().get_name();
        const auto term = solar.get_term();
        const qimen::CivilTime civil{year, month, day, 12, 0, 0};
        const auto texts = qimen::time::lunar_texts(civil);
        std::printf("LUNAR,%d,%d,%d,%d,%s,%s\n", lunar.get_year(),
                    month_raw < 0 ? -month_raw : month_raw, month_raw < 0, lunar.get_day(),
                    texts.short_text.c_str(), texts.full_text.c_str());
        std::printf("GANZHI,%s\n", ganzhi.c_str());
        std::printf("TERM,%d,%s\n", term.get_index(), term.get_name().c_str());
    } catch (const std::exception &e) {
        std::fprintf(stderr, "query failed: %s\n", e.what());
        return 1;
    }
    return 0;
}
