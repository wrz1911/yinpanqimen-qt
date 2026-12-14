// 阴盘奇门遁甲 · libqimen
// 命理奇门（九宫 + 八字 + 大运组合层）
/// @file mingli.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

// 命理组合入口。PillarSlot 固定年/月/日/时顺序；失败返回 std::expected。

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>

#include "qimen/engine/bazi.h"
#include "qimen/model/chart_result.h"

namespace qimen {

struct MingLiRequest {
    int year = 2000;
    int month = 1;
    int day = 1;
    int hour = 0;
    int minute = 0;
    std::string gender = "男";
    std::string name = "未知";
    int now_year = 2026;
};

/// 四柱槽位；数组顺序固定为年、月、日、时。
enum class PillarSlot : std::uint8_t {
    Year = 0,
    Month = 1,
    Day = 2,
    Hour = 3,
};

inline constexpr std::size_t pillar_slot_index(PillarSlot slot) noexcept {
    return static_cast<std::size_t>(slot);
}

struct MingLiResult {
    std::optional<ChartResult> qr;
    std::optional<BaZiDaYunResult> bz;
    std::optional<BaziChart> bz_full;
    /// 四柱，顺序固定：[0]=年、[1]=月、[2]=日、[3]=时。
    std::array<std::string, 4> si_zhu{};
    /// 按强类型槽位读取四柱；数组长度固定 4，不会越界。
    const std::string& pillar(PillarSlot slot) const noexcept {
        return si_zhu[pillar_slot_index(slot)];
    }
    std::string& pillar(PillarSlot slot) noexcept {
        return si_zhu[pillar_slot_index(slot)];
    }
    std::string gender;
    std::string sheng_xiao;
    std::string name;
    /// 四柱旬空，顺序与 si_zhu 一致。
    std::array<std::string, 4> kong{};
    const std::string& kong_of(PillarSlot slot) const noexcept {
        return kong[pillar_slot_index(slot)];
    }
    std::string yue_jiang;
    std::string ju_label;
    std::string ring_kind = "none";
    int yun_idx = 0;
};

/// 计算命理组合盘（奇门九宫 + 八字 + 大运）。
///
/// @param request 出生时间、性别、当前年份。
/// @return 成功返回 MingLiResult；时间/八字失败返回错误。
/// @note `si_zhu`/`kong` 的槽位固定为年/月/日/时。
std::expected<MingLiResult, std::string> compute_mingli(const MingLiRequest& request);

/// 六十甲子某一柱的旬空（两位地支）。
std::string xun_kong_of(std::string_view gz);

}  // namespace qimen
