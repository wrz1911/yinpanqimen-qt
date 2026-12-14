#include "qimen/constants/changsheng.h"

#include <array>
#include <string>

#include "qimen/utf8.h"

namespace qimen::changsheng {

namespace {

// 列顺序：巽4、离9、坤2、震3、兑7、艮8、坎1、乾6
using Row = std::array<std::string_view, 8>;
using Table = std::array<Row, 10>;

constexpr Table kTable = {{
    {"衰病", "死", "墓绝", "帝旺", "胎", "临冠", "沐浴", "养长"},  // 甲
    {"沐冠", "生", "胎养", "临", "绝", "旺衰", "病", "死墓"},      // 乙
    {"冠临", "旺", "衰病", "沐", "死", "养生", "胎", "墓绝"},      // 丙
    {"旺衰", "临", "沐冠", "病", "生", "死墓", "绝", "胎养"},      // 丁
    {"冠临", "旺", "衰病", "沐", "死", "养生", "胎", "墓绝"},      // 戊
    {"旺衰", "临", "沐冠", "病", "生", "死墓", "绝", "胎养"},      // 己
    {"养生", "沐", "冠临", "胎", "旺", "墓绝", "死", "衰病"},      // 庚
    {"死墓", "病", "旺衰", "绝", "临", "胎养", "生", "沐冠"},      // 辛
    {"墓绝", "胎", "养生", "死", "沐", "衰病", "旺", "冠临"},      // 壬
    {"胎养", "绝", "死墓", "生", "病", "沐冠", "临", "旺衰"},      // 癸
}};

int palace_index(int palace) {
    switch (palace) {
        case 4: return 0;
        case 9: return 1;
        case 2: return 2;
        case 3: return 3;
        case 7: return 4;
        case 8: return 5;
        case 1: return 6;
        case 6: return 7;
        default: return -1;
    }
}

int stem_index(char32_t ch) {
    switch (ch) {
        case U'甲': return 0;
        case U'乙': return 1;
        case U'丙': return 2;
        case U'丁': return 3;
        case U'戊': return 4;
        case U'己': return 5;
        case U'庚': return 6;
        case U'辛': return 7;
        case U'壬': return 8;
        case U'癸': return 9;
        default: return -1;
    }
}

}  // namespace

std::string_view for_palace(int palace, std::string_view stem) {
    const int pi = palace_index(palace);
    const int si = stem_index(utf8::first_cp(stem));
    if (pi < 0 || si < 0) return {};
    return kTable[static_cast<std::size_t>(si)][static_cast<std::size_t>(pi)];
}

std::string for_stem(int palace, std::string_view stem) {
    if (stem.empty()) return {};
    std::string result;
    // Rebu 只处理前两个字；多数宫只有一个干，寄宫时才是两字。
    const std::size_t n = std::min<std::size_t>(2, utf8::count(stem));
    for (std::size_t i = 0; i < n; ++i) {
        const auto part = for_palace(palace, utf8::at_str(stem, i));
        if (part.empty()) continue;
        if (!result.empty()) result += "、";
        result += part;
    }
    return result;
}

}  // namespace qimen::changsheng
