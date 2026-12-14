#include "qimen/constants/wuxing.h"

#include "qimen/utf8.h"

namespace qimen::wuxing {

WuXing of(char32_t ch) noexcept {
    // 天干地支本气
    if (ch == U'甲' || ch == U'乙' || ch == U'寅' || ch == U'卯') return WuXing::Wood;
    if (ch == U'丙' || ch == U'丁' || ch == U'巳' || ch == U'午') return WuXing::Fire;
    if (ch == U'戊' || ch == U'己' || ch == U'辰' || ch == U'戌' || ch == U'丑' ||
        ch == U'未')
        return WuXing::Earth;
    if (ch == U'庚' || ch == U'辛' || ch == U'申' || ch == U'酉') return WuXing::Metal;
    if (ch == U'壬' || ch == U'癸' || ch == U'子' || ch == U'亥') return WuXing::Water;

    // 八神 / 天将 / 建除的固定配色
    switch (ch) {
        case U'六':
        case U'青':
        case U'建':
        case U'除':
            return WuXing::Wood;
        case U'腾':
        case U'蛇':
        case U'朱':
        case U'平':
        case U'定':
            return WuXing::Fire;
        case U'贵':
        case U'勾':
        case U'空':
        case U'常':
        case U'满':
        case U'执':
        case U'成':
        case U'闭':
            return WuXing::Earth;
        case U'白':
        case U'阴':
        case U'破':
        case U'危':
            return WuXing::Metal;
        case U'玄':
        case U'后':
        case U'收':
        case U'开':
            return WuXing::Water;
        default:
            break;
    }

    return WuXing::None;
}

WuXing of_first(std::string_view text) noexcept {
    if (text.empty()) return WuXing::None;
    return of(utf8::first_cp(text));
}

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
