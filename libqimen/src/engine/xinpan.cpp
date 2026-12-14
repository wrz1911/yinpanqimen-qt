#include "qimen/engine/xinpan.h"

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "qimen/constants/names.h"
#include "qimen/constants/sihai.h"
#include "qimen/model/chart_data.h"
#include "qimen/utf8.h"

namespace qimen {

namespace {

constexpr std::array<std::string_view, 9> kGan = {"戊", "己", "庚", "辛", "壬",
                                                   "癸", "丁", "丙", "乙"};
constexpr std::array<std::string_view, 8> kGods = {"符", "蛇", "阴", "六",
                                                    "白", "玄", "地", "天"};
constexpr std::array<int, 8> kShunGod = {1, 8, 3, 4, 9, 2, 7, 6};
constexpr std::array<int, 8> kNiGod = {1, 6, 7, 2, 9, 4, 3, 8};
constexpr std::array<int, 8> kStarGateOrder = {1, 8, 3, 4, 9, 2, 7, 6};
constexpr std::array<int, 8> kBagua = {1, 8, 3, 4, 9, 2, 7, 6};
constexpr std::array<int, 8> kEightPalaces = {1, 2, 3, 4, 6, 7, 8, 9};

std::string_view base_star(int gong) {
    switch (gong) {
        case 1: return "蓬";
        case 8: return "任";
        case 3: return "冲";
        case 4: return "辅";
        case 9: return "英";
        case 2: return "芮";
        case 7: return "柱";
        case 6: return "心";
        default: return "";
    }
}

std::string_view base_gate(int gong) {
    switch (gong) {
        case 1: return "休";
        case 8: return "生";
        case 3: return "伤";
        case 4: return "杜";
        case 9: return "景";
        case 2: return "死";
        case 7: return "惊";
        case 6: return "开";
        default: return "";
    }
}

std::string_view orig_gate(int gong) {
    switch (gong) {
        case 1: return "休";
        case 2: return "死";
        case 3: return "伤";
        case 4: return "杜";
        case 6: return "开";
        case 7: return "惊";
        case 8: return "生";
        case 9: return "景";
        default: return "";
    }
}

template <typename Arr>
int index_of(const Arr& arr, const std::string& value) {
    for (std::size_t i = 0; i < arr.size(); ++i) {
        if (std::string_view(arr[i]) == std::string_view(value)) return static_cast<int>(i);
    }
    return -1;
}

int palace_index(const std::array<int, 8>& arr, int value) {
    for (std::size_t i = 0; i < arr.size(); ++i) {
        if (arr[i] == value) return static_cast<int>(i);
    }
    return -1;
}

std::string first(const std::string& s) { return utf8::first(s); }
std::string second(const std::string& s) { return utf8::at_str(s, 1); }
bool contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

std::array<std::string, 9> build_an_gan(const XinPanFillInput& input, bool is_yin,
                                        const std::array<std::string, 10>& di_map,
                                        const std::array<std::string, 10>& men_map, int dgg) {
    std::array<std::string, 9> result{};
    if (input.si_zhu.size() < 4 || input.si_zhu[3].empty()) return result;

    const std::string& shi_zhu = input.si_zhu[3];
    const std::string shi_gan = first(shi_zhu);
    std::string an_gan_start;
    if (shi_gan == "甲") {
        const std::string zhi = second(shi_zhu);
        if (zhi == "子") an_gan_start = "戊";
        else if (zhi == "戌") an_gan_start = "己";
        else if (zhi == "申") an_gan_start = "庚";
        else if (zhi == "午") an_gan_start = "辛";
        else if (zhi == "辰") an_gan_start = "壬";
        else if (zhi == "寅") an_gan_start = "癸";
    } else {
        an_gan_start = shi_gan;
    }
    if (an_gan_start.empty()) return result;

    // 值使门取“旬首仪宫”的原始门；中宫按坤二环位取门。
    if (dgg < 1 || dgg > 9) return result;
    const std::string zhi_shi_men(orig_gate(dgg == 5 ? 2 : dgg));
    int zhi_shi_gong = 0;
    for (int g : kEightPalaces) {
        if (men_map[static_cast<std::size_t>(g)] == zhi_shi_men) {
            zhi_shi_gong = g;
            break;
        }
    }

    int src_gong = 0;
    for (int g : kEightPalaces) {
        if (src_gong == 0 && contains(di_map[static_cast<std::size_t>(g)], an_gan_start)) {
            src_gong = g;
        }
    }
    if (src_gong == 5) src_gong = is_yin ? 2 : 8;
    if (src_gong == 0 || zhi_shi_gong == 0) return result;

    int src_bw = palace_index(kBagua, src_gong);
    int dst_bw = palace_index(kBagua, zhi_shi_gong);
    if (src_bw < 0) src_bw = 0;
    if (dst_bw < 0) dst_bw = 0;
    for (int ti = 0; ti < 8; ++ti) {
        const int dst_gong = kBagua[static_cast<std::size_t>(ti)];
        const int bw = (src_bw + ti - dst_bw + 8) % 8;
        result[static_cast<std::size_t>(dst_gong - 1)] =
            di_map[static_cast<std::size_t>(kBagua[static_cast<std::size_t>(bw)])];
    }
    return result;
}

}  // namespace

std::array<int, 9> xinpan_build_fly_order(int ju_gong, bool is_yin) {
    std::array<int, 9> order{};
    int pos = ju_gong;
    for (int i = 0; i < 9; ++i) {
        order[static_cast<std::size_t>(i)] = pos;
        pos = is_yin ? (pos == 1 ? 9 : pos - 1) : (pos == 9 ? 1 : pos + 1);
    }
    return order;
}

std::pair<std::string, std::string> xinpan_kun2_options(bool is_yin) {
    const auto fw2 = xinpan_build_fly_order(2, is_yin);
    const auto fw5 = xinpan_build_fly_order(5, is_yin);
    std::string ji2, kun5;
    for (int i = 0; i < 9; ++i) {
        if (fw2[static_cast<std::size_t>(i)] == 5) ji2 = std::string(kGan[static_cast<std::size_t>(i)]);
        if (fw5[static_cast<std::size_t>(i)] == 2) kun5 = std::string(kGan[static_cast<std::size_t>(i)]);
    }
    return {"戊" + ji2, kun5 + "戊"};
}

XinPanFillResult compute_xinpan_fill(const XinPanFillInput& input) {
    XinPanFillResult result;
    if (!input.anchor.can_anchor()) {
        result.error = "锚点宫需要同时有「地盘干」「天盘干」「八神」才能推算。";
        return result;
    }

    const int anchor_gong = std::clamp(input.anchor_palace, 1, 9);
    const bool is_yin = input.is_yin;
    const std::string di_gan = first(input.anchor.earth_stem);
    const int di_idx = index_of(kGan, di_gan);
    if (di_idx < 0) {
        result.error = "「" + di_gan + "」不是三奇六仪中的字，无法反推局数。";
        return result;
    }

    int ju_gong = is_yin ? (di_idx + anchor_gong) % 9 : (anchor_gong - di_idx + 9) % 9;
    if (ju_gong == 0) ju_gong = 9;
    if (ju_gong < 1 || ju_gong > 9) ju_gong = anchor_gong;
    result.ju_gong = ju_gong;

    const auto fw = xinpan_build_fly_order(ju_gong, is_yin);
    std::array<std::string, 10> di_map{};
    std::string zhong_gan;
    for (int fi = 0; fi < 9; ++fi) {
        const int gong = fw[static_cast<std::size_t>(fi)];
        if (gong == 5) {
            zhong_gan = std::string(kGan[static_cast<std::size_t>(fi)]);
        } else {
            di_map[static_cast<std::size_t>(gong)] = std::string(kGan[static_cast<std::size_t>(fi)]);
        }
    }
    if (!zhong_gan.empty() && !di_map[2].empty()) di_map[2] += zhong_gan;

    const auto& god_order = is_yin ? kNiGod : kShunGod;
    int god_idx = index_of(kGods, input.anchor.deity);
    if (god_idx < 0) god_idx = 0;
    int god_anchor_idx = palace_index(god_order, anchor_gong);
    if (god_anchor_idx < 0) god_anchor_idx = 0;
    const int god_offset = god_idx - god_anchor_idx;
    std::array<std::string, 10> god_map{};
    for (int gi = 0; gi < 8; ++gi) {
        god_map[static_cast<std::size_t>(god_order[static_cast<std::size_t>(gi)])] =
            std::string(kGods[static_cast<std::size_t>((gi + god_offset + 8) % 8)]);
    }

    // 由时柱求旬首仪，再在已推得的地盘上定位 dgg。
    int xun_head_dgg = 0;
    if (input.si_zhu.size() >= 4) {
        const auto& jiazi = names::sixty_jia_zi();
        int hour_idx = -1;
        for (std::size_t i = 0; i < jiazi.size(); ++i) {
            if (jiazi[i] == input.si_zhu[3]) {
                hour_idx = static_cast<int>(i);
                break;
            }
        }
        if (hour_idx >= 0) {
            const int xun_index = hour_idx / 10 * 10;
            const int hidden_index = xun_index / 10 % 6 + 4;
            const std::string head_gan(names::kHeavenStems[static_cast<std::size_t>(hidden_index)]);
            if (head_gan == zhong_gan) {
                xun_head_dgg = 5;
            } else {
                for (int g : kEightPalaces) {
                    if (contains(di_map[static_cast<std::size_t>(g)], head_gan)) {
                        xun_head_dgg = g;
                        break;
                    }
                }
            }
        }
    }
    std::array<std::string, 8> star_seq;
    std::array<std::string, 8> men_seq;
    for (int i = 0; i < 8; ++i) {
        star_seq[static_cast<std::size_t>(i)] = std::string(base_star(kStarGateOrder[static_cast<std::size_t>(i)]));
        men_seq[static_cast<std::size_t>(i)] = std::string(base_gate(kStarGateOrder[static_cast<std::size_t>(i)]));
    }
    int anchor_sm_idx = palace_index(kStarGateOrder, anchor_gong);
    if (anchor_sm_idx < 0) anchor_sm_idx = 0;
    int star_idx = index_of(star_seq, input.anchor.star);
    if (star_idx < 0) star_idx = 0;
    int men_idx = index_of(men_seq, input.anchor.gate);
    if (men_idx < 0) men_idx = star_idx;
    const int star_offset = star_idx - anchor_sm_idx;
    const int men_offset = men_idx - anchor_sm_idx;
    std::array<std::string, 10> star_map{};
    std::array<std::string, 10> men_map{};
    for (int si = 0; si < 8; ++si) {
        const int gong = kStarGateOrder[static_cast<std::size_t>(si)];
        star_map[static_cast<std::size_t>(gong)] =
            star_seq[static_cast<std::size_t>((si + star_offset + 8) % 8)];
        men_map[static_cast<std::size_t>(gong)] =
            men_seq[static_cast<std::size_t>((si + men_offset + 8) % 8)];
    }

    const std::string tian_gan = first(input.anchor.heaven_stem);
    int src_gong = 0;
    for (int g : kEightPalaces) {
        if (src_gong == 0 && contains(di_map[static_cast<std::size_t>(g)], tian_gan)) {
            src_gong = g;
        }
    }
    if (src_gong == 0 || src_gong == 5) src_gong = anchor_gong;

    const bool local_fu_yin = !input.anchor.heaven_stem.empty() &&
                              !input.anchor.earth_stem.empty() &&
                              first(input.anchor.heaven_stem) == first(input.anchor.earth_stem);
    std::array<std::string, 10> tian_map{};
    if (local_fu_yin) {
        for (int g : kBagua) tian_map[static_cast<std::size_t>(g)] = di_map[static_cast<std::size_t>(g)];
    } else {
        int src_bw = palace_index(kBagua, src_gong);
        int dst_bw = palace_index(kBagua, anchor_gong);
        if (src_bw < 0) src_bw = 0;
        if (dst_bw < 0) dst_bw = 0;
        for (int ti = 0; ti < 8; ++ti) {
            const int dst_gong = kBagua[static_cast<std::size_t>(ti)];
            const int bw = (src_bw + ti - dst_bw + 8) % 8;
            tian_map[static_cast<std::size_t>(dst_gong)] =
                di_map[static_cast<std::size_t>(kBagua[static_cast<std::size_t>(bw)])];
        }
    }

    for (int g : kEightPalaces) {
        XinPanCell cell;
        if (g == anchor_gong) {
            cell.deity = input.anchor.deity;
            cell.star = input.anchor.star;
            cell.gate = input.anchor.gate;
            const std::string tian_text = tian_map[static_cast<std::size_t>(g)];
            cell.heaven_stem = !tian_text.empty() ? first(tian_text) : input.anchor.heaven_stem;
            cell.heaven_stem2 = !input.anchor.heaven_stem2.empty()
                                    ? input.anchor.heaven_stem2
                                    : second(tian_text);
            const std::string di_text = di_map[static_cast<std::size_t>(g)];
            cell.earth_stem = !di_text.empty() ? first(di_text) : input.anchor.earth_stem;
            cell.earth_stem2 = !input.anchor.earth_stem2.empty()
                                   ? input.anchor.earth_stem2
                                   : second(di_text);
        } else {
            cell.deity = god_map[static_cast<std::size_t>(g)];
            const std::string tian_text = tian_map[static_cast<std::size_t>(g)];
            cell.heaven_stem = first(tian_text);
            cell.heaven_stem2 = second(tian_text);
            const std::string di_text = di_map[static_cast<std::size_t>(g)];
            cell.earth_stem = first(di_text);
            cell.earth_stem2 = second(di_text);
            cell.star = star_map[static_cast<std::size_t>(g)];
            cell.gate = men_map[static_cast<std::size_t>(g)];
        }
        result.cells[static_cast<std::size_t>(g - 1)] = cell;
    }

    result.an_gan = build_an_gan(input, is_yin, di_map, men_map, xun_head_dgg);
    return result;
}

namespace {

void apply_cell_fields(PalaceData& palace, int palace_number, const XinPanCell& cell) {
    palace.palace_number = palace_number;
    palace.deity = cell.deity.empty() ? std::nullopt
                                      : std::optional<std::string>(cell.deity);
    palace.heaven_stem = cell.heaven_text().empty()
                              ? std::nullopt
                              : std::optional<std::string>(cell.heaven_text());
    palace.earth_stem = cell.earth_text().empty()
                             ? std::nullopt
                             : std::optional<std::string>(cell.earth_text());
    palace.star = cell.star.empty() ? std::nullopt : std::optional<std::string>(cell.star);
    palace.gate = cell.gate.empty() ? std::nullopt : std::optional<std::string>(cell.gate);
    palace.heaven_state = sihai::for_palace_stem(palace_number, cell.heaven_text());
    palace.heaven_state2 =
        sihai::for_palace_stem(palace_number, utf8::at_str(cell.heaven_text(), 1));
    palace.earth_state = sihai::for_palace_stem(palace_number, cell.earth_text());
    palace.earth_state2 =
        sihai::for_palace_stem(palace_number, utf8::at_str(cell.earth_text(), 1));
}

}  // namespace

bool apply_xinpan_fill(ChartData& chart, const XinPanFillResult& fill) {
    if (!fill.error.empty()) return false;
    for (int g = 1; g <= 9; ++g) {
        PalaceData& palace = chart[g];
        apply_cell_fields(palace, g, fill.cells[static_cast<std::size_t>(g - 1)]);
        palace.hidden_stem = fill.an_gan[static_cast<std::size_t>(g - 1)].empty()
                                 ? std::nullopt
                                 : std::optional<std::string>(
                                       fill.an_gan[static_cast<std::size_t>(g - 1)]);
        chart.hidden_stems[static_cast<std::size_t>(g - 1)] =
            fill.an_gan[static_cast<std::size_t>(g - 1)];
    }
    return true;
}

bool apply_xinpan_cell(ChartData& chart, int palace_number, const XinPanCell& cell) {
    if (palace_number < 1 || palace_number > 9 || palace_number == 5) return false;
    apply_cell_fields(chart[palace_number], palace_number, cell);
    return true;
}

}  // namespace qimen
