#pragma once

// tyme 可选历法/节日/事件模块；不进入六盘核心路径。

#include <array>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "tyme/calendar/calendar.h"

namespace tyme {
    class LegalHoliday : public AbstractCulture {
    public:
        ~LegalHoliday() override = default;

        static const std::array<std::string_view, 9> NAMES;
        static std::string DATA;

        explicit LegalHoliday(const int year, const int month, const int day, const std::string &data): day(SolarDay::from_ymd(year, month, day)), name(std::string(NAMES[data[9] - '0'])), work(data[8] == '0'), target(compute_target(data)) {
        }

        static std::optional<LegalHoliday> from_ymd(int year, int month, int day);

        SolarDay get_day() const;

        SolarDay get_target() const;

        bool is_work() const;

        std::optional<LegalHoliday> next(int n) const;

        std::string to_string() const override;

        std::string get_name() const override;

    protected:
        /**
         * @brief 公历日
         */
        SolarDay day;

        /**
         * @brief 名称
         */
        std::string name;

        /**
         * @brief 是否上班
         */
        bool work;

        /**
         * @brief 节假日当天的公历日
         */
        SolarDay target;

    private:
        SolarDay compute_target(const std::string &data) const;
    };

    /**
     * @brief 藏历五行
     */
    class RabByungElement : public Element {
    public:
        static const std::array<std::string_view, 5> NAMES;

        ~RabByungElement() override = default;

        explicit RabByungElement(const int index) : Element(NAMES, index) {
        }

        explicit RabByungElement(std::string_view name) : Element(NAMES, name) {
        }

        static RabByungElement from_index(int index);

        static RabByungElement from_name(std::string_view name);

        RabByungElement next(int n) const;

        bool equals(const RabByungElement &other) const;

        /**
         * @brief 我生者
         * @return 五行
         */
        RabByungElement get_reinforce() const;

        /**
         * @brief 我克者
         * @return 五行
         */
        RabByungElement get_restrain() const;

        /**
         * @brief 生我者
         * @return 五行
         */
        RabByungElement get_reinforced() const;

        /**
         * @brief 克我者
         * @return 五行
         */
        RabByungElement get_restrained() const;
    };

    /**
     * @brief 藏历月，仅支持藏历1950年十二月至藏历2050年十二月
     */
    class RabByungMonth;

    /**
     * @brief 藏历年(公历1027年为藏历元年，第一饶迥火兔年）
     */
    class RabByungYear : public AbstractCulture {
    public:
        ~RabByungYear() override = default;

        explicit RabByungYear(const int rab_byung_index, const int element_index, const int zodiac_index): AbstractCulture(), rab_byung_index(rab_byung_index), element_index(element_index), zodiac_index(zodiac_index) {
            if (rab_byung_index < 0 || rab_byung_index > 150) {
                throw std::invalid_argument("illegal rab-byung index: " + std::to_string(rab_byung_index));
            }
            if (element_index < 0 || static_cast<std::size_t>(element_index) >= RabByungElement::NAMES.size()) {
                throw std::invalid_argument("illegal element index: " + std::to_string(element_index));
            }
            if (zodiac_index < 0 || static_cast<std::size_t>(zodiac_index) >= Zodiac::NAMES.size()) {
                throw std::invalid_argument("illegal zodiac index: " + std::to_string(zodiac_index));
            }
        }

        static void validate(int year);

        static RabByungYear from_sixty_cycle(int rab_byung_index, const SixtyCycle& sixty_cycle);

        static RabByungYear from_element_zodiac(int rab_byung_index, const RabByungElement& element, const Zodiac& zodiac);

        static RabByungYear from_year(int year);

        /**
         * @brief 饶迥序号
         * @return 数字，从0开始
         */
        int get_rab_byung_index() const;

        /**
         * @brief 干支
         * @return 干支
         */
        SixtyCycle get_sixty_cycle() const;

        /**
         * @brief 生肖
         * @return 生肖
         */
        Zodiac get_zodiac() const;

        /**
         * @brief 五行
         * @return 藏历五行
         */
        RabByungElement get_element() const;

        std::string get_name() const override;

        RabByungYear next(int n) const;

        /**
         * @brief 年
         * @return 年
         */
        int get_year() const;

        /**
         * @brief 闰月
         * @return 闰月数字，1代表闰1月，0代表无闰月
         */
        int get_leap_month() const;

        /**
         * @brief 公历年
         * @return 公历年
         */
        SolarYear get_solar_year() const;

        /**
         * @brief 月份数量
         * @return 数量
         */
        int get_month_count() const;

        /**
         * @brief 首月
         * @return 藏历月
         */
        RabByungMonth get_first_month() const;

        /**
         * @brief 藏历月列表
         * @return 藏历月列表
         */
        std::vector<RabByungMonth> get_months() const;
    protected:
        /**
         * @brief 饶迥(胜生周)序号，从0开始
         */
        int rab_byung_index;

        /**
         * @brief 五行索引，从0开始
         */
        int element_index;

        /**
         * @brief 生肖索引，从0开始
         */
        int zodiac_index;
    };

    /**
     * @brief 藏历月，仅支持藏历1950年十二月至藏历2050年十二月
     */
    class RabByungMonth : public MonthUnit {
    public:
        ~RabByungMonth() override = default;

        static const std::vector<std::string> ALIAS;
        static std::map<int, std::vector<int>> DAYS;

        explicit RabByungMonth(const int year, const int month);

        static void validate(int year, int month);

        static RabByungMonth from_ym(int year, int month);

        /**
         * @brief 藏历年
         * @return 藏历年
         */
        RabByungYear get_rab_byung_year() const;

        /**
         * @brief 月
         * @return 月，当月为闰月时，返回负数
         */
        int get_month_with_leap() const;

        /**
         * @brief 位于当年的索引
         * @return 索引(0-12)
         */
        int get_index_in_year() const;

        /**
         * @brief 是否闰月
         * @return true/false
         */
        bool is_leap() const;

        std::string get_name() const override;

        /**
         * @brief 别名
         * @return 别名
         */
        std::string get_alias() const;

        std::string to_string() const override;

        RabByungMonth next(int n) const;

        bool equals(const RabByungMonth &other) const;

        /**
         * @brief
         * @return
         */
        int get_day_count() const;

        /**
         * @brief 特殊日子列表
         * @return 特殊日子列表，闰日为正，缺日为负
         */
        std::vector<int> get_special_days() const;

        /**
         * @brief 闰日列表
         * @return 闰日列表
         */
        std::vector<int> get_leap_days() const;

        /**
         * @brief 缺日列表
         * @return 缺日列表
         */
        std::vector<int> get_miss_days() const;

        /**
         * @brief 首日
         * @return 藏历日
         */
        RabByungDay get_first_day() const;

        /**
         * @brief 本月的藏历日列表
         * @return 藏历日列表
         */
        std::vector<RabByungDay> get_days() const;
    protected:
        /**
         * @brief 是否闰月
         */
        bool leap;
    };

    /**
     * @brief 藏历日，仅支持藏历1950年十二月初一（公历1951年1月8日）至藏历2050年十二月三十（公历2051年2月11日）
     */
    class RabByungDay : public DayUnit {
    public:
        ~RabByungDay() override = default;

        static const std::array<std::string_view, 30> NAMES;

        explicit RabByungDay(const int year, const int month, const int day): DayUnit(year, month, std::abs(day)), leap(day < 0) {
            validate(year, month, day);
        }

        static void validate(int year, int month, int day);

        static RabByungDay from_ymd(int year, int month, int day);

        static RabByungDay from_solar_day(const SolarDay& solar_day);

        /**
         * @brief 藏历月
         * @return 藏历月
         */
        RabByungMonth get_rab_byung_month() const;

        /**
         * @brief 是否闰日
         * @return true/false
         */
        bool is_leap() const;

        /**
         * @brief 日
         * @return 日，当日为闰日时，返回负数
         */
        int get_day_with_leap() const;

        std::string get_name() const override;

        std::string to_string() const override;

        /**
         * @brief 藏历日相减
         * @param target 藏历日
         * @return 相差天数
         */
        int subtract(const RabByungDay& target) const;

        /**
         * @brief 公历日
         * @return 公历日
         */
        SolarDay get_solar_day() const;

        RabByungDay next(int n) const;
    protected:
        /**
         * @brief 是否闰日
         */
        bool leap;
    };

    /**
     * @brief 月相
     */
    class Phase : public LoopTyme {
    public:
        ~Phase() override = default;

        static const std::array<std::string_view, 8> NAMES;

        explicit Phase(const int lunar_year, const int lunar_month, const int index) : LoopTyme(NAMES, index) {
            const LunarMonth m = LunarMonth::from_ym(lunar_year, lunar_month).next(index / static_cast<int>(NAMES.size()));
            this->lunar_year = m.get_year();
            this->lunar_month = m.get_month_with_leap();
        }

        explicit Phase(const int lunar_year, const int lunar_month, const std::string &name) : LoopTyme(NAMES, name), lunar_year(lunar_year), lunar_month(lunar_month) {
        }

        static Phase from_index(int lunar_year, int lunar_month, int index);

        static Phase from_name(int lunar_year, int lunar_month, const std::string &name);

        Phase next(int n) const;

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
         * @brief 农历年
         */
        int lunar_year;

        /**
         * @brief 农历月
         */
        int lunar_month;

        SolarTime get_start_solar_time() const;
    };

    /**
     * @brief 月相第几天
     */
    class PhaseDay : public AbstractCulture {
    public:
        ~PhaseDay() override = default;

        explicit PhaseDay(const Phase& phase, const int day_index) : phase(phase), day_index(day_index) {
        }

        Phase get_phase() const;

        int get_day_index() const;

        std::string to_string() const override;

        std::string get_name() const override;
    protected:
        /**
         * @brief 月相
         */
        Phase phase;

        /**
         * @brief 天索引
         */
        int day_index;
    };

    class EventBuilder;

    /**
     * @brief 事件
     */
    class Event : public AbstractCulture {
    public:
        ~Event() override = default;

        explicit Event(std::string name, const std::string& data): name(std::move(name)), data(data) {
            validate(data);
        }

        static void validate(const std::string &data);

        static EventBuilder builder();

        static std::optional<Event> from_name(std::string_view name);

        /**
         * @brief 指定公历日的事件列表
         * @param d 公历日
         * @return 事件列表
         */
        static std::vector<Event> from_solar_day(const SolarDay &d);

        /**
         * @brief 所有事件
         * @return 事件列表
         */
        static std::vector<Event> all();

        int get_value(int index) const;

        std::array<int, 2> get_month(int year) const;

        /**
         * @brief 事件类型
         * @return 事件类型
         */
        EventType get_type() const;

        /**
         * @brief 名称
         * @return 名称
         */
        std::string get_name() const override;

        /**
         * @brief 数据
         * @return 数据
         */
        std::string get_data() const;

        /**
         * @brief 起始年
         * @return 年
         */
        int get_start_year() const;

        /**
         * @brief 公历日
         * @param year 年
         * @return 公历日，如果当年没有该事件，返回std::nullopt
         */
        std::optional<SolarDay> get_solar_day(int year) const;

    protected:
        friend class EventBuilder;

        int get_char_index(int index) const;

        std::optional<SolarDay> get_solar_day_by_solar_day(int year) const;

        std::optional<SolarDay> get_solar_day_by_lunar_day(int year) const;

        std::optional<SolarDay> get_solar_day_by_week(int year) const;

        std::optional<SolarDay> get_solar_day_by_term(int year) const;

        std::optional<SolarDay> get_solar_day_by_term_heaven_stem(int year) const;

        std::optional<SolarDay> get_solar_day_by_term_earth_branch(int year) const;

        /**
         * @brief 名称
         */
        std::string name;

        /**
         * @brief 数据
         */
        std::string data;
    };

    /**
     * @brief 事件构造器
     */
    class EventBuilder {
    public:
        EventBuilder() = default;

        EventBuilder name(const std::string &name);

        /**
         * @brief 公历日
         * @param solar_month 公历月（1至12）
         * @param solar_day 公历日（1至31）
         * @param delay_days 顺延天数，例如生日在2月29，非闰年没有2月29，是+1天，还是-1天（最远支持-31至31天）
         * @return 事件构建器
         */
        EventBuilder solar_day(int solar_month, int solar_day, int delay_days);

        /**
         * @brief 农历日
         * @param lunar_month 农历月（-12至-1，1至12，闰月为负）
         * @param lunar_day 农历日（1至30）
         * @param delay_days 顺延天数，例如生日在某月的三十，但下一年当月可能只有29天，是+1天，还是-1天（最远支持-31至31天）
         * @return 事件构建器
         */
        EventBuilder lunar_day(int lunar_month, int lunar_day, int delay_days);

        /**
         * @brief 公历第几个星期几
         * @param solar_month 公历月（1至12）
         * @param week_index 第几个星期（1为第1个星期，-1为倒数第1个星期）
         * @param week 星期几（0至6，0代表星期天，1代表星期一）
         * @return 事件构建器
         */
        EventBuilder solar_week(int solar_month, int week_index, int week);

        /**
         * @brief 节气
         * @param term_index 节气索引（0至23）
         * @param delay_days 顺延天数（最远支持-31至31天）
         * @return 事件构建器
         */
        EventBuilder term_day(int term_index, int delay_days);

        /**
         * @brief 节气天干
         * @param term_index 节气索引（0至23）
         * @param heaven_stem_index 天干索引（0至9）
         * @param delay_days 顺延天数（最远支持-31至31天）
         * @return 事件构建器
         */
        EventBuilder term_heaven_stem(int term_index, int heaven_stem_index, int delay_days);

        /**
         * @brief 节气地支
         * @param term_index 节气索引（0至23）
         * @param earth_branch_index 地支索引（0至11）
         * @param delay_days 顺延天数（最远支持-31至31天）
         * @return 事件构建器
         */
        EventBuilder term_earth_branch(int term_index, int earth_branch_index, int delay_days);

        /**
         * @brief 起始年
         * @param year 年
         * @return 事件构造器
         */
        EventBuilder start_year(int year);

        /**
         * @brief 偏移天数
         * @param days 天数（最远支持-31至31天）
         * @return 事件构造器
         */
        EventBuilder offset(int days);

        /**
         * @brief 生成事件
         * @return 事件
         */
        Event build() const;

    protected:
        static char get_char(int index);

        EventBuilder &set_value(int index, int n);

        EventBuilder &content(EventType type, int a, int b, int c);

        /**
         * @brief 编码事件类型
         * @param type 事件类型
         * @return 编码
         */
        static char encode_type(const EventType &type);

        /**
         * @brief 事件名称
         */
        std::string _name;

        /**
         * @brief 事件数据
         */
        std::array<char, 9> data = {'@', '_', '_', '_', '_', '_', '0', '0', '0'};
    };

    /**
     * @brief 事件管理器
     */
    class EventManager {
    public:
        /**
         * @brief 有效字符
         */
        static const std::string CHARS;

        /**
         * @brief 数据匹配的正则表达式
         */
        static const std::string REGEX;

        /**
         * @brief 全量事件数据
         */
        static std::string DATA;

        /**
         * @brief 删除事件
         * @param name 名称
         */
        static void remove(const std::string &name);

        /**
         * @brief 新增或更新事件
         * @param name 名称
         * @param event 事件
         */
        static void update(const std::string &name, const Event &event);

        /**
         * @brief 新增或更新事件
         * @param name 名称
         * @param data 事件数据
         */
        static void update_data(const std::string &name, const std::string &data);

    protected:
        static void save_or_update(const std::string &name, const std::string &data);
    };

    /**
     * @brief 节日抽象
     */
    class AbstractFestival : public AbstractCulture {
    public:
        ~AbstractFestival() override = default;

        explicit AbstractFestival(const int index, const Event& event, const DayUnit& day): index(index), event(event), day(day) {
        }

        /**
         * @brief 索引
         * @return 索引
         */
        int get_index() const;

        /**
         * @brief 日
         * @return 日
         */
        DayUnit get_day() const;

        std::string get_name() const override;
    protected:
        /**
         * @brief 索引
         */
        int index;

        /**
         * @brief 事件
         */
        Event event;

        /**
         * @brief 日
         */
        DayUnit day;
    };

    /**
     * @brief 公历现代节日
     */
    class SolarFestival : public AbstractFestival {
    public:
        ~SolarFestival() override = default;

        static const std::array<std::string_view, 10> NAMES;
        static std::string DATA;

        explicit SolarFestival(const int index, const Event& event, const SolarDay& day) : AbstractFestival(index, event, day) {
        }

        static std::optional<SolarFestival> from_index(int year, int index);

        static std::optional<SolarFestival> from_ymd(int year, int month, int day);

        SolarDay get_day() const;

        int get_start_year() const;

        std::optional<SolarFestival> next(int n) const;

        std::string to_string() const override;
    };

    /**
     * @brief 农历传统节日（依据国家标准《农历的编算和颁行》GB/T 33661-2017）
     */
    class LunarFestival : public AbstractFestival {
    public:
        ~LunarFestival() override = default;

        static const std::array<std::string_view, 13> NAMES;
        static std::string DATA;

        explicit LunarFestival(const int index, const Event& event, const LunarDay& day) : AbstractFestival(index, event, day) {
        }

        static std::optional<LunarFestival> from_index(int year, int index);

        static std::optional<LunarFestival> from_ymd(int year, int month, int day);

        LunarDay get_day() const;

        std::optional<SolarTerm> get_solar_term() const;

        std::optional<LunarFestival> next(int n) const;

        std::string to_string() const override;
    };

    /**
     * @brief 回历月
     */
    class HijriMonth;

    /**
     * @brief 回历年
     */
    class HijriYear : public YearUnit {
    public:
        ~HijriYear() override = default;

        explicit HijriYear(const int year) : YearUnit(year) {
            validate(year);
        }

        static void validate(int year);

        static HijriYear from_year(int year);

        /**
         * @brief 天数（平年354天，闰年355天）
         * @return 天数
         */
        int get_day_count() const;

        /**
         * @brief 是否闰年(1个闰周为30年，1个闰周中第2、5、7、10、13、16、18、21、24、26、29年为闰年)
         * @return true/false
         */
        bool is_leap() const;

        std::string get_name() const override;

        HijriYear next(int n) const;

        /**
         * @brief 月份列表，1年有12个月。
         * @return 月份列表
         */
        std::vector<HijriMonth> get_months() const;

        /**
         * @brief 首月
         * @return 回历月
         */
        HijriMonth get_first_month() const;
    };

    /**
     * @brief 回历月
     */
    class HijriMonth : public MonthUnit {
    public:
        ~HijriMonth() override = default;

        static const std::array<std::string_view, 12> NAMES;

        explicit HijriMonth(const int year, const int month) : MonthUnit(year, month) {
            validate(year, month);
        }

        static void validate(int year, int month);

        static HijriMonth from_ym(int year, int month);

        /**
         * @brief 回历年
         * @return 回历年
         */
        HijriYear get_hijri_year() const;

        /**
         * @brief 天数（单数月30天，双数月29天，闰年第12月30天)
         * @return 天数
         */
        int get_day_count() const;

        /**
         * @brief 位于当年的索引(0-11)
         * @return 索引
         */
        int get_index_in_year() const;

        std::string get_name() const override;

        std::string to_string() const override;

        HijriMonth next(int n) const;

        /**
         * @brief 本月的回历日列表
         * @return 回历日列表
         */
        std::vector<HijriDay> get_days() const;

        /**
         * @brief 本月第1天
         * @return 回历日
         */
        HijriDay get_first_day() const;
    };

    /**
     * @brief 回历日（公元622年7月16日为伊斯兰历元年元旦）
     */
    class HijriDay : public DayUnit {
    public:
        ~HijriDay() override = default;

        static const std::array<std::string_view, 30> NAMES;

        explicit HijriDay(const int year, const int month, const int day) : DayUnit(year, month, day) {
            validate(year, month, day);
        }

        static void validate(int year, int month, int day);

        static HijriDay from_ymd(int year, int month, int day);

        /**
         * @brief 回历月
         * @return 回历月
         */
        HijriMonth get_hijri_month() const;

        std::string get_name() const override;

        std::string to_string() const override;

        HijriDay next(int n) const;

        /**
         * @brief 是否在指定回历日之前
         * @param other 回历日
         * @return true/false
         */
        bool is_before(const HijriDay &other) const;

        /**
         * @brief 是否在指定回历日之后
         * @param other 回历日
         * @return true/false
         */
        bool is_after(const HijriDay &other) const;

        bool equals(const HijriDay &other) const;

        /**
         * @brief 位于当年的索引
         * @return 索引
         */
        int get_index_in_year() const;

        /**
         * @brief 回历日期相减，获得相差天数
         * @param other 公历日
         * @return 天数
         */
        int subtract(const HijriDay &other) const;

        /**
         * @brief 儒略日
         * @return 儒略日
         */
        JulianDay get_julian_day() const;

        /**
         * @brief 公历日
         * @return 公历日
         */
        SolarDay get_solar_day() const;
    };
}  // namespace tyme
