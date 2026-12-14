#include "qimen/engine/auxiliary.h"

#include <array>
#include <string>

#include "qimen/constants/bashen.h"
#include "qimen/constants/names.h"
#include "qimen/utf8.h"

namespace qimen::auxiliary {

namespace {

template <typename Predicate>
int find_palace(const ChartData& chart, Predicate predicate) {
    for (int palace = 1; palace <= 9; ++palace) {
        if (predicate(chart[palace])) return palace;
    }
    return 0;
}

std::array<std::string, 9> to_array(const std::array<std::string, 10>& map) {
    std::array<std::string, 9> out{};
    for (int i = 1; i <= 9; ++i) out[static_cast<std::size_t>(i - 1)] = map[static_cast<std::size_t>(i)];
    return out;
}

std::string hour_branch(const ChartData& chart) {
    if (chart.pillars.size() < 4) return {};
    return utf8::slice(chart.pillars[3], 1, 1);
}

std::string first_char(const std::optional<std::string>& text) {
    return text ? utf8::first(*text) : std::string();
}

}  // namespace

std::array<std::string, 9> earth_deities(const ChartData& chart) {
    const bool is_yin = chart.yin_yang == "阴";

    const int zhi_fu_palace =
        find_palace(chart, [](const PalaceData& p) { return p.deity && *p.deity == "符"; });
    if (zhi_fu_palace == 0) return {};

    const std::string tian_gan = first_char(chart[zhi_fu_palace].heaven_stem);
    if (tian_gan.empty()) return {};

    const int start_palace = find_palace(chart, [&](const PalaceData& p) {
        return p.earth_stem && p.earth_stem->find(tian_gan) != std::string::npos;
    });

    if (start_palace == 0) return {};
    return to_array(bashen::lay(start_palace, is_yin));
}

std::array<std::string, 9> human_deities(const ChartData& chart) {
    const bool is_yin = chart.yin_yang == "阴";
    if (chart.zhi_shi.empty()) return {};

    const std::string abbr = utf8::first(chart.zhi_shi);
    const int start_palace = find_palace(chart, [&](const PalaceData& p) {
        if (!p.gate) return false;
        return *p.gate == chart.zhi_shi || utf8::first(*p.gate) == abbr;
    });

    if (start_palace == 0) return {};
    return to_array(bashen::lay(start_palace, is_yin));
}

std::array<std::string, 12> xuan_nv_ring(const ChartData& chart) {
    std::array<std::string, 12> result{};

    const std::string hz = hour_branch(chart);
    const int branch_index = names::zhi_index(hz);
    if (branch_index < 0) return result;

    const int start = names::kSixHarmony[static_cast<std::size_t>(branch_index)];
    const int step = chart.yin_yang == "阴" ? -1 : 1;

    for (int i = 0; i < 12; ++i) {
        const int slot = ((start + step * i) % 12 + 12) % 12;
        result[static_cast<std::size_t>(slot)] =
            std::string(names::kXuanNvTwelveWords[static_cast<std::size_t>(i)]);
    }
    return result;
}

std::array<std::string, 9> xuan_nv_corners(const ChartData& chart) {
    std::array<std::string, 9> result{};

    const int chong_palace = find_palace(chart, [](const PalaceData& p) {
        return p.star && utf8::first(*p.star) == "冲";
    });
    if (chong_palace == 0) return result;

    int start_branch = -1;
    for (int i = 0; i < 12; ++i) {
        if (names::kBranchToPalaceByIndex[static_cast<std::size_t>(i)] == chong_palace) {
            start_branch = i;
            break;
        }
    }
    if (start_branch < 0) return result;

    const int step = chart.yin_yang == "阴" ? -1 : 1;
    int word_index = 0;

    for (int i = 0; i < 24 && word_index < static_cast<int>(names::kXuanNvFourWords.size()); ++i) {
        const int branch = ((start_branch + step * i) % 12 + 12) % 12;
        const int palace = names::kBranchToPalaceByIndex[static_cast<std::size_t>(branch)];

        bool is_corner = false;
        for (int corner : names::kFourCornerPalaces) {
            if (corner == palace) {
                is_corner = true;
                break;
            }
        }
        if (!is_corner || !result[static_cast<std::size_t>(palace - 1)].empty()) continue;

        result[static_cast<std::size_t>(palace - 1)] =
            std::string(names::kXuanNvFourWords[static_cast<std::size_t>(word_index++)]);
    }
    return result;
}

}  // namespace qimen::auxiliary
