// 阴盘奇门遁甲 · libqimen
// 基础类型：盘型、五行、四害、民用时间
#pragma once

#include <string>
#include <string_view>
#include <utility>

namespace qimen {

/// 六种盘型。数值属于稳定 ABI，不可更改。
enum class PanType {
    Shi = 1,        ///< 时盘
    Ke = 2,         ///< 刻盘
    Xin = 3,        ///< 心盘
    ShanXiang = 4,  ///< 山向
    ChuanRen = 5,   ///< 穿壬
    MingLi = 6,     ///< 命理
};

/// 五行。数值属于稳定 ABI，不可更改。
enum class WuXing {
    None = 0,  ///< 无
    Water = 1,  ///< 水
    Wood = 2,  ///< 木
    Fire = 3,  ///< 火
    Earth = 4,  ///< 土
    Metal = 5,  ///< 金
};

/// 四害与盘面标记。
enum class SiHai {
    None = 0,  ///< 无
    Xing = 1,    ///< 击刑
    Mu = 2,      ///< 入墓
    XingMu = 3,  ///< 刑 + 墓
    Po = 4,      ///< 门迫
    Kong = 5,    ///< 空亡
    Ma = 6,      ///< 驿马
};

/// 传统九宫宫号 1–9 的强类型版本。
///
/// 数组存储仍使用 0-based 下标；用 `palace_index()` 转换。
enum class PalaceNumber : int {
    One = 1,  ///< 一宫
    Two = 2,  ///< 二宫
    Three = 3,  ///< 三宫
    Four = 4,  ///< 四宫
    Five = 5,  ///< 五宫
    Six = 6,  ///< 六宫
    Seven = 7,  ///< 七宫
    Eight = 8,  ///< 八宫
    Nine = 9,  ///< 九宫
};

/// 传统宫号 1–9 -> 0-based 下标。
constexpr int palace_index(PalaceNumber palace) noexcept {
    return static_cast<int>(palace) - 1;
}

/// 强类型宫号 -> 传统宫号（1–9）。
constexpr int palace_number(PalaceNumber palace) noexcept {
    return static_cast<int>(palace);
}

/// 二十四节气序号，0=冬至，23=大雪。
enum class SolarTermIndex : int {
    WinterSolstice = 0,  ///< 冬至
    MinorCold = 1,  ///< 小寒
    MajorCold = 2,  ///< 大寒
    StartOfSpring = 3,  ///< 立春
    RainWater = 4,  ///< 雨水
    AwakeningOfInsects = 5,  ///< 惊蛰
    SpringEquinox = 6,  ///< 春分
    ClearAndBright = 7,  ///< 清明
    GrainRain = 8,  ///< 谷雨
    StartOfSummer = 9,  ///< 立夏
    GrainFull = 10,  ///< 小满
    GrainInEar = 11,  ///< 芒种
    SummerSolstice = 12,  ///< 夏至
    MinorHeat = 13,  ///< 小暑
    MajorHeat = 14,  ///< 大暑
    StartOfAutumn = 15,  ///< 立秋
    EndOfHeat = 16,  ///< 处暑
    WhiteDew = 17,  ///< 白露
    AutumnEquinox = 18,  ///< 秋分
    ColdDew = 19,  ///< 寒露
    FrostDescent = 20,  ///< 霜降
    StartOfWinter = 21,  ///< 立冬
    MinorSnow = 22,  ///< 小雪
    MajorSnow = 23,  ///< 大雪
};

/// 强类型节气序号 -> 0–23 整数。
constexpr int term_index_value(SolarTermIndex term) noexcept {
    return static_cast<int>(term);
}

/// 0–23 整数 -> 强类型节气序号（自动归一化）。
constexpr SolarTermIndex term_index_from_value(int value) noexcept {
    return static_cast<SolarTermIndex>(((value % 24) + 24) % 24);
}

/// 民用时间（本地时间，不带时区）。
///
/// 约定：
/// - 输入必须满足公历范围；
/// - `second` 允许 0–59；
/// - 不携带时区，所有历法计算按项目既定的北京时间口径；
/// - 非法输入由 `resolve_time`/`expected` 入口返回错误。
struct CivilTime {
    int year = 2000;    ///< 公历年
    int month = 1;      ///< 1–12
    int day = 1;        ///< 1–31，按公历实际月份
    int hour = 0;       ///< 0–23
    int minute = 0;     ///< 0–59
    int second = 0;     ///< 0–59
};

/// 盘型枚举 -> 稳定整数值。
constexpr int pan_type_value(PanType t) noexcept { return std::to_underlying(t); }

/// 稳定整数 -> 盘型；未知值回退时盘。
constexpr PanType pan_type_from_value(int v) noexcept {
    switch (v) {
        case 1: return PanType::Shi;
        case 2: return PanType::Ke;
        case 3: return PanType::Xin;
        case 4: return PanType::ShanXiang;
        case 5: return PanType::ChuanRen;
        case 6: return PanType::MingLi;
        default: return PanType::Shi;
    }
}

/// 盘型短名称（时盘/刻盘/心盘/山向/穿壬/命理）。
constexpr std::string_view pan_type_display_name(PanType t) noexcept {
    switch (t) {
        case PanType::Shi: return "时盘";
        case PanType::Ke: return "刻盘";
        case PanType::Xin: return "心盘";
        case PanType::ShanXiang: return "山向";
        case PanType::ChuanRen: return "穿壬";
        case PanType::MingLi: return "命理";
    }
    return "未知";
}

/// 盘型完整名称（山向奇门/命理奇门等）。
constexpr std::string_view pan_type_full_name(PanType t) noexcept {
    switch (t) {
        case PanType::Shi: return "时盘";
        case PanType::Ke: return "刻盘";
        case PanType::Xin: return "心盘";
        case PanType::ShanXiang: return "山向奇门";
        case PanType::ChuanRen: return "穿壬";
        case PanType::MingLi: return "命理奇门";
    }
    return "未知盘型";
}

/// 盘型持久化模式名。
constexpr std::string_view pan_type_save_mode(PanType t) noexcept {
    switch (t) {
        case PanType::Shi: return "shi";
        case PanType::Ke: return "ke";
        case PanType::Xin: return "xin";
        case PanType::ShanXiang: return "shanxiang";
        case PanType::ChuanRen: return "chuanren";
        case PanType::MingLi: return "mingli";
    }
    return "shi";
}

/// 持久化模式名 -> 盘型。
constexpr PanType pan_type_from_save_mode(std::string_view mode) noexcept {
    if (mode == "ke") return PanType::Ke;
    if (mode == "xin") return PanType::Xin;
    if (mode == "shanxiang") return PanType::ShanXiang;
    if (mode == "chuanren") return PanType::ChuanRen;
    if (mode == "mingli") return PanType::MingLi;
    return PanType::Shi;
}

/// 盘型是否需要真实时间输入。
constexpr bool pan_type_uses_real_time(PanType t) noexcept {
    return t == PanType::Shi || t == PanType::Ke || t == PanType::ChuanRen || t == PanType::MingLi;
}

/// 盘型是否支持用户自选局。
constexpr bool pan_type_supports_custom_ju(PanType t) noexcept {
    return t == PanType::Shi || t == PanType::Ke;
}

/// 盘型是否允许宫位交互。
constexpr bool pan_type_allows_palace_interaction(PanType t) noexcept {
    return t == PanType::Shi || t == PanType::Ke || t == PanType::Xin || t == PanType::MingLi;
}

/// 五行资源后缀（用于 Qt 主题键拼接；核心库不依赖 Qt）。
constexpr std::string_view wuxing_resource_suffix(WuXing wx) noexcept {
    switch (wx) {
        case WuXing::Wood: return "Wood";
        case WuXing::Fire: return "Fire";
        case WuXing::Earth: return "Earth";
        case WuXing::Metal: return "Metal";
        case WuXing::Water: return "Water";
        case WuXing::None: return "Metal";
    }
    return "Metal";
}

/// 五行枚举 -> 中文名称。
constexpr std::string_view wuxing_name(WuXing wx) noexcept {
    switch (wx) {
        case WuXing::Wood: return "木";
        case WuXing::Fire: return "火";
        case WuXing::Earth: return "土";
        case WuXing::Metal: return "金";
        case WuXing::Water: return "水";
        case WuXing::None: return "";
    }
    return "";
}

}  // namespace qimen
