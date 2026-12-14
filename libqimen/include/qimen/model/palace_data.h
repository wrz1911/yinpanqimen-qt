// 阴盘奇门遁甲 · libqimen
// 界面契约：单个宫位
/// @file palace_data.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "qimen/types.h"

namespace qimen {

struct PalaceData {
    int palace_number = 0;  ///< 传统宫号 1–9

    std::optional<std::string> deity;        ///< 八神简称
    std::optional<std::string> heaven_stem;  ///< 天盘干（1–2 字）
    std::optional<std::string> earth_stem;   ///< 地盘干（1–2 字）
    std::optional<std::string> star;         ///< 九星简称
    std::optional<std::string> gate;         ///< 八门简称
    std::optional<std::string> hidden_stem;  ///< 暗干

    std::optional<std::string> four_corner_word;  // 四维字（玄女）
    std::optional<std::string> human_deity;       // 人八神
    std::optional<std::string> earth_deity;       // 地八神

    bool is_kong = false;  ///< 是否空亡
    bool is_ma = false;  ///< 是否驿马

    SiHai heaven_state = SiHai::None;  ///< 天盘干四害
    SiHai heaven_state2 = SiHai::None;  ///< 天盘第二干四害
    SiHai earth_state = SiHai::None;  ///< 地盘干四害
    SiHai earth_state2 = SiHai::None;  ///< 地盘第二干四害

    std::optional<std::string> heaven_life_stage;  ///< 天盘干十二长生
    std::optional<std::string> earth_life_stage;  ///< 地盘干十二长生

    bool is_center() const noexcept { return palace_number == 5; }
    bool is_gate_po() const noexcept;
    std::string_view trigram() const;
    std::string_view element() const;
    std::string display_name() const;
    bool has_any_symbol() const noexcept;
    std::string to_accessible_name() const;

    static PalaceData empty(int palace_number);
};

}  // namespace qimen
