// 阴盘奇门遁甲 · libqimen
// 算法层结果：字段命名稳定，供 UI/测试使用。
/// @file chart_result.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

#include <array>
#include <optional>
#include <string>

#include "qimen/types.h"

namespace qimen {

struct PillarResult {
    std::string gan_zhi;  ///< 干支
};

struct SiZhuResult {
    PillarResult year;  ///< 年
    PillarResult month;  ///< 月
    PillarResult day;  ///< 日
    PillarResult hour;  ///< 时

    /// 刻柱（仅刻盘有值；上游历史片段字段）。
    std::optional<std::string> minute;
};

struct LocatedResult {
    std::string name;   // 全名，如「天蓬星」
    std::string short_name;  // 简称，如「蓬」
    int palace = 0;  ///< 宫号（1–9）
};

struct MaResult {
    std::string zhi;  ///< 地支
    int palace = 0;  ///< 宫号（1–9）
    std::string position_id;  // ma1–ma4
};

struct PalaceResult {
    std::string shen;  ///< 八神
    std::string tian;  ///< 天盘干
    std::string di;  ///< 地盘干
    std::string xing;  ///< 九星
    std::string men;  ///< 八门
    std::string an_gan;  ///< 暗干
    bool kong = false;  ///< 是否空亡
    bool ma = false;  ///< 是否驿马
    bool tx = false;  ///< 天盘干击刑
    bool tm = false;  ///< 天盘干入墓
    bool dx = false;  ///< 地盘干击刑
    bool dm = false;  ///< 地盘干入墓
    bool mp = false;  ///< 门回本宫（引擎口径：门伏吟；不是门克宫的门迫）
};

struct GzResult {
    std::string gz;  ///< 干支
};

/// 算法层完整结果。
///
/// 下标约定：
/// - `palaces` / `hidden_stems` 使用传统宫号 1–9；
/// - 下标 0 保留不用；
/// - `palaces[5]` 为中宫，按约定可为 `std::nullopt`。
/// - `tian_men` / `di_hu` 使用 0–11 的十二位索引。
///
/// 这是值对象；`std::array` 保证固定大小，调用方可直接按宫号索引。
struct ChartResult {
    std::string gongli;     ///< 公历显示文本
    std::string nongli;     ///< 农历显示文本（历史字段：十二月可能少「腊」；准确文本用 time::lunar_texts）
    std::string yin_yang;   ///< "阴"/"阳"
    int ju_num = 0;         ///< 局数 1–9
    std::string ju_label;   ///< 例如「阳遁三局」
    std::string jieqi;      ///< 节气区间
    std::string yue_jiang;  ///< 月将
    SiZhuResult si_zhu;     ///< 年/月/日/时四柱
    GzResult xs;            ///< 旬首干支
    GzResult kw;            ///< 空亡干支
    MaResult ma;            ///< 驿马
    LocatedResult zf;       ///< 值符
    LocatedResult zs;       ///< 值使
    /// 九宫暗干，下标 1–9；0 未用。
    std::array<std::string, 10> hidden_stems{};
    int dgg = 0;  ///< 值符定位宫（1–9）
    int sgg = 0;  ///< 值符落宫（1–9）
    int mg = 0;  ///< 值使门落宫（1–9）
    /// 十二位天门，下标 0–11。
    std::array<std::string, 12> tian_men{};
    /// 十二位地户，下标 0–11。
    std::array<std::string, 12> di_hu{};

    /// 九宫结果，下标 1–9；中宫 5 允许为 nullopt，下标 0 未用。
    std::array<std::optional<PalaceResult>, 10> palaces{};

    bool is_fu_all = false;  ///< 是否全局伏吟
    bool is_y = false;  ///< 是否阴遁

    /// 安全的宫号访问器；越界返回 nullptr。
    const PalaceResult *palace(int palace_number) const noexcept {
        if (palace_number < 1 || palace_number > 9) return nullptr;
        const auto &value = palaces[static_cast<std::size_t>(palace_number)];
        return value ? &*value : nullptr;
    }
    PalaceResult *palace(int palace_number) noexcept {
        if (palace_number < 1 || palace_number > 9) return nullptr;
        auto &value = palaces[static_cast<std::size_t>(palace_number)];
        return value ? &*value : nullptr;
    }
    const PalaceResult *palace(PalaceNumber palace) const noexcept {
        return this->palace(palace_number(palace));
    }
    PalaceResult *palace(PalaceNumber palace) noexcept {
        return this->palace(palace_number(palace));
    }
};

}  // namespace qimen
