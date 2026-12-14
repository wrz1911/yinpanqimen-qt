#pragma once

// tyme 历法核心：儒略日、太阳历、农历、节气与八字基础类型。
// 依赖 core.h / loop_types.h；不包含 UI 契约或缓存实现。

#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <mutex>
#include <optional>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core.h"
#include "loop_types.h"

namespace tyme {
    class SolarDay;

    /**
     * @brief 公历时刻
     */
    class SolarTime;

    /**
     * @brief 儒略日
     */
    class JulianDay : public AbstractCulture {
    public:
        ~JulianDay() override = default;

        /**
         * @brief 2000年儒略日数(2000-1-1 12:00:00 UTC)
         */
        static const double J2000;

        explicit JulianDay(const double day) : AbstractCulture() {
            this->day = day;
        }

        static JulianDay from_julian_day(double day);

        static JulianDay from_ymd_hms(int year, int month, int day, int hour, int minute, int second);

        /**
         * @brief 儒略日
         * @return 儒略日
         */
        double get_day() const;

        std::string get_name() const override;

        JulianDay next(int n) const;

        /**
         * @brief 星期
         * @return 星期
         */
        Week get_week() const;

        /**
         * @brief 儒略日相减
         * @param target 儒略日
         * @return 差
         */
        double subtract(const JulianDay &target) const;

        /**
         * @brief 公历时刻
         * @return 公历时刻
         */
        SolarTime get_solar_time() const;

        /**
         * @brief 公历日
         * @return 公历日
         */
        SolarDay get_solar_day() const;

    protected:
        /**
         * @brief 儒略日
         */
        double day;
    };

    /**
     * @brief 灶马头
     */
    class KitchenGodSteed;

    /**
     * @brief 农历日
     */
    class LunarDay;

    /**
     * @brief 农历月
     */
    class LunarMonth;

    /**
     * @brief 农历周
     */
    class LunarWeek;

    /**
     * @brief 农历年
     */
    class LunarYear : public YearUnit {
    public:
        ~LunarYear() override = default;

        static std::vector<std::vector<int> > LEAP;

        explicit LunarYear(const int year) : YearUnit(year) {
            static std::once_flag flag;
            std::call_once(flag, [] {
                std::string chars = "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_@";
                std::string months[] = {
                    "080b0r0j0j0j0C0j0j0C0j0j0j0C0j0C0j0C0F0j0V0V0V0u0j0j0C0j0j0j0j0V0C0j1v0u0C0V1v0C0b080u110u0C0j0C1v9K1v2z0j1vmZbl1veN3s1v0V0C2S1v0V0C2S2o0C0j1Z1c2S1v0j1c0j2z1v0j1c0j392H0b2_2S0C0V0j1c0j2z0C0C0j0j1c0j0N250j0C0j0b081n080b0C0C0C1c0j0N",
                    "0r1v1c1v0V0V0F0V0j0C0j0C0j0V0j0u1O0j0C0V0j0j0j0V0b080u0r0u080b0j0j0C0V0C0V0j0b080V0u080b0j0j0u0j1v0u080b1c0j080b0j0V0j0j0V0C0N1v0j1c0j0j1v2g1v420j1c0j2z1v0j1v5Q9z1v4l0j1vfn1v420j9z4l1v1v2S1c0j1v2S3s1v0V0C2S1v1v2S1c0j1v2S2_0b0j2_2z0j1c0j",
                    "0z0j0j0j0C0j0j0C0j0j0j0C0j0C0j0j0j0j0m0j0C0j0j0C0j0j0j0j0b0V0j0j0C0j0j0j0j0V0j0j0j0V0b0V0V0C0V0C0j0j0b080u110u0V0C0j0N0j0b080b080b0j0r0b0r0b0j0j0j0j0C0j0b0r0C0j0b0j0C0C0j0j0j0j0j0j0j0j0j0b110j0b0j0j0j0C0j0C0j0j0j0j0b080b080b0V080b080b0j0j0j0j0j0j0V0j0j0u1v0j0j0j0C0j0j0j0V0C0N1c0j0C0C0j0j0j1n080b0j0V0C0j0C0C2g0j1c0j0j1v2g1v0j0j1v7N0j1c0j3L0j0j1v5Q1Z5Q1v4lfn1v420j1v5Q1Z5Q1v4l1v2z1v",
                    "0H140r0N0r140r0u0r0V171c11140C0j0u110j0u0j1v0j0C0j0j0j0b080V0u080b0C1v0j0j0j0C0j0b080V0j0j0b080b0j0j0j0j0b080b0C080j0b080b0j0j0j0j0j0j0b080j0b080C0b080b080b080b0j0j0j0j080b0j0C0j0j0j0b0j0j080C0b0j0j0j0j0j0j0b08080b0j0C0j0j0j0b0j0j0K0b0j0C0j0j0j0b080b080j0C0b0j080b080b0j0j0j0j080b0j0b0r0j0j0j0b0j0C0r0b0j0j0j0j0j0j0j0b080j0b0r0C0j0b0j0j0j0r0b0j0C0j0j0j0u0r0b0C0j080b0j0j0j0j0j0j0j1c0j0b0j0j0j0C0j0j0j0j0j0j0j0b080j1c0u0j0j0j0C0j1c0j0u0j1c0j0j0j0j0j0j0j0j1c0j0u1v0j0j0V0j0j2g0j0j0j0C1v0C1G0j0j0V0C1Z1O0j0V0j0j2g1v0j0j0V0C2g5x1v4l1v421O7N0V0C4l1v2S1c0j1v2S2_",
                    "050b080C0j0j0j0C0j0j0C0j0j0j0C0j0C0j0C030j0j0j0j0j0j0j0j0j0C0j0b080u0V080b0j0j0V0j0j0j0j0j0j0j0j0j0V0N0j0C0C0j0j0j0j0j0j0j0j1c0j0u0j1v0j0j0j0j0j0b080b080j0j0j0b080b080b080b080b0j0j0j080b0j0b080j0j0j0j0b080b0j0j0r0b080b0b080j0j0j0j0b080b080j0b080j0b080b080b080b080b0j0j0r0b0j0b080j0j0j0j0b080b0j0j0C080b0b080j0j0j0j0j0j0j0b080u080j0j0b0j0j0j0C0j0b080j0j0j0j0b080b080b080b0C080b080b080b0j0j0j0j0j0j0b0C080j0j0b0j0j0j0C0j0b080j0j0C0b080b080j0b0j0j0C080b0j0j0j0j0j0j0b0j0j080C0b0j080b0j0j0j0j0j0j0j0C0j0j0j0b0j0j0C080b0j0j0j0j0j0j0b080b080b0K0b080b080b0j0j0j0j0j0j0j0C0j0j0u0j0j0V0j080b0j0C0j0j0j0b0j0r0C0b0j0j0j0j0j0j0j0j0j0C0j0b080b080b0j0C0C0j0C0j0j0j0u110u0j0j0j0j0j0j0j0j0C0j0j0u0j1c0j0j0j0j0j0j0j0j0V0C0u0j0C0C0V0C1Z0j0j0j0C0j0j0j1v0u0j1c0j0j0j0C0j0j2g0j1c1v0C1Z0V0j4l0j0V0j0j2g0j1v0j1v2S1c7N1v",
                    "0w0j1c0j0V0j0j0V0V0V0j0m0V0j0C1c140j0j0j0C0V0C0j1v0j0N0j0C0j0j0j0V0j0j1v0N0j0j0V0j0j0j0j0j0j080b0j0j0j0j0j0j0j080b0j0C0j0j0j0b0j0j080u080b0j0j0j0j0j0j0b080b080b080C0b0j080b080b0j0j0j0j080b0j0C0j0j0j0b0j0j080u080b0j0j0j0j0j0j0b080b080b080b0r0b0j080b080b0j0j0j0j080b0j0b0r0j0j0b080b0j0j080b0j080b0j080b080b0j0j0j0j0j0b080b0r0C0b080b0j0j0j0j080b0b080b080j0j0j0b080b080b080b0j0j0j0j080b0j0b080j0j0j0j0b080b0j0j0r0b080b0j0j0j0j0j0b080b080j0b0r0b080j0b080b0j0j0j0j080b0j0b080j0j0j0j0b080b0j080b0r0b0j080b080b0j0j0j0j0j0b080b0r0C0b080b0j0j0j0j0j0j0b080j0j0j0b080b080b080b0j0j0j0r0b0j0b080j0j0j0j0b080b0r0b0r0b0j080b080b0j0j0j0j0j0j0b0r0j0j0j0b0j0j0j0j080b0j0b080j0j0j0j0b080b080b0j0r0b0j080b0j0j0j0j0j0j0j0b0r0C0b0j0j0j0j0j0j0j080b0j0C0j0j0j0b0j0C0r0b0j0j0j0j0j0j0b080b080u0r0b0j080b0j0j0j0j0j0j0j0b0r0C0u0j0j0j0C0j080b0j0C0j0j0j0u110b0j0j0j0j0j0j0j0j0j0C0j0b080b0j0j0C0C0j0C0j0j0j0b0j1c0j080b0j0j0j0j0j0j0V0j0j0u0j1c0j0j0j0C0j0j2g0j0j0j0C0j0j0V0j0b080b1c0C0V0j0j2g0j0j0V0j0j1c0j1Z0j0j0C0C0j1v",
                    "160j0j0V0j1c0j0C0j0C0j1f0j0V0C0j0j0C0j0j0j1G080b080u0V080b0j0j0V0j1v0j0u0j1c0j0j0j0C0j0j0j0C0C0j1D0b0j080b0j0j0j0j0C0j0b0r0C0j0b0j0C0C0j0j0j0j0j0j0j0j0j0b0r0b0r0j0b0j0j0j0C0j0b0r0j0j0j0b080b080j0b0C0j080b080b0j0j0j0j0j0j0b0C080j0j0b0j0j0j0C0j0b080j0j0j0j0b080b080j0b0C0r0j0b0j0j0j0j0j0j0b0C080j0j0b0j0j0j0C0j0j0j0j0C0j0j0b080b0j0j0C080b0j0j0j0j0j0j0b080b080b080C0b080b080b080b0j0j0j0j0j0b080C0j0j0b080b0j0j0C080b0j0j0j0j0j0j0b080j0b0C080j0j0b0j0j0j0j0j0j0b080j0b080C0b080b080b080b0j0j0j0j080b0j0C0j0j0b080b0j0j0C080b0j0j0j0j0j0j0b080j0b080u080j0j0b0j0j0j0j0j0j0b080C0j0j0b080b0j0j0C0j0j080b0j0j0j0j0j0b080b0C0r0b080b0j0j0j0j0j0j0b080j0b080u080b080b080b0j0j0j0C0j0b080j0j0j0j0b0j0j0j0C0j0j080b0j0j0j0j0j0b080b0C0r0b080b0j0j0j0j0j0j0b080j0b0r0b080b080b080b0j0j0j0r0b0j0b0r0j0j0j0b0j0j0j0r0b0j080b0j0j0j0j0j0j0j0b0r0C0b0j0j0j0j0j0j0j0b080j0C0u080b080b0j0j0j0r0b0j0C0C0j0b0j110b0j080b0j0j0j0j0j0j0u0r0C0b0j0j0j0j0j0j0j0j0j0C0j0j0j0b0j1c0j0C0j0j0j0b0j0814080b080b0j0j0j0j0j0j1c0j0u0j0j0V0j0j0j0j0j0j0j0u110u0j0j0j",
                    "020b0r0C0j0j0j0C0j0j0V0j0j0j0j0j0C0j1f0j0C0j0V1G0j0j0j0j0V0C0j0C1v0u0j0j0j0V0j0j0C0j0j0j1v0N0C0V0j0j0j0K0C250b0C0V0j0j0V0j0j2g0C0V0j0j0C0j0j0b081v0N0j0j0V0V0j0j0u0j1c0j080b0j0j0j0j0j0j0V0j0j0u0j0j0V0j0j0j0C0j0b080b080V0b0j080b0j0j0j0j0j0j0j0b0r0C0j0b0j0j0j0C0j080b0j0j0j0j0j0j0u0r0C0u0j0j0j0j0j0j0b080j0C0j0b080b080b0j0C0j080b0j0j0j0j0j0j0b080b110b0j0j0j0j0j0j0j0j0j0b0r0j0j0j0b0j0j0j0r0b0j0b080j0j0j0j0b080b080b080b0r0b0j080b080b0j0j0j0j0j0j0b0r0C0b080b0j0j0j0j080b0j0b080j0j0j0j0b080b080b0j0j0j0r0b0j0j0j0j0j0j0b080b0j080C0b0j080b080b0j0j0j0j080b0j0b0r0C0b080b0j0j0j0j080b0j0j0j0j0j0b080b080b080b0j0j080b0r0b0j0j0j0j0j0j0b0j0j080C0b0j080b080b0j0j0j0j0j0b080C0j0j0b080b0j0j0C0j0b080j0j0j0j0b080b080b080b0C0C080b0j0j0j0j0j0j0b0C0C080b080b080b0j0j0j0j0j0j0b0C080j0j0b0j0j0j0C0j0b080j0b080j0j0b080b080b080b0C0r0b0j0j0j0j0j0j0b080b0r0b0r0b0j080b080b0j0j0j0j0j0j0b0r0C0j0b0j0j0j0j0j0j0b080j0C0j0b080j0b0j0j0K0b0j0C0j0j0j0b080b0j0K0b0j080b0j0j0j0j0j0j0V0j0j0b0j0j0j0C0j0j0j0j",
                    "0l0C0K0N0r0N0j0r1G0V0m0j0V1c0C0j0j0j0j1O0N110u0j0j0j0C0j0j0V0C0j0u110u0j0j0j0C0j0j0j0C0C0j250j1c2S1v1v0j5x2g0j1c0j0j1c2z0j1c0j0j1c0j0N1v0V0C1v0C0b0C0V0j0j0C0j0C1v0u0j0C0C0j0j0j0C0j0j0j0u110u0j0j0j0C0j0C0C0C0b080b0j0C0j080b0j0C0j0j0j0u110u0j0j0j0C0j0j0j0C0j0j0j0u0C0r0u0j0j0j0j0j0j0b0r0b0V080b080b0j0C0j0j0j0V0j0j0b0j0j0j0C0j0j0j0j0j0j0j0b080j0b0C0r0j0b0j0j0j0C0j0b0r0b0r0j0b080b080b0j0C0j0j0j0j0j0j0j0j0b0j0C0r0b0j0j0j0j0j0j0b080b080j0b0r0b0r0j0b0j0j0j0j080b0j0b0r0j0j0j0b080b080b0j0j0j0j080b0j0j0j0j0j0j0b0j0j0j0r0b0j0j0j0j0j0j0b080b080b080b0r0C0b080b0j0j0j0j0j0b080b0r0C0b080b080b080b0j0j0j0j080b0j0C0j0j0j0b0j0j0C080b0j0j0j0j0j0j0b080j0b0C080j0j0b0j0j0j0j0j0j0b0r0b080j0j0b080b080b0j0j0j0j0j0j0b080j0j0j0j0b0j0j0j0r0b0j0b080j0j0j0j0j0b080b080b0C0r0b0j0j0j0j0j0j0b080b080j0C0b0j080b080b0j0j0j0j0j0j",
                    "0a0j0j0j0j0C0j0j0C0j0C0C0j0j0j0j0j0j0j0m0C0j0j0j0j0u080j0j0j1n0j0j0j0j0C0j0j0j0V0j0j0j1c0u0j0C0V0j0j0V0j0j1v0N0C0V2o1v1O2S2o141v0j1v4l0j1c0j1v2S2o0C0u1v0j0C0C2S1v0j1c0j0j1v0N251c0j1v0b1c1v1n1v0j0j0V0j0j1v0N1v0C0V0j0j1v0b0C0j0j0V1c0j0u0j1c0j0j0j0j0j0j0j0j1c0j0u0j0j0V0j0j0j0j0j0j0b080u110u0j0j0j0j0j0j1c0j0b0j080b0j0C0j0j0j0V0j0j0u0C0V0j0j0j0C0j0b080j1c0j0b0j0j0j0C0j0C0j0j0j0b080b080b0j0C0j080b0j0j0j0j0j0j0j0b0C0r0u0j0j0j0j0j0j0b080j0b0r0C0j0b0j0j0j0r0b0j0b0r0j0j0j0b080b080b0j0r0b0j080b0j0j0j0j0j0j0b0j0r0C0b0j0j0j0j0j0j0b080j0j0C0j0j0b080b0j0j0j0j0j0j0j0j0j0j0b080b080b080b0C0j0j080b0j0j0j0j0j0j0b0j0j0C080b0j0j0j0j0j0j0j0j0b0C080j0j0b0j0j0j0j0j",
                    "0n0Q0j1c14010q0V1c171k0u0r140V0j0j1c0C0N1O0j0V0j0j0j1c0j0u110u0C0j0C0V0C0j0j0b671v0j1v5Q1O2S2o2S1v4l1v0j1v2S2o0C1Z0j0C0C1O141v0j1c0j2z1O0j0V0j0j1v0b2H390j1c0j0V0C2z0j1c0j1v2g0C0V0j1O0b0j0j0V0C1c0j0u0j1c0j0j0j0j0j0j0j0j1c0N0j0j0V0j0j0C0j0j0b081v0u0j0j0j0C0j1c0N0j0j0C0j0j0j0C0j0j0j0u0C0r0u0j0j0j0C0j0b080j1c0j0b0j0C0C0j0C0C0j0b080b080u0C0j080b0j0C0j0j0j0u110u0j0j0j0j0j0j0j0j0C0C0j0b0j0j0j0C0j0C0C0j0b080b080b0j0C0j080b0j0C0j0j0j0b0j110b0j0j0j0j0j",
                    "0B0j0V0j0j0C0j0j0j0C0j0C0j0j0C0j0m0j0j0j0j0C0j0C0j0j0u0j1c0j0j0C0C0j0j0j0j0j0j0j0j0u110N0j0j0V0C0V0j0b081n080b0CrU1O5e2SbX2_1Z0V2o141v0j0C0C0j2z1v0j1c0j7N1O420j1c0j1v2S1c0j1v2S2_0b0j0V0j0j1v0N1v0j0j1c0j1v140j0V0j0j0C0C0b080u1v0C0V0u110u0j0j0j0C0j0j0j0C0C0N0C0V0j0j0C0j0j0b080u110u0C0j0C0u0r0C0u080b0j0j0C0j0j0j"
                };
                for (const std::string &m: months) {
                    int n = 0;
                    const int size = static_cast<int>(m.length()) / 2;
                    std::vector<int> l;
                    for (int y = 0; y < size; y++) {
                        const int z = y * 2;
                        int t = 0;
                        int c = 1;
                        for (int x = 1; x > -1; x--) {
                            t += c * static_cast<int>(chars.find(m.substr(z + x, 1)));
                            c *= 64;
                        }
                        n += t;
                        l.push_back(n);
                    }
                    LEAP.push_back(l);
                }
            });
            validate(year);
        }

        LunarYear(const LunarYear &other) : YearUnit(other.year) {
        }

        LunarYear &operator=(const LunarYear &other);

        static void validate(int year);

        static LunarYear from_year(int year);

        /**
         * @brief 干支
         * @return 干支
         */
        SixtyCycle get_sixty_cycle() const;

        /**
         * @brief 天数
         * @return 天数
         */
        int get_day_count() const;

        /**
         * @brief 月数
         * @return 月数
         */
        int get_month_count() const;

        std::string get_name() const override;

        LunarYear next(int n) const;

        /**
         * @brief 运
         * @return 运
         */
        Twenty get_twenty() const;

        /**
         * @brief 九星
         * @return 九星
         */
        NineStar get_nine_star() const;

        /**
         * @brief 太岁方位
         * @return 方位
         */
        Direction get_jupiter_direction() const;

        /**
         * @brief 闰月
         * @return 闰月数字，1代表闰1月，0代表无闰月
         */
        int get_leap_month() const;

        /**
         * @brief 灶马头
         * @return 灶马头
         */
        KitchenGodSteed get_kitchen_god_steed() const;

        /**
         * @brief 首月（农历月，即一月，俗称正月）
         * @return 农历月
         */
        LunarMonth get_first_month() const;

        /**
         * @brief 农历月列表
         * @return 农历月列表
         */
        std::vector<LunarMonth> get_months() const;
    };

    /**
     * @brief 农历季节
     */
    class LunarSeason : public LoopTyme {
    public:
        ~LunarSeason() override = default;

        static const std::vector<std::string> NAMES;

        explicit LunarSeason(const int index) : LoopTyme(NAMES, index) {
        }

        explicit LunarSeason(const std::string &name) : LoopTyme(NAMES, name) {
        }

        LunarSeason(const LunarSeason &other) = default;

        static LunarSeason from_index(int index);

        static LunarSeason from_name(const std::string &name);

        LunarSeason next(int n) const;
    };

    /**
     * @brief 逐月胎神
     */
    class FetusMonth;

    /**
     * @brief 节气
     */
    class SolarTerm : public LoopTyme {
    public:
        ~SolarTerm() override = default;

        static const std::vector<std::string> NAMES;

        explicit SolarTerm(const int year, const int index) : LoopTyme(NAMES, index) {
            const int size = get_size();
            init_by_year((year * size + index) / size, get_index());
        }

        explicit SolarTerm(const int year, const std::string &name) : LoopTyme(NAMES, name) {
            init_by_year(year, index);
        }

        static SolarTerm from_index(int year, int index);

        static SolarTerm from_name(int year, const std::string &name);

        SolarTerm next(int n) const;

        /**
         * @brief 是否节令
         * @return true/false
         */
        bool is_jie() const;

        /**
         * @brief 是否气令
         * @return true/false
         */
        bool is_qi() const;

        /**
         * @brief 儒略日（精确到秒）
         * @return 儒略日
         */
        JulianDay get_julian_day() const;

        /**
         * @brief 公历日（用于日历）
         * @return 公历日
         */
        SolarDay get_solar_day() const;

        /**
         * @brief 年
         * @return 年
         */
        int get_year() const;

        /**
         * @brief 儒略日（用于日历，只精确到日中午12:00）
         * @return 儒略日数
         */
        double get_cursory_julian_day() const;

    protected:
        /**
         * @brief 年
         */
        int year = 0;

        /**
         * @brief 儒略日（用于日历，只精确到日中午12:00）
         */
        double cursory_julian_day = 0;

        void init_by_year(int y, int offset);
    };

    /**
     * @brief 农历月
     */
    class LunarMonth : public MonthUnit {
    public:
        ~LunarMonth() override = default;

        static const std::vector<std::string> NAMES;

        LunarMonth(const LunarMonth &other): MonthUnit(other.year, other.month), leap(other.leap) {
        }

        LunarMonth &operator=(const LunarMonth &other);

        explicit LunarMonth(const int year, const int month) : MonthUnit(year, std::abs(month)), leap(month < 0) {
            validate(year, month);
        }

        static void validate(int year, int month);

        static LunarMonth from_ym(int year, int month);

        /**
         * @brief 农历年
         * @return 农历年
         */
        LunarYear get_lunar_year() const;

        /**
         * @brief 月
         * @return 月，当月为闰月时，返回负数
         */
        int get_month_with_leap() const;

        /**
         * @brief 干支
         * @return 干支
         */
        SixtyCycle get_sixty_cycle() const;

        /**
         * @brief 天数
         * @return 天数
         */
        int get_day_count() const;

        /**
         * @brief 位于当年的索引(0-12)
         * @return 索引
         */
        int get_index_in_year() const;

        std::string get_name() const override;

        std::string to_string() const override;

        LunarMonth next(int n) const;

        /**
         * @brief 农历季节
         * @return 农历季节
         */
        LunarSeason get_season() const;

        /**
         * @brief 初一的儒略日
         * @return 儒略日
         */
        JulianDay get_first_julian_day() const;

        /**
         * @brief 是否闰月
         * @return true/false
         */
        bool is_leap() const;

        /**
         * @brief 周数
         * @param start 起始星期，1234560分别代表星期一至星期天
         * @return 周数
         */
        int get_week_count(int start) const;

        /**
         * @brief 九星
         * @return 九星
         */
        NineStar get_nine_star() const;

        /**
         * @brief 太岁方位
         * @return 方位
         */
        Direction get_jupiter_direction() const;

        /**
         * @brief 逐月胎神
         * @return 逐月胎神
         */
        std::optional<FetusMonth> get_fetus() const;

        /**
         * @brief 小六壬
         * @return 小六壬
         */
        MinorRen get_minor_ren() const;

        /**
         * @brief 本月的农历周列表
         * @param start 星期几作为一周的开始，1234560分别代表星期一至星期天
         * @return 农历周列表
         */
        std::vector<LunarWeek> get_weeks(int start) const;

        /**
         * @brief 本月的农历日列表
         * @return 农历日列表
         */
        std::vector<LunarDay> get_days() const;

        /**
         * @brief 初一
         * @return 农历日
         */
        LunarDay get_first_day() const;

    protected:
        /**
         * @brief 是否闰月
         */
        bool leap;

        double get_new_moon() const;
    };

    /**
     * @brief 农历周
     */
    class LunarWeek : public WeekUnit {
    public:
        ~LunarWeek() override = default;

        explicit LunarWeek(const int year, const int month, const int index, const int start) : WeekUnit(year, month, index, start) {
            validate(year, month, index, start);
        }

        static void validate(int year, int month, int index, int start);

        static LunarWeek from_ym(int year, int month, int index, int start);

        /**
         * @brief 农历月
         * @return 农历月
         */
        LunarMonth get_lunar_month() const;

        std::string get_name() const override;

        std::string to_string() const override;

        LunarWeek next(int n) const;

        bool equals(const LunarWeek &other) const;

        /**
         * @brief 本周第1天
         * @return 农历日
         */
        LunarDay get_first_day() const;

        /**
         * @brief 本周农历日列表
         * @return 农历日列表
         */
        std::vector<LunarDay> get_days() const;
    };

    /**
     * @brief 逐日胎神
     */
    class FetusDay;

    /**
     * @brief 公历传统节日
     */
    class SolarFestival;
    /**
     * @brief 农历传统节日
     */
    class LunarFestival;

    /**
     * @brief 三柱（年柱、月柱、日柱）
     */
    class ThreePillars;

    /**
     * @brief 农历日
     */
    class LunarDay : public DayUnit {
    public:
        ~LunarDay() override = default;

        static const std::vector<std::string> NAMES;

        explicit LunarDay(const int year, const int month, const int day) : DayUnit(year, month, day) {
            validate(year, month, day);
        }

        static void validate(int year, int month, int day);

        static LunarDay from_ymd(int year, int month, int day);

        /**
         * @brief 农历月
         * @return 农历月
         */
        LunarMonth get_lunar_month() const;

        std::string get_name() const override;

        std::string to_string() const override;

        LunarDay next(int n) const;

        bool equals(const LunarDay &other) const;

        /**
         * @brief 是否在指定农历日之前
         * @param other 农历日
         * @return true/false
         */
        bool is_before(const LunarDay &other) const;

        /**
         * @brief 是否在指定农历日之后
         * @param other 农历日
         * @return true/false
         */
        bool is_after(const LunarDay &other) const;

        /**
         * @brief 星期
         * @return 星期
         */
        Week get_week() const;

        /**
         * @brief 干支
         * @return 干支
         */
        SixtyCycle get_sixty_cycle() const;

        /**
         * @brief 建除十二值神
         * @return 建除十二值神
         */
        Duty get_duty() const;

        /**
         * @brief 黄道黑道十二神
         * @return 黄道黑道十二神
         */
        TwelveStar get_twelve_star() const;

        /**
         * @brief 九星
         * @return 九星
         */
        NineStar get_nine_star() const;

        /**
         * @brief 太岁方位
         * @return 方位
         */
        Direction get_jupiter_direction() const;

        /**
         * @brief 逐日胎神
         * @return 逐日胎神
         */
        FetusDay get_fetus_day() const;

        /**
         * @brief 月相第几天
         * @return 月相第几天
         */
        PhaseDay get_phase_day() const;

        /**
         * @brief 月相
         * @return 月相
         */
        Phase get_phase() const;

        /**
         * @brief 六曜
         * @return 六曜
         */
        SixStar get_six_star() const;

        /**
         * @brief 公历日
         * @return 公历日
         */
        SolarDay get_solar_day() const;

        /**
         * @brief 干支日
         * @return 干支日
         */
        SixtyCycleDay get_sixty_cycle_day() const;

        /**
         * @brief 二十八宿
         * @return 二十八宿
         */
        TwentyEightStar get_twenty_eight_star() const;

        /**
         * @brief 神煞列表(吉神宜趋，凶神宜忌)
         * @return 神煞列表
         */
        std::vector<God> get_gods() const;

        /**
         * @brief 宜
         * @return 宜忌列表
         */
        std::vector<Taboo> get_recommends() const;

        /**
         * @brief 忌
         * @return 宜忌列表
         */
        std::vector<Taboo> get_avoids() const;

        /**
         * @brief 小六壬
         * @return 小六壬
         */
        MinorRen get_minor_ren() const;

        /**
         * @brief 农历传统节日
         * @return 农历传统节日，如果没有则返回空
         */
        std::optional<LunarFestival> get_festival() const;

        /**
         * @brief 三柱
         * @return 三柱
         */
        ThreePillars get_three_pillars() const;
    };

    /**
     * @brief 干支时辰
     */
    class SixtyCycleHour;

    /**
     * @brief 八字
     */
    class EightChar;

    /**
     * @brief 农历时辰
     */
    class LunarHour;

    /**
     * @brief 八字计算接口
     */
    class EightCharProvider {
    public:
        virtual ~EightCharProvider() = default;

        /**
         * @brief 八字
         * @param hour 农历时辰
         * @return 八字
         */
        virtual EightChar get_eight_char(LunarHour hour) const = 0;
    };

    /**
     * @brief 默认的八字计算（晚子时日柱算第二天）
     */
    class DefaultEightCharProvider : public EightCharProvider {
    public:
        EightChar get_eight_char(LunarHour hour) const override;
    };

    /**
     * @brief Lunar流派2的八字计算（晚子时日柱算当天）
     */
    class LunarSect2EightCharProvider : public EightCharProvider {
    public:
        EightChar get_eight_char(LunarHour hour) const override;
    };

    /**
     * @brief 农历时辰
     */
    class LunarHour : public SecondUnit {
    public:
        ~LunarHour() override = default;

        /**
         * @brief 八字计算接口
         */
        static EightCharProvider *provider;

        explicit LunarHour(const int year, const int month, const int day, const int hour, const int minute, const int second) : SecondUnit(year, month, day, hour, minute, second) {
            validate(year, month, day, hour, minute, second);
        }

        static void validate(int year, int month, int day, int hour, int minute, int second);

        static LunarHour from_ymd_hms(int year, int month, int day, int hour, int minute, int second);

        /**
         * @brief 农历日
         * @return 农历日
         */
        LunarDay get_lunar_day() const;

        std::string get_name() const override;

        std::string to_string() const override;

        LunarHour next(int n) const;

        /**
         * @brief 位于当天的索引
         * @return 索引
         */
        int get_index_in_day() const;

        /**
         * @brief 是否在指定农历时辰之前
         * @param other 农历时辰
         * @return true/false
         */
        bool is_before(const LunarHour &other) const;

        /**
         * @brief 是否在指定农历时辰之后
         * @param other 农历时辰
         * @return true/false
         */
        bool is_after(const LunarHour &other) const;

        /**
         * @brief 干支
         * @return 干支
         */
        SixtyCycle get_sixty_cycle() const;

        /**
         * @brief 黄道黑道十二神
         * @return 黄道黑道十二神
         */
        TwelveStar get_twelve_star() const;

        /**
         * @brief 九星
         * @return 九星
         */
        NineStar get_nine_star() const;

        /**
         * @brief 公历时刻
         * @return 公历时刻
         */
        SolarTime get_solar_time() const;

        /**
         * @brief 干支时辰
         * @return 干支时辰
         */
        SixtyCycleHour get_sixty_cycle_hour() const;

        /**
         * @brief 宜
         * @return 宜忌列表
         */
        std::vector<Taboo> get_recommends() const;

        /**
         * @brief 忌
         * @return 宜忌列表
         */
        std::vector<Taboo> get_avoids() const;

        /**
         * @brief 小六壬
         * @return 小六壬
         */
        MinorRen get_minor_ren() const;

        /**
         * @brief 八字
         * @return 八字
         */
        EightChar get_eight_char() const;
    };

    /**
     * @brief 节气第几天
     */
    class SolarTermDay : public AbstractCulture {
    public:
        ~SolarTermDay() override = default;

        explicit SolarTermDay(const SolarTerm &solar_term, const int day_index) : solar_term(solar_term), day_index(day_index) {
        }

        SolarTerm get_solar_term() const;

        int get_day_index() const;

        std::string to_string() const override;

        std::string get_name() const override;
    protected:
        /**
         * @brief 节气
         */
        SolarTerm solar_term;

        /**
         * @brief 天索引
         */
        int day_index;
    };

    /**
     * @brief 公历周
     */
    class SolarWeek;

    /**
     * @brief 公历月
     */
    class SolarMonth;

    /**
     * @brief 公历季度
     */
    class SolarSeason;

    /**
     * @brief 公历半年
     */
    class SolarHalfYear;

    /**
     * @brief 公历年
     */
    class SolarYear : public YearUnit {
    public:
        ~SolarYear() override = default;

        explicit SolarYear(const int year) : YearUnit(year) {
            validate(year);
        }

        static void validate(int year);

        static SolarYear from_year(int year);

        /**
         * @brief 天数（1582年355天，平年365天，闰年366天）
         * @return 天数
         */
        int get_day_count() const;

        /**
         * @brief 是否闰年(1582年以前，使用儒略历，能被4整除即为闰年。以后采用格里历，四年一闰，百年不闰，四百年再闰。)
         * @return true/false
         */
        bool is_leap() const;

        std::string get_name() const override;

        SolarYear next(int n) const;

        /**
         * @brief 月份列表，1年有12个月。
         * @return 月份列表
         */
        std::vector<SolarMonth> get_months() const;

        /**
         * @brief 季度列表，1年有4个季度。
         * @return 季度列表
         */
        std::vector<SolarSeason> get_seasons() const;

        /**
         * @brief 半年列表，1年有2个半年。
         * @return 半年列表
         */
        std::vector<SolarHalfYear> get_half_years() const;
    };

    /**
     * @brief 公历半年
     */
    class SolarHalfYear : public YearUnit {
    public:
        ~SolarHalfYear() override = default;

        static const std::vector<std::string> NAMES;

        explicit SolarHalfYear(const int year, const int index) : YearUnit(year) {
            validate(year, index);
            this->index = index;
        }

        static void validate(int year, int index);

        static SolarHalfYear from_index(int year, int index);

        /**
         * @brief 公历年
         * @return 公历年
         */
        SolarYear get_solar_year() const;

        /**
         * @brief 索引
         * @return 索引，0-1
         */
        int get_index() const;

        std::string get_name() const override;

        std::string to_string() const override;

        SolarHalfYear next(int n) const;

        /**
         * @brief 季度列表，半年有2个季度。
         * @return 季度列表
         */
        std::vector<SolarSeason> get_seasons() const;

        /**
         * @brief 月份列表，半年有6个月。
         * @return 月份列表
         */
        std::vector<SolarMonth> get_months() const;

    protected:
        /**
         * @brief 索引，0-1
         */
        int index;
    };

    /**
     * @brief 公历季度
     */
    class SolarSeason : public YearUnit {
    public:
        ~SolarSeason() override = default;

        static const std::vector<std::string> NAMES;

        explicit SolarSeason(const int year, const int index) : YearUnit(year) {
            validate(year, index);
            this->index = index;
        }

        static void validate(int year, int index);

        static SolarSeason from_index(int year, int index);

        /**
         * @brief 公历年
         * @return 公历年
         */
        SolarYear get_solar_year() const;

        /**
         * @brief 索引
         * @return 索引，0-3
         */
        int get_index() const;

        std::string get_name() const override;

        std::string to_string() const override;

        SolarSeason next(int n) const;

        /**
         * @brief 月份列表，1季度有3个月。
         * @return 月份列表
         */
        std::vector<SolarMonth> get_months() const;

    protected:
        /**
         * @brief 索引，0-3
         */
        int index;
    };

    /**
     * @brief 公历月
     */
    class SolarMonth : public MonthUnit {
    public:
        ~SolarMonth() override = default;

        static const std::vector<std::string> NAMES;
        static const int DAYS[];

        explicit SolarMonth(const int year, const int month) : MonthUnit(year, month) {
            validate(year, month);
        }

        static void validate(int year, int month);

        static SolarMonth from_ym(int year, int month);

        /**
         * @brief 公历年
         * @return 公历年
         */
        SolarYear get_solar_year() const;

        /**
         * @brief 天数（1582年10月只有21天)
         * @return 天数
         */
        int get_day_count() const;

        /**
         * @brief 位于当年的索引(0-11)
         * @return 索引
         */
        int get_index_in_year() const;

        /**
         * @brief 公历季度
         * @return 公历季度
         */
        SolarSeason get_season() const;

        /**
         * @brief 周数
         * @param start 起始星期，1234560分别代表星期一至星期天
         * @return 周数
         */
        int get_week_count(int start) const;

        std::string get_name() const override;

        std::string to_string() const override;

        SolarMonth next(int n) const;

        /**
         * @brief 本月的公历周列表
         * @param start 星期几作为一周的开始，1234560分别代表星期一至星期天
         * @return 公历周列表
         */
        std::vector<SolarWeek> get_weeks(int start) const;

        /**
         * @brief 本月的公历日列表
         * @return 公历日列表
         */
        std::vector<SolarDay> get_days() const;

        /**
         * @brief 本月第1天
         * @return 公历日
         */
        SolarDay get_first_day() const;
    };

    /**
     * @brief 候
     */
    class Phenology;

    /**
     * @brief 七十二候
     */
    class PhenologyDay;

    /**
     * @brief 藏历日，仅支持藏历1950年十二月初一（公历1951年1月8日）至藏历2050年十二月三十（公历2051年2月11日）
     */
    class RabByungDay;

    /**
     * @brief 回历日（公元622年7月16日为伊斯兰历元年元旦）
     */
    class HijriDay;

    /**
     * @brief 公历日
     */
    class SolarDay : public DayUnit {
    public:
        ~SolarDay() override = default;

        static const std::vector<std::string> NAMES;

        explicit SolarDay(const int year, const int month, const int day) : DayUnit(year, month, day) {
            validate(year, month, day);
        }

        static void validate(int year, int month, int day);

        static SolarDay from_ymd(int year, int month, int day);

        /**
         * @brief 公历月
         * @return 公历月
         */
        SolarMonth get_solar_month() const;

        /**
         * @brief 星期
         * @return 星期
         */
        Week get_week() const;

        /**
         * @brief 星座
         * @return 星座
         */
        Constellation get_constellation() const;

        std::string get_name() const override;

        std::string to_string() const override;

        SolarDay next(int n) const;

        /**
         * @brief 是否在指定公历日之前
         * @param other 公历日
         * @return true/false
         */
        bool is_before(const SolarDay &other) const;

        /**
         * @brief 是否在指定公历日之后
         * @param other 公历日
         * @return true/false
         */
        bool is_after(const SolarDay &other) const;

        bool equals(const SolarDay &other) const;

        /**
         * @brief 节气
         * @return 节气
         */
        SolarTerm get_term() const;

        /**
         * @brief 节气第几天
         * @return 节气第几天
         */
        SolarTermDay get_term_day() const;

        /**
         * @brief 公历周
         * @param start 起始星期，1234560分别代表星期一至星期天
         * @return 公历周
         */
        SolarWeek get_solar_week(int start) const;

        /**
         * @brief 候
         * @return 候
         */
        Phenology get_phenology() const;

        /**
         * @brief 七十二候
         * @return 七十二候
         */
        PhenologyDay get_phenology_day() const;

        /**
         * @brief 三伏天
         * @return 三伏天
         */
        std::optional<DogDay> get_dog_day() const;

        /**
         * @brief 数九天
         * @return 数九天
         */
        std::optional<NineDay> get_nine_day() const;

        /**
         * @brief 梅雨天（芒种后的第1个丙日入梅，小暑后的第1个未日出梅）
         * @return 梅雨天
         */
        std::optional<PlumRainDay> get_plum_rain_day() const;

        /**
         * @brief 人元司令分野
         * @return 人元司令分野
         */
        HideHeavenStemDay get_hide_heaven_stem_day() const;

        /**
         * @brief 位于当年的索引
         * @return 索引
         */
        int get_index_in_year() const;

        /**
         * @brief 公历日期相减，获得相差天数
         * @param other 公历日
         * @return 天数
         */
        int subtract(const SolarDay &other) const;

        /**
         * @brief 儒略日
         * @return 儒略日
         */
        JulianDay get_julian_day() const;

        /**
         * @brief 农历日
         * @return 农历日
         */
        LunarDay get_lunar_day() const;

        /**
         * @brief 干支日
         * @return 干支日
         */
        SixtyCycleDay get_sixty_cycle_day() const;

        /**
         * @brief 藏历日
         * @return 藏历日
         */
        RabByungDay get_rab_byung_day() const;

        /**
         * @brief 公历节日
         * @return 公历节日
         */
        std::optional<SolarFestival> get_festival() const;

        /**
         * @brief 月相第几天
         * @return 月相第几天
         */
        PhaseDay get_phase_day() const;

        /**
         * @brief 月相
         * @return 月相
         */
        Phase get_phase() const;

        /**
         * @brief 九星
         * @return 九星
         */
        NineStar get_nine_star() const;

        /**
         * @brief 回历日
         * @return 回历日
         */
        HijriDay get_hijri_day() const;
    };

    /**
     * @brief 公历周
     */
    class SolarWeek : public WeekUnit {
    public:
        ~SolarWeek() override = default;

        explicit SolarWeek(const int year, const int month, const int index, const int start) : WeekUnit(year, month, index, start) {
            validate(year, month, index, start);
        }

        static void validate(int year, int month, int index, int start);

        static SolarWeek from_ym(int year, int month, int index, int start);

        /**
         * @brief 公历月
         * @return 公历月
         */
        SolarMonth get_solar_month() const;

        /**
         * @brief 位于当年的索引
         * @return 索引
         */
        int get_index_in_year() const;

        std::string get_name() const override;

        std::string to_string() const override;

        SolarWeek next(int n) const;

        bool equals(const SolarWeek &other) const;

        /**
         * @brief 本周第1天
         * @return 公历日
         */
        SolarDay get_first_day() const;

        /**
         * @brief 本周公历日列表
         * @return 公历日列表
         */
        std::vector<SolarDay> get_days() const;
    };

    /**
     * @brief 公历时刻
     */
    class SolarTime : public SecondUnit {
    public:
        ~SolarTime() override = default;

        SolarTime(const SolarTime &other) : SecondUnit(other.year, other.month, other.day, other.hour, other.minute, other.second) {
        }

        SolarTime &operator=(const SolarTime &other);

        explicit SolarTime(const int year, const int month, const int day, const int hour, const int minute, const int second) : SecondUnit(year, month, day, hour, minute, second) {
            validate(year, month, day, hour, minute, second);
        }

        static void validate(int year, int month, int day, int hour, int minute, int second);

        static SolarTime from_ymd_hms(int year, int month, int day, int hour, int minute, int second);

        /**
         * @brief 公历日
         * @return 公历日
         */
        SolarDay get_solar_day() const;

        std::string get_name() const override;

        std::string to_string() const override;

        SolarTime next(int n) const;

        /**
         * @brief 是否在指定公历日之前
         * @param other 公历日
         * @return true/false
         */
        bool is_before(const SolarTime &other) const;

        /**
         * @brief 是否在指定公历日之后
         * @param other 公历日
         * @return true/false
         */
        bool is_after(const SolarTime &other) const;

        bool equals(const SolarTime &other) const;

        /**
         * @brief 节气
         * @return 节气
         */
        SolarTerm get_term() const;

        /**
         * @brief 候
         * @return 候
         */
        Phenology get_phenology() const;

        /**
         * @brief 公历时刻相减，获得相差秒数
         * @param other 公历时刻
         * @return 秒数
         */
        int subtract(const SolarTime &other) const;

        /**
         * @brief 儒略日
         * @return 儒略日
         */
        JulianDay get_julian_day() const;

        /**
         * @brief 干支时辰
         * @return 干支时辰
         */
        SixtyCycleHour get_sixty_cycle_hour() const;

        /**
         * @brief 农历时辰
         * @return 农历时辰
         */
        LunarHour get_lunar_hour() const;

        /**
         * @brief 月相
         * @return 月相
         */
        Phase get_phase() const;

    private:
        // 同一时刻的节气和农历时辰会被多个历法对象重复请求。
        // SolarTime 本身是值对象，日期不可变；缓存随对象生命周期结束。
        mutable std::optional<SolarTerm> term_cache;
        mutable std::optional<LunarHour> lunar_hour_cache;
    };

    /**
     * @brief 三柱（年柱、月柱、日柱）
     */
    class ThreePillars : public AbstractCulture {
    public:
        ~ThreePillars() override = default;

        explicit ThreePillars(const SixtyCycle &year, const SixtyCycle &month, const SixtyCycle &day) : AbstractCulture(), year(year), month(month), day(day) {
        }

        explicit ThreePillars(const std::string &year, const std::string &month, const std::string &day) : AbstractCulture(), year(SixtyCycle(year)), month(SixtyCycle(month)), day(SixtyCycle(day)) {
        }

        /**
         * @brief 年柱
         * @return 年柱
         */
        SixtyCycle get_year() const;

        /**
         * @brief 月柱
         * @return 月柱
         */
        SixtyCycle get_month() const;

        /**
         * @brief 日柱
         * @return 日柱
         */
        SixtyCycle get_day() const;

        /**
         * @brief 公历日列表
         * @param start_year 开始年(含)，支持1-9999年
         * @param end_year 结束年(含)，支持1-9999年
         * @return 公历日列表
         */
        std::vector<SolarDay> get_solar_days(int start_year, int end_year) const;

        std::string get_name() const override;

    protected:
        /**
         * @brief 年柱
         */
        SixtyCycle year;

        /**
         * @brief 月柱
         */
        SixtyCycle month;

        /**
         * @brief 日柱
         */
        SixtyCycle day;
    };

    /**
     * @brief 八字
     */
    class EightChar : public AbstractCulture {
    public:
        ~EightChar() override = default;

        explicit EightChar(const SixtyCycle &year, const SixtyCycle &month, const SixtyCycle &day, const SixtyCycle &hour) : AbstractCulture(), three_pillars(ThreePillars(year, month, day)), hour(hour) {
        }

        explicit EightChar(const std::string &year, const std::string &month, const std::string &day, const std::string &hour) : AbstractCulture(), three_pillars(ThreePillars(year, month, day)), hour(SixtyCycle(hour)) {
        }

        /**
         * @brief 年柱
         * @return 年柱
         */
        SixtyCycle get_year() const;

        /**
         * @brief 月柱
         * @return 月柱
         */
        SixtyCycle get_month() const;

        /**
         * @brief 日柱
         * @return 日柱
         */
        SixtyCycle get_day() const;

        /**
         * @brief 时柱
         * @return 时柱
         */
        SixtyCycle get_hour() const;

        /**
         * @brief 胎元
         * @return 胎元
         */
        SixtyCycle get_fetal_origin() const;

        /**
         * @brief 胎息
         * @return 胎息
         */
        SixtyCycle get_fetal_breath() const;

        /**
         * @brief 命宫
         * @return 命宫
         */
        SixtyCycle get_own_sign() const;

        /**
         * @brief 身宫
         * @return 身宫
         */
        SixtyCycle get_body_sign() const;

        /**
         * @brief 公历时刻列表
         * @param start_year 开始年(含)，支持1-9999年
         * @param end_year 结束年(含)，支持1-9999年
         * @return 公历时刻列表
         */
        std::vector<SolarTime> get_solar_times(int start_year, int end_year) const;

        std::string get_name() const override;

    protected:
        /**
         * @brief 三柱
         */
        ThreePillars three_pillars;

        /**
         * @brief 时柱
         */
        SixtyCycle hour;
    };

    /**
     * @brief 灶马头(灶神的坐骑)
     */
    class KitchenGodSteed : public AbstractCulture {
    public:
        ~KitchenGodSteed() override = default;

        static const std::vector<std::string> NUMBERS;

        explicit KitchenGodSteed(const int lunar_year) : AbstractCulture(), first_day_sixty_cycle(LunarDay::from_ymd(lunar_year, 1, 1).get_sixty_cycle()) {
        }

        static KitchenGodSteed from_lunar_year(int lunar_year);

        /**
         * @brief 几鼠偷粮
         * @return 几鼠偷粮
         */
        std::string get_mouse() const;

        /**
         * @brief 草子几分
         * @return 草子几分
         */
        std::string get_grass() const;

        /**
         * @brief 几牛耕田（正月第一个丑日是初几，就是几牛耕田）
         * @return 几牛耕田
         */
        std::string get_cattle() const;

        /**
         * @brief 花收几分
         * @return 花收几分
         */
        std::string get_flower() const;

        /**
         * @brief 几龙治水（正月第一个辰日是初几，就是几龙治水）
         * @return 几龙治水
         */
        std::string get_dragon() const;

        /**
         * @brief 几马驮谷
         * @return 几马驮谷
         */
        std::string get_horse() const;

        /**
         * @brief 几鸡抢米
         * @return 几鸡抢米
         */
        std::string get_chicken() const;

        /**
         * @brief 几姑看蚕
         * @return 几姑看蚕
         */
        std::string get_silkworm() const;

        /**
         * @brief 几屠共猪
         * @return 几屠共猪
         */
        std::string get_pig() const;

        /**
         * @brief 甲田几分
         * @return 甲田几分
         */
        std::string get_field() const;

        /**
         * @brief 几人分饼（正月第一个丙日是初几，就是几人分饼）
         * @return 几人分饼
         */
        std::string get_cake() const;

        /**
         * @brief 几日得金（正月第一个辛日是初几，就是几日得金）
         * @return 几日得金
         */
        std::string get_gold() const;

        /**
         * @brief 几人几丙
         * @return 几人几丙
         */
        std::string get_people_cakes() const;

        /**
         * @brief 几人几锄
         * @return 几人几锄
         */
        std::string get_people_hoes() const;

        std::string get_name() const override;

    protected:
        /**
         * @brief 正月初一的干支
         */
        SixtyCycle first_day_sixty_cycle;

        std::string by_heaven_stem(int n) const;

        std::string by_earth_branch(int n) const;
    };

    /**
     * @brief 逐月胎神（正十二月在床房，二三九十门户中，四六十一灶勿犯，五甲七子八厕凶。）
     */
    class FetusMonth : public LoopTyme {
    public:
        ~FetusMonth() override = default;

        static const std::vector<std::string> NAMES;

        explicit FetusMonth(const int index) : LoopTyme(NAMES, index) {
        }

        static std::optional<FetusMonth> from_lunar_month(const LunarMonth &lunar_month);

        FetusMonth next(int n) const;
    };

    /**
     * @brief 彭祖百忌
     */
    class PengZu : public AbstractCulture {
    public:
        ~PengZu() override = default;

        explicit PengZu(const SixtyCycle &sixty_cycle) : peng_zu_heaven_stem(PengZuHeavenStem::from_index(sixty_cycle.get_heaven_stem().get_index())), peng_zu_earth_branch(PengZuEarthBranch::from_index(sixty_cycle.get_earth_branch().get_index())) {
        }

        static PengZu from_sixty_cycle(const SixtyCycle &sixty_cycle);

        std::string get_name() const override;

        /**
         * @brief 天干彭祖百忌
         * @return 天干彭祖百忌
         */
        PengZuHeavenStem get_peng_zu_heaven_stem() const;

        /**
         * @brief 地支彭祖百忌
         * @return 地支彭祖百忌
         */
        PengZuEarthBranch get_peng_zu_earth_branch() const;

    protected:
        /**
         * @brief 天干彭祖百忌
         */
        PengZuHeavenStem peng_zu_heaven_stem;

        /**
         * @brief 地支彭祖百忌
         */
        PengZuEarthBranch peng_zu_earth_branch;
    };

    /**
     * @brief 干支日（立春换年，节令换月）
     */
    class SixtyCycleDay : public AbstractCulture {
    public:
        ~SixtyCycleDay() override = default;

        SixtyCycleDay(const SixtyCycleDay &other): solar_day(other.solar_day), month(other.month), day(other.day) {
        }

        SixtyCycleDay &operator=(const SixtyCycleDay &other);

        explicit SixtyCycleDay(const SolarDay &solar_day, const SixtyCycleMonth &month, const SixtyCycle &day) : AbstractCulture(), solar_day(solar_day), month(month), day(day) {
        }

        explicit SixtyCycleDay(const SolarDay &solar_day) : AbstractCulture(), solar_day(solar_day) {
            const int solar_year = solar_day.get_year();
            const SolarDay spring_solar_day = SolarTerm::from_index(solar_year, 3).get_solar_day();
            const LunarDay lunar_day = solar_day.get_lunar_day();
            LunarYear lunar_year = lunar_day.get_lunar_month().get_lunar_year();
            if (lunar_year.get_year() == solar_year) {
                if (solar_day.is_before(spring_solar_day)) {
                    lunar_year = lunar_year.next(-1);
                }
            } else if (lunar_year.get_year() < solar_year) {
                if (!solar_day.is_before(spring_solar_day)) {
                    lunar_year = lunar_year.next(1);
                }
            }
            const SolarTerm term = solar_day.get_term();
            int index = term.get_index() - 3;
            if (index < 0 && term.get_solar_day().is_after(spring_solar_day)) {
                index += 24;
            }
            this->month = SixtyCycleMonth(SixtyCycleYear::from_year(lunar_year.get_year()), LunarMonth::from_ym(solar_year, 1).get_sixty_cycle().next(static_cast<int>(std::floor(index * 1.0 / 2))));
            this->day = lunar_day.get_sixty_cycle();
        }

        static SixtyCycleDay from_solar_day(const SolarDay &solar_day);

        /**
         * @brief 公历日
         * @return 公历日
         */
        SolarDay get_solar_day() const;

        /**
         * @brief 干支月
         * @return 干支月
         */
        SixtyCycleMonth get_sixty_cycle_month() const;

        /**
         * @brief 年柱
         * @return 年柱
         */
        SixtyCycle get_year() const;

        /**
         * @brief 月柱
         * @return 月柱
         */
        SixtyCycle get_month() const;

        /**
         * @brief 干支
         * @return 干支
         */
        SixtyCycle get_sixty_cycle() const;

        std::string get_name() const override;

        std::string to_string() const override;

        /**
         * @brief 推移
         * @param n 推移天数
         * @return 干支日
         */
        SixtyCycleDay next(int n) const;

        /**
         * @brief 建除十二值神
         * @return 建除十二值神
         */
        Duty get_duty() const;

        /**
         * @brief 黄道黑道十二神
         * @return 黄道黑道十二神
         */
        TwelveStar get_twelve_star() const;

        /**
         * @brief 九星
         * @return 九星
         */
        NineStar get_nine_star() const;

        /**
         * @brief 太岁方位
         * @return 方位
         */
        Direction get_jupiter_direction() const;

        /**
         * @brief 逐日胎神
         * @return 逐日胎神
         */
        FetusDay get_fetus_day() const;

        /**
         * @brief 二十八宿
         * @return 二十八宿
         */
        TwentyEightStar get_twenty_eight_star() const;

        /**
         * @brief 神煞列表(吉神宜趋，凶神宜忌)
         * @return 神煞列表
         */
        std::vector<God> get_gods() const;

        /**
         * @brief 宜
         * @return 宜忌列表
         */
        std::vector<Taboo> get_recommends() const;

        /**
         * @brief 忌
         * @return 宜忌列表
         */
        std::vector<Taboo> get_avoids() const;

        /**
         * @brief 干支时辰列表
         * @return 干支时辰列表
         */
        std::vector<SixtyCycleHour> get_hours() const;

        /**
         * @brief 三柱
         * @return 三柱
         */
        ThreePillars get_three_pillars() const;

    protected:
        /**
         * @brief 公历日
         */
        SolarDay solar_day;

        /**
         * @brief 干支月
         */
        std::optional<SixtyCycleMonth> month;

        /**
         * @brief 日柱
         */
        std::optional<SixtyCycle> day;
    };

    /**
     * @brief 干支时辰（立春换年，节令换月，23点换日）
     */
    class SixtyCycleHour : public AbstractCulture {
    public:
        ~SixtyCycleHour() override = default;

        explicit SixtyCycleHour(const SolarTime &solar_time) : AbstractCulture(), solar_time(solar_time) {
            const int solar_year = solar_time.get_year();
            const SolarTime spring_solar_time = SolarTerm::from_index(solar_year, 3).get_julian_day().get_solar_time();
            const LunarHour lunar_hour = solar_time.get_lunar_hour();
            const LunarDay lunar_day = lunar_hour.get_lunar_day();
            LunarYear lunar_year = lunar_day.get_lunar_month().get_lunar_year();
            if (lunar_year.get_year() == solar_year) {
                if (solar_time.is_before(spring_solar_time)) {
                    lunar_year = lunar_year.next(-1);
                }
            } else if (lunar_year.get_year() < solar_year) {
                if (!solar_time.is_before(spring_solar_time)) {
                    lunar_year = lunar_year.next(1);
                }
            }

            SolarTerm term = solar_time.get_term();
            int index = term.get_index() - 3;
            if (index < 0 && term.get_julian_day().get_solar_time().is_after(SolarTerm::from_index(solar_year, 3).get_julian_day().get_solar_time())) {
                index += 24;
            }
            SixtyCycle d = lunar_day.get_sixty_cycle();
            if (solar_time.get_hour() >= 23) {
                d = d.next(1);
            }
            day = SixtyCycleDay(solar_time.get_solar_day(), SixtyCycleMonth(SixtyCycleYear::from_year(lunar_year.get_year()), LunarMonth::from_ym(solar_year, 1).get_sixty_cycle().next(static_cast<int>(std::floor(index * 0.5)))), d);
            hour = lunar_hour.get_sixty_cycle();
        }

        static SixtyCycleHour from_solar_time(const SolarTime &solar_time);

        /**
         * @brief 年柱
         * @return 年柱
         */
        SixtyCycle get_year() const;

        /**
         * @brief 月柱
         * @return 月柱
         */
        SixtyCycle get_month() const;

        /**
         * @brief 日柱
         * @return 日柱
         */
        SixtyCycle get_day() const;

        /**
         * @brief 干支
         * @return 干支
         */
        SixtyCycle get_sixty_cycle() const;

        /**
         * @brief 干支日
         * @return 干支日
         */
        SixtyCycleDay get_sixty_cycle_day() const;

        /**
         * @brief 公历时刻
         * @return 公历时刻
         */
        SolarTime get_solar_time() const;

        std::string get_name() const override;

        std::string to_string() const override;

        SixtyCycleHour next(int n) const;

        /**
         * @brief 位于当天的索引
         * @return 索引
         */
        int get_index_in_day() const;

        /**
         * @brief 九星
         * @return 九星
         */
        NineStar get_nine_star() const;

        /**
         * @brief 黄道黑道十二神
         * @return 黄道黑道十二神
         */
        TwelveStar get_twelve_star() const;

        /**
         * @brief 宜
         * @return 宜忌列表
         */
        std::vector<Taboo> get_recommends() const;

        /**
         * @brief 忌
         * @return 宜忌列表
         */
        std::vector<Taboo> get_avoids() const;

        /**
         * @brief 八字
         * @return 八字
         */
        EightChar get_eight_char() const;

    protected:
        /**
         * @brief 公历时刻
         */
        SolarTime solar_time;

        /**
         * @brief 干支日
         */
        std::optional<SixtyCycleDay> day;

        /**
         * @brief 时柱
         */
        std::optional<SixtyCycle> hour;
    };

    /**
     * @brief 逐日胎神
     */
    class FetusDay : public AbstractCulture {
    public:
        ~FetusDay() override = default;

        explicit FetusDay(const SixtyCycle &sixty_cycle) : AbstractCulture(), fetus_heaven_stem(FetusHeavenStem(sixty_cycle.get_heaven_stem().get_index() % 5)), fetus_earth_branch(FetusEarthBranch(sixty_cycle.get_earth_branch().get_index() % 6)) {
            constexpr int indices[] = {3, 3, 8, 8, 8, 8, 8, 1, 1, 1, 1, 1, 1, 6, 6, 6, 6, 6, 5, 5, 5, 5, 5, 5, 0, 0, 0, 0, 0, -9, -9, -9, -9, -9, -5, -5, -1, -1, -1, -3, -7, -7, -7, -7, -5, 7, 7, 7, 7, 7, 7, 2, 2, 2, 2, 2, 3, 3, 3, 3};
            const int index = indices[sixty_cycle.get_index()];
            side = index < 0 ? Side::IN : Side::OUT;
            direction = Direction::from_index(index);
        }

        explicit FetusDay(const SixtyCycleDay &sixty_cycle_day) : FetusDay(sixty_cycle_day.get_sixty_cycle()) {
        }

        explicit FetusDay(const LunarDay &lunar_day) : FetusDay(lunar_day.get_sixty_cycle()) {
        }

        static FetusDay from_sixty_cycle_day(const SixtyCycleDay &sixty_cycle_day);

        static FetusDay from_lunar_day(const LunarDay &lunar_day);

        std::string get_name() const override;

        /**
         * @brief 内外
         * @return 内外
         */
        Side get_side() const;

        /**
         * @brief 方位
         * @return 方位
         */
        Direction get_direction() const;

        /**
         * @brief 天干六甲胎神
         * @return 天干六甲胎神
         */
        FetusHeavenStem get_fetus_heaven_stem() const;

        /**
         * @brief 地支六甲胎神
         * @return 地支六甲胎神
         */
        FetusEarthBranch get_fetus_earth_branch() const;

    protected:
        /**
         * @brief 天干六甲胎神
         */
        FetusHeavenStem fetus_heaven_stem;

        /**
         * @brief 地支六甲胎神
         */
        FetusEarthBranch fetus_earth_branch;

        /**
         * @brief 内外
         */
        Side side;

        /**
         * @brief 方位
         */
        Direction direction = Direction::from_index(0);
    };

    /**
     * @brief 候
     */
    class Phenology : public LoopTyme {
    public:
        ~Phenology() override = default;

        static const std::vector<std::string> NAMES;

        explicit Phenology(const int year, const int index) : LoopTyme(NAMES, index) {
            this->year = year;
        }

        explicit Phenology(const int year, const std::string &name) : LoopTyme(NAMES, name) {
            const int size = get_size();
            this->year = (year * size + index) / size;
        }

        static Phenology from_index(int year, int index);

        static Phenology from_name(int year, const std::string &name);

        Phenology next(int n) const;

        /**
         * @brief 年
         * @return 年
         */
        int get_year() const;

        /**
         * @brief 三候
         * @return 三候
         */
        ThreePhenology get_three_phenology() const;

        /**
         * @brief 儒略日
         * @return 儒略日
         */
        JulianDay get_julian_day() const;

    protected:
        /**
         * @brief 年
         */
        int year;
    };

    /**
     * @brief 七十二候
     */
    class PhenologyDay : public AbstractCulture {
    public:
        ~PhenologyDay() override = default;

        explicit PhenologyDay(const Phenology &phenology, const int day_index) : phenology(phenology), day_index(day_index) {
        }

        Phenology get_phenology() const;

        int get_day_index() const;

        std::string to_string() const override;

        std::string get_name() const override;
    protected:
        /**
         * @brief 候
         */
        Phenology phenology;

        /**
         * @brief 天索引
         */
        int day_index;
    };

    /**
     * @brief 童限信息
     */
}  // namespace tyme
