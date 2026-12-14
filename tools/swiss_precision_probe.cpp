// 外部验收探针：用 Swiss Ephemeris 直接求太阳视黄经根，对照本 fork 的精确节气。
// Swiss 只作为本机外部工具，不并入运行时；编译需要 swephexp.h 与 libswe.a。
// 用法：swiss_precision_probe <swisseph_ephe_path> [start_year] [end_year]
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "tyme/tyme.h"
#include "tyme/core/util.h"
extern "C" {
#include "swephexp.h"
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s <ephe_path> [start_year] [end_year]\n", argv[0]);
        return 2;
    }
    const int start_year = argc > 2 ? std::atoi(argv[2]) : 1900;
    const int end_year = argc > 3 ? std::atoi(argv[3]) : 2100;
    if (start_year > end_year) return 2;
    char version[256] = {0};
    swe_version(version);
    swe_set_ephe_path(argv[1]);
    std::printf("# SWISS_VERSION %s\n", version);
    std::printf("# YEAR SWISS_DT TYME_DT\n");
    for (int year = start_year; year <= end_year; ++year) {
        const double jan1 = swe_julday(year, 1, 1, 0.0, SE_GREG_CAL);
        const double year_decimal = 2000.0 + (jan1 - 2451545.0) / 365.2425;
        std::printf("DT %d %.6f %.6f\n", year, swe_deltat(jan1) * 86400.0,
                    tyme::util::ShouXingUtil::dt_calc(year_decimal));
    }
    std::printf("# TERM year index tyme_local_jd swiss_ut_jd diff_seconds "
                "dt_tyme dt_swiss model_residual_seconds\n");
    for (int year = start_year; year <= end_year; ++year) {
        for (int index = 0; index < 24; ++index) {
            const auto term = tyme::SolarTerm::from_index(year, index);
            const double local = term.get_julian_day().get_day();
            const double longitude = std::fmod(270.0 + 15.0 * index, 360.0);
            const double approximate_ut = local - 8.0 / 24.0;
            char error[256] = {0};
            const double swiss_jd =
                swe_solcross_ut(longitude, approximate_ut - 20.0, SEFLG_SWIEPH, error);
            if (swiss_jd < 0.0) {
                std::fprintf(stderr, "swe_solcross_ut failed: %s\n", error);
                return 1;
            }
            const double difference = (local - (swiss_jd + 8.0 / 24.0)) * 86400.0;
            const double year_decimal = 2000.0 + (swiss_jd - 2451545.0) / 365.2425;
            const double dt_tyme = tyme::util::ShouXingUtil::dt_calc(year_decimal);
            const double dt_swiss = swe_deltat(swiss_jd) * 86400.0;
            const double model = difference + (dt_tyme - dt_swiss);
            std::printf("TERM %d %d %.9f %.9f %.3f %.3f %.3f %.3f\n", year, index,
                        local, swiss_jd, difference, dt_tyme, dt_swiss, model);
        }
    }
    return 0;
}
