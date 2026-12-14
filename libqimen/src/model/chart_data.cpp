#include "qimen/model/chart_data.h"

#include <string>

#include "qimen/constants/names.h"

namespace qimen {

ChartData::ChartData() : palaces(create_empty_palaces()) {}

std::array<PalaceData, 9> ChartData::create_empty_palaces() {
    std::array<PalaceData, 9> out{};
    for (int i = 0; i < 9; ++i) {
        out[static_cast<std::size_t>(i)] = PalaceData::empty(i + 1);
    }
    return out;
}

std::string ChartData::ju_label() const {
    if (yin_yang.empty() || ju_number <= 0) return {};
    return yin_yang + "遁" + std::to_string(ju_number) + "局";
}

const PalaceData& ChartData::operator[](int palace_number) const {
    static const PalaceData empty = PalaceData::empty(0);
    if (palace_number < 1 || palace_number > 9) return empty;
    return palaces[static_cast<std::size_t>(palace_number - 1)];
}

PalaceData& ChartData::operator[](int palace_number) {
    if (palace_number < 1 || palace_number > 9) {
        static PalaceData fallback;
        return fallback;
    }
    return palaces[static_cast<std::size_t>(palace_number - 1)];
}

std::string ChartData::pillars_text() const {
    std::string out;
    for (std::size_t i = 0; i < pillars.size(); ++i) {
        if (i > 0) out += " ";
        out += pillars[i];
    }
    return out;
}

std::string ChartData::to_accessible_summary() const {
    return std::string(pan_type_full_name(pan_type)) + "，" + solar_text + "，" + ju_label() +
           "，旬首" + xun_shou + "，值符" + zhi_fu + "，值使" + zhi_shi;
}

}  // namespace qimen
