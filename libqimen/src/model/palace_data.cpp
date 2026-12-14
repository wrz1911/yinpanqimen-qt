#include "qimen/model/palace_data.h"

#include <string>

#include "qimen/constants/names.h"

namespace qimen {

bool PalaceData::is_gate_po() const noexcept {
    return gate.has_value() && names::is_gate_po(*gate, palace_number);
}

std::string_view PalaceData::trigram() const { return names::palace_trigram(palace_number); }

std::string_view PalaceData::element() const { return names::palace_element(palace_number); }

std::string PalaceData::display_name() const {
    if (palace_number == 5) return "中5";
    return std::string(trigram()) + std::to_string(palace_number);
}

bool PalaceData::has_any_symbol() const noexcept {
    return deity.has_value() || heaven_stem.has_value() || earth_stem.has_value() ||
           star.has_value() || gate.has_value();
}

std::string PalaceData::to_accessible_name() const {
    std::string out = display_name();
    out += "宫";
    if (deity) {
        out += "，";
        out += names::deity_full_name(*deity);
    }
    if (star) {
        out += "，";
        out += names::star_full_name(*star);
    }
    if (gate) {
        out += "，";
        out += names::gate_full_name(*gate);
    }
    if (heaven_stem) {
        out += "，天盘" + *heaven_stem;
    }
    if (earth_stem) {
        out += "，地盘" + *earth_stem;
    }
    if (is_kong) out += "，空亡";
    if (is_ma) out += "，驿马";
    return out;
}

PalaceData PalaceData::empty(int palace_number) {
    PalaceData p;
    p.palace_number = palace_number;
    return p;
}

}  // namespace qimen
