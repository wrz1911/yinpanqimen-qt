#include "qimen/constants/tianmendihu.h"

#include "qimen/constants/names.h"
#include "qimen/utf8.h"

namespace qimen::tianmendihu {

namespace {

int position_of(std::string_view zhi) {
    const auto ch = utf8::first_cp(zhi);
    switch (ch) {
        case U'子': return 1;
        case U'丑': return 2;
        case U'寅': return 3;
        case U'卯': return 4;
        case U'辰': return 5;
        case U'巳': return 6;
        case U'午': return 7;
        case U'未': return 8;
        case U'申': return 9;
        case U'酉': return 10;
        case U'戌': return 11;
        case U'亥': return 12;
        default: return 1;
    }
}

int branch_index(std::string_view zhi) {
    const int index = names::zhi_index(zhi);
    return index < 0 ? 0 : index;
}

}  // namespace

std::array<Seat, 12> compute(std::string_view shi_zhi, std::string_view yue_jiang) {
    const int shi_position = position_of(shi_zhi);
    const int moon_index = branch_index(yue_jiang);

    std::array<Seat, 12> result{};
    for (int seat = 1; seat <= 12; ++seat) {
        const int offset = ((seat - shi_position) % 12 + 12) % 12;
        auto& out = result[static_cast<std::size_t>(seat - 1)];
        out.moon_general = std::string(
            names::kMoonGeneralFull[static_cast<std::size_t>((moon_index + offset) % 12)]);
        out.duty = std::string(names::kTwelveDuty[static_cast<std::size_t>(offset)]);
    }
    return result;
}

}  // namespace qimen::tianmendihu
