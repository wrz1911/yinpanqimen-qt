#pragma once

// tyme 循环/民俗类型：只依赖 core.h，不依赖历法表或缓存。
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "core.h"

namespace tyme {
    class TwentyEightStar;
    /**
     * @brief 动物
     */
    class Animal : public LoopTyme {
    public:
        ~Animal() override = default;

        static const std::array<std::string_view, 28> NAMES;

        explicit Animal(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Animal(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Animal from_index(int index);

        static Animal from_name(const std::string &name);

        Animal next(int n) const;

        /**
         * @brief 二十八宿
         * @return 二十八宿
         */
        TwentyEightStar get_twenty_eight_star() const;
    };

    /**
     * @brief 星座
     */
    class Constellation : public LoopTyme {
    public:
        ~Constellation() override = default;

        static const std::array<std::string_view, 12> NAMES;

        explicit Constellation(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Constellation(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Constellation from_index(int index);

        static Constellation from_name(const std::string &name);

        Constellation next(int n) const;
    };

    /**
     * @brief 方位
     */
    class Direction;

    /**
     * @brief 五行
     */
    class Element : public LoopTyme {
    public:
        ~Element() override = default;

        static const std::array<std::string_view, 5> NAMES;

        explicit Element(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Element(const std::string &name) : LoopTyme(NAMES, name) {
        }

        explicit Element(const std::span<const std::string_view> names, const int index)
            : LoopTyme(names, index) {
        }

        explicit Element(const std::span<const std::string_view> names, const std::string &name)
            : LoopTyme(names, name) {
        }

        static Element from_index(int index);

        static Element from_name(const std::string &name);

        Element next(int n) const;

        bool equals(const Element &other) const;

        /**
         * @brief 我生者
         * @return 五行
         */
        Element get_reinforce() const;

        /**
         * @brief 我克者
         * @return 五行
         */
        Element get_restrain() const;

        /**
         * @brief 生我者
         * @return 五行
         */
        Element get_reinforced() const;

        /**
         * @brief 克我者
         * @return 五行
         */
        Element get_restrained() const;

        /**
         * @brief 方位
         * @return 方位
         */
        Direction get_direction() const;
    };

    /**
     * @brief 九野
     */
    class Land : public LoopTyme {
    public:
        ~Land() override = default;

        static const std::array<std::string_view, 9> NAMES;

        explicit Land(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Land(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Land from_index(int index);

        static Land from_name(const std::string &name);

        Land next(int n) const;

        /**
         * 方位
         * @return 方位
         */
        Direction get_direction() const;
    };

    /**
     * @brief 方位
     */
    class Direction : public LoopTyme {
    public:
        ~Direction() override = default;

        static const std::array<std::string_view, 9> NAMES;

        explicit Direction(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Direction(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Direction from_index(int index);

        static Direction from_name(const std::string &name);

        Direction next(int n) const;

        /**
         * @brief 九野
         * @return 九野
         */
        Land get_land() const;

        /**
         * @brief 五行
         * @return 五行
         */
        Element get_element() const;
    };

    /**
     * @brief 建除十二值神
     */
    class Duty : public LoopTyme {
    public:
        ~Duty() override = default;

        static const std::array<std::string_view, 12> NAMES;

        explicit Duty(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Duty(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Duty from_index(int index);

        static Duty from_name(const std::string &name);

        Duty next(int n) const;
    };

    /**
     * @brief 吉凶
     */
    class Luck : public LoopTyme {
    public:
        ~Luck() override = default;

        static const std::array<std::string_view, 2> NAMES;

        explicit Luck(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Luck(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Luck from_index(int index);

        static Luck from_name(const std::string &name);

        Luck next(int n) const;
    };

    /**
     * @brief 元（60年=1元）
     */
    class Sixty : public LoopTyme {
    public:
        ~Sixty() override = default;

        static const std::array<std::string_view, 3> NAMES;

        explicit Sixty(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Sixty(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Sixty from_index(int index);

        static Sixty from_name(const std::string &name);

        Sixty next(int n) const;
    };

    /**
     * @brief 纳音
     */
    class Sound : public LoopTyme {
    public:
        ~Sound() override = default;

        static const std::array<std::string_view, 30> NAMES;

        explicit Sound(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Sound(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Sound from_index(int index);

        static Sound from_name(const std::string &name);

        Sound next(int n) const;
    };

    /**
     * @brief 旬
     */
    class Ten : public LoopTyme {
    public:
        ~Ten() override = default;

        static const std::array<std::string_view, 6> NAMES;

        explicit Ten(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Ten(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Ten from_index(int index);

        static Ten from_name(const std::string &name);

        Ten next(int n) const;
    };

    /**
     * @brief 地势(长生十二神)
     */
    class Terrain : public LoopTyme {
    public:
        ~Terrain() override = default;

        static const std::array<std::string_view, 12> NAMES;

        explicit Terrain(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Terrain(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Terrain from_index(int index);

        static Terrain from_name(const std::string &name);

        Terrain next(int n) const;
    };

    /**
     * @brief 运（20年=1运，3运=1元）
     */
    class Twenty : public LoopTyme {
    public:
        ~Twenty() override = default;

        static const std::array<std::string_view, 9> NAMES;

        explicit Twenty(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Twenty(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Twenty from_index(int index);

        static Twenty from_name(const std::string &name);

        Twenty next(int n) const;

        /**
         * @brief 元
         */
        Sixty get_sixty() const;
    };

    /**
     * @brief 七曜（七政、七纬、七耀）
     */
    class SevenStar;

    /**
     * @brief 星期
     */
    class Week : public LoopTyme {
    public:
        ~Week() override = default;

        static const std::array<std::string_view, 7> NAMES;

        explicit Week(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Week(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Week from_index(int index);

        static Week from_name(const std::string &name);

        Week next(int n) const;

        /**
         * @brief 七曜
         * @return 七曜
         */
        SevenStar get_seven_star() const;
    };

    /**
     * @brief 七曜（七政、七纬、七耀）
     */
    class SevenStar : public LoopTyme {
    public:
        ~SevenStar() override = default;

        static const std::array<std::string_view, 7> NAMES;

        explicit SevenStar(const int index) : LoopTyme(NAMES, index) {
        }

        explicit SevenStar(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static SevenStar from_index(int index);

        static SevenStar from_name(const std::string &name);

        SevenStar next(int n) const;

        /**
         * @brief 星期
         * @return 星期
         */
        Week get_week() const;
    };

    /**
     * @brief 地支
     */
    class EarthBranch;

    /**
     * @brief 生肖
     */
    class Zodiac : public LoopTyme {
    public:
        ~Zodiac() override = default;

        static const std::array<std::string_view, 12> NAMES;

        explicit Zodiac(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Zodiac(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Zodiac from_index(int index);

        static Zodiac from_name(const std::string &name);

        Zodiac next(int n) const;

        bool equals(const Zodiac &other) const;

        /**
         * @brief 地支
         * @return 地支
         */
        EarthBranch get_earth_branch() const;
    };

    /**
     * @brief 神兽
     */
    class Beast;

    /**
     * @brief 宫
     */
    class Zone : public LoopTyme {
    public:
        ~Zone() override = default;

        static const std::array<std::string_view, 4> NAMES;

        explicit Zone(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Zone(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Zone from_index(int index);

        static Zone from_name(const std::string &name);

        Zone next(int n) const;

        /**
         * @brief 方位
         * @return 方位
         */
        Direction get_direction() const;

        /**
         * @brief 神兽
         * @return 神兽
         */
        Beast get_beast() const;
    };

    /**
     * @brief 神兽
     */
    class Beast : public LoopTyme {
    public:
        ~Beast() override = default;

        static const std::array<std::string_view, 4> NAMES;

        explicit Beast(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Beast(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Beast from_index(int index);

        static Beast from_name(const std::string &name);

        Beast next(int n) const;

        /**
         * @brief 宫
         * @return 宫
         */
        Zone get_zone() const;
    };

    /**
     * @brief 二十八宿
     */
    class TwentyEightStar : public LoopTyme {
    public:
        ~TwentyEightStar() override = default;

        static const std::array<std::string_view, 28> NAMES;

        explicit TwentyEightStar(const int index) : LoopTyme(NAMES, index) {
        }

        explicit TwentyEightStar(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static TwentyEightStar from_index(int index);

        static TwentyEightStar from_name(const std::string &name);

        TwentyEightStar next(int n) const;

        /**
         * @brief 七曜
         * @return 七曜
         */
        SevenStar get_seven_star() const;

        /**
         * @brief 九野
         * @return 九野
         */
        Land get_land() const;

        /**
         * @brief 宫
         * @return 宫
         */
        Zone get_zone() const;

        /**
         * @brief 动物
         * @return 动物
         */
        Animal get_animal() const;

        /**
         * @brief 吉凶
         * @return 吉凶
         */
        Luck get_luck() const;
    };

    /**
     * @brief 北斗九星
     */
    class Dipper : public LoopTyme {
    public:
        ~Dipper() override = default;

        static const std::array<std::string_view, 9> NAMES;

        explicit Dipper(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Dipper(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Dipper from_index(int index);

        static Dipper from_name(const std::string &name);

        Dipper next(int n) const;
    };

    /**
     * @brief 九星
     */
    class NineStar : public LoopTyme {
    public:
        ~NineStar() override = default;

        static const std::array<std::string_view, 9> NAMES;

        static const std::vector<std::string> COLORS;

        explicit NineStar(const int index) : LoopTyme(NAMES, index) {
        }

        explicit NineStar(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static NineStar from_index(int index);

        static NineStar from_name(const std::string &name);

        NineStar next(int n) const;

        /**
         * @brief 颜色
         * @return 颜色
         */
        std::string get_color() const;

        /**
         * @brief 五行
         * @return 五行
         */
        Element get_element() const;

        /**
         * @brief 北斗九星
         * @return 北斗九星
         */
        Dipper get_dipper() const;

        /**
         * @brief 方位
         * @return 方位
         */
        Direction get_direction() const;

        std::string to_string() const override;
    };

    /**
     * @brief 六曜（孔明六曜星）
     */
    class SixStar : public LoopTyme {
    public:
        ~SixStar() override = default;

        static const std::array<std::string_view, 6> NAMES;

        explicit SixStar(const int index) : LoopTyme(NAMES, index) {
        }

        explicit SixStar(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static SixStar from_index(int index);

        static SixStar from_name(const std::string &name);

        SixStar next(int n) const;
    };

    /**
     * @brief 十神
     */
    class TenStar : public LoopTyme {
    public:
        ~TenStar() override = default;

        static const std::array<std::string_view, 10> NAMES;

        explicit TenStar(const int index) : LoopTyme(NAMES, index) {
        }

        explicit TenStar(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static TenStar from_index(int index);

        static TenStar from_name(const std::string &name);

        TenStar next(int n) const;
    };

    /**
     * @brief 黄道黑道
     */
    class Ecliptic : public LoopTyme {
    public:
        ~Ecliptic() override = default;

        static const std::array<std::string_view, 2> NAMES;

        explicit Ecliptic(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Ecliptic(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Ecliptic from_index(int index);

        static Ecliptic from_name(const std::string &name);

        Ecliptic next(int n) const;

        /**
         * @brief 吉凶
         * @return 吉凶
         */
        Luck get_luck() const;
    };

    /**
    * @brief 黄道黑道十二神
    */
    class TwelveStar : public LoopTyme {
    public:
        ~TwelveStar() override = default;

        static const std::array<std::string_view, 12> NAMES;

        explicit TwelveStar(const int index) : LoopTyme(NAMES, index) {
        }

        explicit TwelveStar(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static TwelveStar from_index(int index);

        static TwelveStar from_name(const std::string &name);

        TwelveStar next(int n) const;

        /**
         * @brief 黄道黑道
         * @return 黄道黑道
         */
        Ecliptic get_ecliptic() const;
    };

    /**
     * @brief 三伏
     */
    class Dog : public LoopTyme {
    public:
        ~Dog() override = default;

        static const std::array<std::string_view, 3> NAMES;

        explicit Dog(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Dog(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Dog from_index(int index);

        static Dog from_name(const std::string &name);

        Dog next(int n) const;
    };

    /**
     * @brief 三伏天
     */
    class DogDay : public AbstractCulture {
    public:
        ~DogDay() override = default;

        explicit DogDay(const Dog& dog, const int day_index) : dog(dog), day_index(day_index) {
        }

        Dog get_dog() const;

        int get_day_index() const;

        std::string to_string() const override;

        std::string get_name() const override;
    protected:
        /**
         * @brief 三伏
         */
        Dog dog;

        /**
         * @brief 天索引
         */
        int day_index;
    };

    /**
     * @brief 天干六甲胎神（《天干六甲胎神歌》甲己之日占在门，乙庚碓磨休移动。丙辛厨灶莫相干，丁壬仓库忌修弄。戊癸房床若移整，犯之孕妇堕孩童。）
     */
    class FetusHeavenStem : public LoopTyme {
    public:
        ~FetusHeavenStem() override = default;

        static const std::array<std::string_view, 5> NAMES;

        explicit FetusHeavenStem(const int index) : LoopTyme(NAMES, index) {
        }

        static FetusHeavenStem from_index(int index);

        FetusHeavenStem next(int n) const;
    };

    /**
     * @brief 地支六甲胎神（《地支六甲胎神歌》子午二日碓须忌，丑未厕道莫修移。寅申火炉休要动，卯酉大门修当避。辰戌鸡栖巳亥床，犯着六甲身堕胎。）
     */
    class FetusEarthBranch : public LoopTyme {
    public:
        ~FetusEarthBranch() override = default;

        static const std::array<std::string_view, 6> NAMES;

        explicit FetusEarthBranch(const int index) : LoopTyme(NAMES, index) {
        }

        static FetusEarthBranch from_index(int index);

        FetusEarthBranch next(int n) const;
    };

    /**
     * @brief 数九
     */
    class Nine : public LoopTyme {
    public:
        ~Nine() override = default;

        static const std::array<std::string_view, 9> NAMES;

        explicit Nine(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Nine(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Nine from_index(int index);

        static Nine from_name(const std::string &name);

        Nine next(int n) const;
    };

    /**
     * @brief 数九天
     */
    class NineDay : public AbstractCulture {
    public:
        ~NineDay() override = default;

        explicit NineDay(const Nine &nine, const int day_index) : nine(nine), day_index(day_index) {
        }

        Nine get_nine() const;

        int get_day_index() const;

        std::string to_string() const override;

        std::string get_name() const override;
    protected:
        /**
         * @brief 数九
         */
        Nine nine;

        /**
         * @brief 天索引
         */
        int day_index;
    };

    /**
     * @brief 天干彭祖百忌
     */
    class PengZuHeavenStem : public LoopTyme {
    public:
        ~PengZuHeavenStem() override = default;

        static const std::array<std::string_view, 10> NAMES;

        explicit PengZuHeavenStem(const int index) : LoopTyme(NAMES, index) {
        }

        explicit PengZuHeavenStem(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static PengZuHeavenStem from_index(int index);

        static PengZuHeavenStem from_name(const std::string &name);

        PengZuHeavenStem next(int n) const;
    };

    /**
     * @brief 地支彭祖百忌
     */
    class PengZuEarthBranch : public LoopTyme {
    public:
        ~PengZuEarthBranch() override = default;

        static const std::array<std::string_view, 12> NAMES;

        explicit PengZuEarthBranch(const int index) : LoopTyme(NAMES, index) {
        }

        explicit PengZuEarthBranch(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static PengZuEarthBranch from_index(int index);

        static PengZuEarthBranch from_name(const std::string &name);

        PengZuEarthBranch next(int n) const;
    };

    /**
     * @brief 三候
     */
    class ThreePhenology : public LoopTyme {
    public:
        ~ThreePhenology() override = default;

        static const std::array<std::string_view, 3> NAMES;

        explicit ThreePhenology(const int index) : LoopTyme(NAMES, index) {
        }

        explicit ThreePhenology(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static ThreePhenology from_index(int index);

        static ThreePhenology from_name(const std::string &name);

        ThreePhenology next(int n) const;
    };

    /**
     * @brief 梅雨
     */
    class PlumRain : public LoopTyme {
    public:
        ~PlumRain() override = default;

        static const std::array<std::string_view, 2> NAMES;

        explicit PlumRain(const int index) : LoopTyme(NAMES, index) {
        }

        explicit PlumRain(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static PlumRain from_index(int index);

        static PlumRain from_name(const std::string &name);

        PlumRain next(int n) const;
    };

    /**
     * @brief 梅雨天
     */
    class PlumRainDay : public AbstractCulture {
    public:
        ~PlumRainDay() override = default;

        explicit PlumRainDay(const PlumRain &plum_rain, const int day_index) : plum_rain(plum_rain), day_index(day_index) {
        }

        PlumRain get_plum_rain() const;

        int get_day_index() const;

        std::string to_string() const override;

        std::string get_name() const override;
    protected:
        /**
         * @brief 梅雨
         */
        PlumRain plum_rain;

        /**
         * @brief 天索引
         */
        int day_index;
    };

    /**
     * @brief 小六壬
     */
    class MinorRen : public LoopTyme {
    public:
        ~MinorRen() override = default;

        static const std::array<std::string_view, 6> NAMES;

        explicit MinorRen(const int index) : LoopTyme(NAMES, index) {
        }

        explicit MinorRen(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static MinorRen from_index(int index);

        static MinorRen from_name(const std::string &name);

        MinorRen next(int n) const;

        /**
         * @brief 吉凶
         * @return 吉凶
         */
        Luck get_luck() const;

        /**
         * @brief 五行
         * @return 五行
         */
        Element get_element() const;
    };

    /**
     * @brief 天干（天元）
     */
    class HeavenStem : public LoopTyme {
    public:
        ~HeavenStem() override = default;

        static const std::array<std::string_view, 10> NAMES;

        explicit HeavenStem(const int index) : LoopTyme(NAMES, index) {
        }

        explicit HeavenStem(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static HeavenStem from_index(int index);

        static HeavenStem from_name(const std::string &name);

        HeavenStem next(int n) const;

        /**
         * @brief 五行
         * @return 五行
         */
        Element get_element() const;

        /**
         * @brief 阴阳
         * @return 阴阳
         */
        YinYang get_yin_yang() const;

        /**
         * @brief 十神（生我者，正印偏印。我生者，伤官食神。克我者，正官七杀。我克者，正财偏财。同我者，劫财比肩。）
         * @param target 天干
         * @return 十神
         */
        TenStar get_ten_star(const HeavenStem &target) const;

        /**
         * @brief 方位
         * @return 方位
         */
        Direction get_direction() const;

        /**
         * @brief 喜神方位（《喜神方位歌》甲己在艮乙庚乾，丙辛坤位喜神安。丁壬只在离宫坐，戊癸原在在巽间。）
         * @return 方位
         */
        Direction get_joy_direction() const;

        /**
         * @brief 阳贵神方位（《阳贵神歌》甲戊坤艮位，乙己是坤坎，庚辛居离艮，丙丁兑与乾，震巽属何日，壬癸贵神安。）
         * @return 方位
         */
        Direction get_yang_direction() const;

        /**
         * @brief 阴贵神方位（《阴贵神歌》甲戊见牛羊，乙己鼠猴乡，丙丁猪鸡位，壬癸蛇兔藏，庚辛逢虎马，此是贵神方。）
         * @return 方位
         */
        Direction get_yin_direction() const;

        /**
         * @brief 财神方位（《财神方位歌》甲乙东北是财神，丙丁向在西南寻，戊己正北坐方位，庚辛正东去安身，壬癸原来正南坐，便是财神方位真。）
         * @return 方位
         */
        Direction get_wealth_direction() const;

        /**
         * @brief 福神方位（《福神方位歌》甲乙东南是福神，丙丁正东是堪宜，戊北己南庚辛坤，壬在乾方癸在西。）
         * @return 方位
         */
        Direction get_mascot_direction() const;

        /**
         * @brief 天干彭祖百忌
         * @return 天干彭祖百忌
         */
        PengZuHeavenStem get_peng_zu_heaven_stem() const;

        /**
         * @brief 地势(长生十二神)
         * @param earth_branch 地支
         * @return 地势(长生十二神)
         */
        Terrain get_terrain(const EarthBranch &earth_branch) const;

        /**
         * @brief 五合（甲己合，乙庚合，丙辛合，丁壬合，戊癸合）
         * @return 天干
         */
        HeavenStem get_combine() const;

        /**
         * @brief 合化（甲己合化土，乙庚合化金，丙辛合化水，丁壬合化木，戊癸合化火）
         * @param target 天干
         * @return 五行，如果无法合化，返回std::nullopt
         */
        std::optional<Element> combine(const HeavenStem &target) const;

        bool equals(const HeavenStem &other) const;
    };

    /**
     * @brief 藏干（即人元，司令取天干，分野取天干的五行）
     */
    class HideHeavenStem : public AbstractCulture {
    public:
        ~HideHeavenStem() override = default;

        std::string get_name() const override;

        explicit HideHeavenStem(const HeavenStem &heaven_stem, const HideHeavenStemType type) : heaven_stem(heaven_stem), type(type) {
        }

        explicit HideHeavenStem(const std::string &heaven_stem_name, const HideHeavenStemType type) : heaven_stem(HeavenStem::from_name(heaven_stem_name)), type(type) {
        }

        explicit HideHeavenStem(const int heaven_stem_index, const HideHeavenStemType type) : heaven_stem(HeavenStem::from_index(heaven_stem_index)), type(type) {
        }

        /**
         * @brief 天干
         * @return 天干
         */
        HeavenStem get_heaven_stem() const;

        /**
         * @brief 藏干类型
         * @return 藏干类型
         */
        HideHeavenStemType get_type() const;

    protected:
        /**
         * @brief 天干
         */
        HeavenStem heaven_stem;

        /**
         * @brief 藏干类型
         */
        HideHeavenStemType type;
    };

    /**
     * @brief 人元司令分野（地支藏干+天索引）
     */
    class HideHeavenStemDay : public AbstractCulture {
    public:
        ~HideHeavenStemDay() override = default;

        explicit HideHeavenStemDay(const HideHeavenStem &hide_heaven_stem, const int day_index) : hide_heaven_stem(hide_heaven_stem), day_index(day_index) {
        }

        HideHeavenStem get_hide_heaven_stem() const;

        int get_day_index() const;

        std::string to_string() const override;

        std::string get_name() const override;
    protected:
        /**
         * @brief 藏干
         */
        HideHeavenStem hide_heaven_stem;

        /**
         * @brief 天索引
         */
        int day_index;
    };

    /**
     * @brief 地支（地元）
     */
    class EarthBranch : public LoopTyme {
    public:
        ~EarthBranch() override = default;

        static const std::array<std::string_view, 12> NAMES;

        explicit EarthBranch(const int index) : LoopTyme(NAMES, index) {
        }

        explicit EarthBranch(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static EarthBranch from_index(int index);

        static EarthBranch from_name(const std::string &name);

        EarthBranch next(int n) const;

        /**
         * @brief 五行
         * @return 五行
         */
        Element get_element() const;

        /**
         * @brief 阴阳
         * @return 阴阳
         */
        YinYang get_yin_yang() const;

        /**
         * @brief 藏干之本气
         * @return 天干
         */
        HeavenStem get_hide_heaven_stem_main() const;

        /**
         * @brief 藏干之中气，无中气返回std::nullopt
         * @return 天干
         */
        std::optional<HeavenStem> get_hide_heaven_stem_middle() const;

        /**
         * @brief 藏干之余气，无余气返回std::nullopt
         * @return 天干
         */
        std::optional<HeavenStem> get_hide_heaven_stem_residual() const;

        /**
         * @brief 藏干列表
         * @return 藏干列表
         */
        std::vector<HideHeavenStem> get_hide_heaven_stems() const;

        /**
         * @brief 生肖
         * @return 生肖
         */
        Zodiac get_zodiac() const;

        /**
         * @brief 方位
         * @return 方位
         */
        Direction get_direction() const;

        /**
         * @brief 煞（逢巳日、酉日、丑日必煞东；亥日、卯日、未日必煞西；申日、子日、辰日必煞南；寅日、午日、戌日必煞北。）
         * @return 方位
         */
        Direction get_ominous() const;

        /**
         * @brief 地支彭祖百忌
         * @return 地支彭祖百忌
         */
        PengZuEarthBranch get_peng_zu_earth_branch() const;

        /**
         * @brief 六冲（子午冲，丑未冲，寅申冲，辰戌冲，卯酉冲，巳亥冲）
         * @return 地支
         */
        EarthBranch get_opposite() const;

        /**
         * @brief 六合（子丑合，寅亥合，卯戌合，辰酉合，巳申合，午未合）
         * @return 地支
         */
        EarthBranch get_combine() const;

        /**
         * @brief 六害（子未害、丑午害、寅巳害、卯辰害、申亥害、酉戌害）
         * @return 地支
         */
        EarthBranch get_harm() const;

        /**
         * @brief 合化（子丑合化土，寅亥合化木，卯戌合化火，辰酉合化金，巳申合化水，午未合化土）
         * @param target 地支
         * @return 五行，如果无法合化，返回std::nullopt
         */
        std::optional<Element> combine(const EarthBranch &target) const;
    };

    /**
     * @brief 彭祖百忌
     */
    class PengZu;

    /**
     * @brief 六十甲子(六十干支周)
     */
    class SixtyCycle : public LoopTyme {
    public:
        ~SixtyCycle() override = default;

        static const std::array<std::string_view, 60> NAMES;

        explicit SixtyCycle(const int index) : LoopTyme(NAMES, index) {
        }

        explicit SixtyCycle(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static SixtyCycle from_index(int index);

        static SixtyCycle from_name(const std::string &name);

        SixtyCycle next(int n) const;

        /**
         * @brief 天干
         * @return 天干
         */
        HeavenStem get_heaven_stem() const;

        /**
         * @brief 地支
         * @return 地支
         */
        EarthBranch get_earth_branch() const;

        /**
         * @brief 纳音
         * @return 纳音
         */
        Sound get_sound() const;

        /**
         * @brief 彭祖百忌
         * @return 彭祖百忌
         */
        PengZu get_peng_zu() const;

        /**
         * @brief 旬
         * @return 旬
         */
        Ten get_ten() const;

        /**
         * @brief 旬空(空亡)，因地支比天干多2个，旬空则为每一轮干支一一配对后多出来的2个地支
         * @return 旬空(空亡)
         */
        std::vector<EarthBranch> get_extra_earth_branches() const;
    };

    /**
     * @brief 神煞
     */
    class God : public LoopTyme {
    public:
        ~God() override = default;

        static const std::array<std::string_view, 151> NAMES;

        explicit God(const int index) : LoopTyme(NAMES, index) {
        }

        explicit God(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static God from_index(int index);

        static God from_name(const std::string &name);

        static std::vector<God> get_day_gods(const SixtyCycle &month, const SixtyCycle &day);

        God next(int n) const;

        /**
         * @brief 吉凶
         * @return 吉凶
         */
        Luck get_luck() const;

    protected:
        static const std::vector<std::string> DAY_GODS;
    };

    /**
     * @brief 宜忌
     */
    class Taboo : public LoopTyme {
    public:
        ~Taboo() override = default;

        static const std::array<std::string_view, 140> NAMES;

        explicit Taboo(const int index) : LoopTyme(NAMES, index) {
        }

        explicit Taboo(const std::string &name) : LoopTyme(NAMES, name) {
        }

        static Taboo from_index(int index);

        static Taboo from_name(const std::string &name);

        Taboo next(int n) const;

        /**
         * @brief 日宜
         * @param month 月干支
         * @param day 日干支
         * @return 宜忌列表
         */
        static std::vector<Taboo> get_day_recommends(const SixtyCycle &month, const SixtyCycle &day);

        /**
         * @brief 日忌
         * @param month 月干支
         * @param day 日干支
         * @return 宜忌列表
         */
        static std::vector<Taboo> get_day_avoids(const SixtyCycle &month, const SixtyCycle &day);

        /**
         * @brief 时辰宜
         * @param day 日干支
         * @param hour 时辰干支
         * @return 宜忌列表
         */
        static std::vector<Taboo> get_hour_recommends(const SixtyCycle &day, const SixtyCycle &hour);

        /**
         * @brief 时辰忌
         * @param day 日干支
         * @param hour 时辰干支
         * @return 宜忌列表
         */
        static std::vector<Taboo> get_hour_avoids(const SixtyCycle &day, const SixtyCycle &hour);

    protected:
        static const std::vector<std::string> DAY_TABOO;
        static const std::vector<std::string> HOUR_TABOO;

    private:
        static std::vector<Taboo> get_taboos(std::vector<std::string> data, int sup_index, int sub_index, int index);
    };

    /**
     * @brief 月相第几天
     */
    class PhaseDay;

    /**
     * @brief 月相
     */
    class Phase;

    /**
     * @brief 干支月
     */
    class SixtyCycleMonth;

    /**
     * @brief 干支年
     */
    class SixtyCycleYear : public AbstractCulture {
    public:
        ~SixtyCycleYear() override = default;

        explicit SixtyCycleYear(const int year) : AbstractCulture() {
            validate_range(year, -1, 9999, "sixty cycle year");
            this->year = year;
        }

        static SixtyCycleYear from_year(int year);

        /**
         * @brief 年
         * @return 年
         */
        int get_year() const;

        /**
         * @brief 干支
         * @return 干支
         */
        SixtyCycle get_sixty_cycle() const;

        std::string get_name() const override;

        SixtyCycleYear next(int n) const;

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
         * @return 太岁方位
         */
        Direction get_jupiter_direction() const;

        /**
         * @brief 首月（五虎遁：甲己之年丙作首，乙庚之岁戊为头，丙辛必定寻庚起，丁壬壬位顺行流，若问戊癸何方发，甲寅之上好追求。）
         * @return 干支月
         */
        SixtyCycleMonth get_first_month() const;

        /**
         * @brief 干支月列表
         * @return 干支月列表
         */
        std::vector<SixtyCycleMonth> get_months() const;

    protected:
        /**
         * @brief 年
         */
        int year;
    };

    /**
     * @brief 干支日
     */
    class SixtyCycleDay;

    /**
     * @brief 干支月
     */
    class SixtyCycleMonth : public AbstractCulture {
    public:
        ~SixtyCycleMonth() override = default;

        explicit SixtyCycleMonth(const SixtyCycleYear &year, const SixtyCycle &month) : AbstractCulture(), year(year), month(month) {
        }

        static SixtyCycleMonth from_index(int year, int index);

        /**
         * @brief 干支年
         * @return 干支年
         */
        SixtyCycleYear get_sixty_cycle_year() const;

        /**
         * @brief 年柱
         * @return 年柱
         */
        SixtyCycle get_year() const;

        /**
         * @brief 干支
         * @return 干支
         */
        SixtyCycle get_sixty_cycle() const;

        std::string get_name() const override;

        std::string to_string() const override;

        SixtyCycleMonth next(int n) const;

        /**
         * @brief 位于当年的索引(0-11)，寅月为0，依次类推
         * @return 索引
         */
        int get_index_in_year() const;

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
         * @brief 首日（节令当天）
         * @return 干支日
         */
        SixtyCycleDay get_first_day() const;

        /**
         * @brief 本月的干支日列表
         * @return 干支日列表
         */
        std::vector<SixtyCycleDay> get_days() const;

    protected:
        /**
         * @brief 干支年
         */
        SixtyCycleYear year;

        /**
         * @brief 月柱
         */
        SixtyCycle month;
    };

}  // namespace tyme
