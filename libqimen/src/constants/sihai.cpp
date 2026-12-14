#include "qimen/constants/sihai.h"

#include "qimen/utf8.h"

namespace qimen::sihai {

namespace {

bool is_xing(int palace, char32_t ch) {
    switch (ch) {
        case U'戊': return palace == 3;
        case U'己': return palace == 2;
        case U'庚': return palace == 8;
        case U'辛': return palace == 9;
        case U'壬': return palace == 4;
        case U'癸': return palace == 4;
        default: return false;
    }
}

bool is_mu(int palace, char32_t ch) {
    switch (palace) {
        case 2: return ch == U'癸';
        case 6: return ch == U'戊' || ch == U'丙' || ch == U'乙';
        case 8: return ch == U'庚' || ch == U'丁' || ch == U'己';
        case 4: return ch == U'辛' || ch == U'壬';
        default: return false;
    }
}

bool is_xing_mu(int palace, char32_t ch) {
    return (palace == 8 && ch == U'庚') || (palace == 4 && ch == U'壬');
}

SiHai combine(bool xing, bool mu) {
    if (xing && mu) return SiHai::XingMu;
    if (xing) return SiHai::Xing;
    if (mu) return SiHai::Mu;
    return SiHai::None;
}

}  // namespace

SiHai for_palace_stem(int palace, std::string_view stem) noexcept {
    const auto ch = utf8::first_cp(stem);
    if (ch == U'\0') return SiHai::None;

    const bool xm = is_xing_mu(palace, ch);
    return combine(is_xing(palace, ch) || xm, is_mu(palace, ch) || xm);
}

SiHai for_hidden_stem(int palace, std::string_view stem) noexcept {
    const auto ch = utf8::first_cp(stem);
    if (ch == U'\0') return SiHai::None;
    return combine(is_xing(palace, ch), is_mu(palace, ch));
}

}  // namespace qimen::sihai
