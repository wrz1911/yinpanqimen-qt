#include "qimen/constants/wuxing.h"


namespace qimen::wuxing {

std::string_view si_hai_resource_suffix(SiHai si_hai) noexcept {
    switch (si_hai) {
        case SiHai::Xing: return "Xing";
        case SiHai::Mu: return "Mu";
        case SiHai::XingMu: return "XingMu";
        case SiHai::Po: return "Po";
        case SiHai::Kong: return "Kong";
        case SiHai::Ma: return "Ma";
        case SiHai::None: return "Kong";
    }
    return "Kong";
}

std::string_view si_hai_display_name(SiHai si_hai) noexcept {
    switch (si_hai) {
        case SiHai::Xing: return "击刑";
        case SiHai::Mu: return "入墓";
        case SiHai::XingMu: return "刑+墓";
        case SiHai::Po: return "门迫";
        case SiHai::Kong: return "空亡";
        case SiHai::Ma: return "驿马";
        case SiHai::None: return "";
    }
    return "";
}

}  // namespace qimen::wuxing
