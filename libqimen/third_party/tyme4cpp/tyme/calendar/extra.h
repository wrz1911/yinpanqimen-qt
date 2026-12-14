#pragma once

// 需要同时依赖太阳历与完整农历的历法辅助类型。
#include "tyme/calendar/lunar.h"

namespace tyme {
    /**
     * @brief 逐月胎神（正十二月在床房，二三九十门户中，四六十一灶勿犯，五甲七子八厕凶。）
     */
    class FetusMonth : public LoopTyme {
    public:
        ~FetusMonth() override = default;

        static const std::array<std::string_view, 12> NAMES;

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

        static const std::array<std::string_view, 72> NAMES;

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
     * @brief 公历时刻
     */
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

}
