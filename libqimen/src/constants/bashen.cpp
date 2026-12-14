#include "qimen/constants/bashen.h"

#include "qimen/constants/names.h"

namespace qimen::bashen {

std::array<std::string, 10> lay(int start_palace, bool is_yin) {
    std::array<std::string, 10> map{};

    if (start_palace == 5) start_palace = 2;
    if (start_palace < 1 || start_palace > 8) return map;

    const auto& source = is_yin ? names::kDeityAbbrYin : names::kDeityAbbrYang;
    const int shift = names::kPalaceToRingIndex[static_cast<std::size_t>(start_palace)] - 1;

    for (int i = 1; i <= 8; ++i) {
        int j = i - shift;
        if (j < 1) j += 8;
        if (j > 8) j -= 8;
        map[static_cast<std::size_t>(names::kRingToPalaceIndex[static_cast<std::size_t>(i)])] =
            std::string(source[static_cast<std::size_t>(j)]);
    }

    return map;
}

}  // namespace qimen::bashen
