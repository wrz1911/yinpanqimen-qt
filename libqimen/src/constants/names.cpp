#include "qimen/constants/names.h"

#include <algorithm>
#include <array>
#include <string>

#include "qimen/utf8.h"

namespace qimen::names {

namespace {

char32_t cp(std::string_view s) { return utf8::first_cp(s); }

int xing_palace_by_cp(char32_t ch) {
    switch (ch) {
        case U'戊': return 3;
        case U'己': return 2;
        case U'庚': return 8;
        case U'辛': return 9;
        case U'壬': return 4;
        case U'癸': return 4;
        default: return 0;
    }
}

int mu_palace_by_cp(char32_t ch) {
    switch (ch) {
        case U'癸': return 2;
        case U'戊': return 6;
        case U'丙': return 6;
        case U'乙': return 6;
        case U'庚': return 8;
        case U'丁': return 8;
        case U'己': return 8;
        case U'辛': return 4;
        default: return 0;
    }
}

}  // namespace

const std::array<std::string_view, 60>& sixty_jia_zi() {
    static const std::array<std::string, 60> storage = [] {
        std::array<std::string, 60> out{};
        for (std::size_t i = 0; i < out.size(); ++i) {
            out[i].append(kHeavenStems[i % 10]);
            out[i].append(kEarthBranches[i % 12]);
        }
        return out;
    }();
    static const std::array<std::string_view, 60> view = [] {
        std::array<std::string_view, 60> out{};
        for (std::size_t i = 0; i < out.size(); ++i) out[i] = storage[i];
        return out;
    }();
    return view;
}

std::string_view heaven_stem(int index) {
    if (index < 0 || index >= static_cast<int>(kHeavenStems.size())) return {};
    return kHeavenStems[static_cast<std::size_t>(index)];
}

std::string_view earth_branch(int index) {
    if (index < 0 || index >= static_cast<int>(kEarthBranches.size())) return {};
    return kEarthBranches[static_cast<std::size_t>(index)];
}

std::string_view term_name(int index) {
    if (index < 0 || index >= static_cast<int>(kTerms.size())) return {};
    return kTerms[static_cast<std::size_t>(index)];
}

std::string_view lunar_month_name(int month) {
    if (month < 1 || month > 12) return {};
    return kLunarMonthNames[static_cast<std::size_t>(month)];
}

std::string_view lunar_day_name(int day) {
    if (day < 1 || day > 30) return {};
    return kLunarDayNames[static_cast<std::size_t>(day)];
}

int gan_index(std::string_view gan) {
    const auto ch = cp(gan);
    for (std::size_t i = 0; i < kHeavenStems.size(); ++i) {
        if (utf8::first_cp(kHeavenStems[i]) == ch) return static_cast<int>(i);
    }
    return -1;
}

int zhi_index(std::string_view zhi) {
    const auto ch = cp(zhi);
    for (std::size_t i = 0; i < kEarthBranches.size(); ++i) {
        if (utf8::first_cp(kEarthBranches[i]) == ch) return static_cast<int>(i);
    }
    return -1;
}

int palace_of_branch(std::string_view zhi) {
    switch (cp(zhi)) {
        case U'子': return 1;
        case U'丑': return 8;
        case U'寅': return 8;
        case U'卯': return 3;
        case U'辰': return 4;
        case U'巳': return 4;
        case U'午': return 9;
        case U'未': return 2;
        case U'申': return 2;
        case U'酉': return 7;
        case U'戌': return 6;
        case U'亥': return 6;
        default: return 0;
    }
}

int noble_branch_index(std::string_view day_stem, bool is_yang_noble) {
    switch (cp(day_stem)) {
        case U'甲':
        case U'戊':
        case U'庚': return is_yang_noble ? 1 : 7;
        case U'乙':
        case U'己': return is_yang_noble ? 0 : 8;
        case U'丙':
        case U'丁': return is_yang_noble ? 11 : 9;
        case U'辛': return is_yang_noble ? 6 : 2;
        case U'壬':
        case U'癸': return is_yang_noble ? 5 : 3;
        default: return is_yang_noble ? 2 : 8;
    }
}

int lodge_branch_index(std::string_view stem) {
    switch (cp(stem)) {
        case U'甲': return 3;
        case U'乙': return 5;
        case U'丙': return 6;
        case U'戊': return 6;
        case U'丁': return 8;
        case U'己': return 8;
        case U'庚': return 9;
        case U'辛': return 11;
        case U'壬': return 12;
        case U'癸': return 2;
        default: return 3;
    }
}

std::string_view fu_yin_xing_of(std::string_view zhi) {
    switch (cp(zhi)) {
        case U'子': return "卯";
        case U'丑': return "戌";
        case U'寅': return "巳";
        case U'卯': return "子";
        case U'辰': return "戌";
        case U'巳': return "申";
        case U'午': return "子";
        case U'未': return "丑";
        case U'申': return "寅";
        case U'酉': return "卯";
        case U'戌': return "未";
        case U'亥': return "巳";
        default: return zhi;
    }
}

int xing_palace_of(std::string_view gan) { return xing_palace_by_cp(cp(gan)); }
int mu_palace_of(std::string_view gan) { return mu_palace_by_cp(cp(gan)); }

std::string_view palace_trigram(int palace) {
    switch (palace) {
        case 1: return "坎";
        case 2: return "坤";
        case 3: return "震";
        case 4: return "巽";
        case 6: return "乾";
        case 7: return "兑";
        case 8: return "艮";
        case 9: return "离";
        default: return {};
    }
}

std::string_view palace_element(int palace) {
    switch (palace) {
        case 1: return "水";
        case 2: return "土";
        case 3: return "木";
        case 4: return "木";
        case 5: return "土";
        case 6: return "金";
        case 7: return "金";
        case 8: return "土";
        case 9: return "火";
        default: return {};
    }
}

std::pair<int, int> palace_grid_position(int palace) {
    switch (palace) {
        case 4: return {0, 0};
        case 9: return {0, 1};
        case 2: return {0, 2};
        case 3: return {1, 0};
        case 5: return {1, 1};
        case 7: return {1, 2};
        case 8: return {2, 0};
        case 1: return {2, 1};
        case 6: return {2, 2};
        default: return {-1, -1};
    }
}

int xian_tian_palace(int palace) {
    switch (palace) {
        case 1: return 2;
        case 2: return 4;
        case 3: return 9;
        case 4: return 7;
        case 6: return 8;
        case 7: return 1;
        case 8: return 3;
        case 9: return 6;
        default: return 0;
    }
}

int hou_tian_palace(int palace) {
    switch (palace) {
        case 1: return 7;
        case 2: return 1;
        case 3: return 8;
        case 4: return 2;
        case 6: return 9;
        case 7: return 4;
        case 8: return 6;
        case 9: return 3;
        default: return 0;
    }
}

std::string_view deity_full_name(std::string_view abbr) {
    const auto ch = cp(abbr);
    switch (ch) {
        case U'符': return "值符";
        case U'蛇': return "螣蛇";
        case U'阴': return "太阴";
        case U'六': return "六合";
        case U'白': return "白虎";
        case U'玄': return "玄武";
        case U'地': return "九地";
        case U'天': return "九天";
        default: return abbr;
    }
}

std::string_view gate_full_name(std::string_view abbr) {
    const auto ch = cp(abbr);
    switch (ch) {
        case U'休': return "休门";
        case U'生': return "生门";
        case U'伤': return "伤门";
        case U'杜': return "杜门";
        case U'景': return "景门";
        case U'死': return "死门";
        case U'惊': return "惊门";
        case U'开': return "开门";
        default: return abbr;
    }
}

std::string_view star_full_name(std::string_view abbr) {
    const auto ch = cp(abbr);
    switch (ch) {
        case U'蓬': return "天蓬";
        case U'任': return "天任";
        case U'冲': return "天冲";
        case U'辅': return "天辅";
        case U'英': return "天英";
        case U'芮': return "天芮";
        case U'柱': return "天柱";
        case U'心': return "天心";
        default: return abbr;
    }
}

std::string_view ten_god_abbr(std::string_view full) {
    if (full == "比肩") return "比";
    if (full == "劫财") return "劫";
    if (full == "食神") return "食";
    if (full == "伤官") return "伤";
    if (full == "偏财") return "才";
    if (full == "正财") return "财";
    if (full == "七杀") return "杀";
    if (full == "正官") return "官";
    if (full == "偏印") return "枭";
    if (full == "正印") return "印";
    return full;
}

std::string ten_god_full(std::string_view abbr) {
    for (std::string_view full : kTenGodsFull) {
        if (full == abbr || ten_god_abbr(full) == abbr) {
            return std::string(full);
        }
    }
    return std::string(abbr);
}

bool is_gate_po(std::string_view gate, int palace) {
    const auto ch = cp(gate);
    switch (ch) {
        case U'休': return palace == 9;
        case U'生': return palace == 1;
        case U'伤':
        case U'杜': return palace == 2 || palace == 8;
        case U'景': return palace == 7 || palace == 6;
        case U'死': return palace == 1;
        case U'惊':
        case U'开': return palace == 3 || palace == 4;
        default: return false;
    }
}

bool is_gate_conflict(std::string_view gate, int palace) {
    const auto ch = cp(gate);
    switch (ch) {
        case U'休': return palace == 1;
        case U'生':
        case U'伤':
        case U'杜': return palace == 8 || palace == 3 || palace == 4;
        case U'景':
        case U'死':
        case U'惊':
        case U'开': return palace == 9 || palace == 2 || palace == 7 || palace == 6;
        default: return false;
    }
}

std::string ma_marker_id(int palace) {
    switch (palace) {
        case 4: return "ma1";
        case 9: return "ma2";
        case 2: return "ma2";
        case 3: return "ma3";
        case 7: return "ma4";
        case 8: return "ma3";
        case 1: return "ma4";
        case 6: return "ma4";
        default: return {};
    }
}

int kong_marker_id(int palace) {
    switch (palace) {
        case 4: return 4;
        case 9: return 5;
        case 2: return 6;
        case 3: return 3;
        case 7: return 7;
        case 8: return 2;
        case 1: return 1;
        case 6: return 8;
        default: return 0;
    }
}

}  // namespace qimen::names
