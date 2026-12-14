#include "qimen/engine/shanxiang.h"

#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "qimen/constants/names.h"
#include "qimen/utf8.h"

namespace qimen {

namespace {

int ring_offset(int v) {
    if (v < 1) v += 8;
    if (v > 8) v -= 8;
    return v;
}

int fold_nine(int g) {
    if (g < 1) g += 9;
    if (g > 9) g -= 9;
    return g;
}

int fold_sixty(int v) { return ((v % 60) + 60) % 60; }

std::string first_of(std::string_view s) { return utf8::first(s); }

void lay_by_anchor(std::map<int, std::string>& an_gan, int anchor, bool is_yin) {
    for (int i = 1; i < 10; ++i) {
        const int g = fold_nine(is_yin ? anchor - i + 1 : anchor + i - 1);
        an_gan[i] = std::string(names::kLiuYi[static_cast<std::size_t>(g)]);
    }
}

void lay_fu_yin_shanxiang(std::map<int, std::string>& an_gan, int hcyl, bool is_yin,
                          const std::map<int, std::string>& tian_gan) {
    std::string ch;
    if (hcyl % 10 == 0) {
        ch = std::string(names::kLiuYi[static_cast<std::size_t>(hcyl / 10 + 1)]);
    } else {
        ch = std::string(names::kHeavenStems[static_cast<std::size_t>(hcyl % 10)]);
    }

    int vj = 1;
    for (int k = 1; k < 10; ++k) {
        if (names::kLiuYi[static_cast<std::size_t>(k)] == ch) {
            vj = k;
            break;
        }
    }

    int v2 = is_yin ? vj + 4 : vj - 4;
    lay_by_anchor(an_gan, v2, is_yin);

    const auto it1 = an_gan.find(1);
    const auto t1 = tian_gan.find(1);
    if (it1 != an_gan.end() && t1 != tian_gan.end() && it1->second == t1->second) {
        const auto it2 = an_gan.find(2);
        const std::string gan = it2 != an_gan.end() ? first_of(it2->second) : std::string();
        for (vj = 1; vj < 10; ++vj) {
            if (names::kLiuYi[static_cast<std::size_t>(vj)] == gan) break;
        }
        v2 = is_yin ? vj + 4 : vj - 4;
        lay_by_anchor(an_gan, v2, is_yin);
    }

    const auto g2 = an_gan.find(2);
    const auto g5 = an_gan.find(5);
    if (g2 != an_gan.end() && g5 != an_gan.end() && !g2->second.empty() && !g5->second.empty()) {
        an_gan[2] = first_of(g2->second) + first_of(g5->second);
    }
    an_gan[5].clear();
}

ShanXiangItem compute_one(int sx_deg, int sx_year, int offset) {
    const int deg = ((sx_deg + offset) % 360 + 360) % 360;

    const int duu = deg % 360 / 5;
    const int du = duu / 3;
    const int t = names::kMountainJu[static_cast<std::size_t>(du)];
    const int tj = t < 0 ? t + 9 : t + 8;

    int sx_ju = 0;
    bool sx_is_yin = false;
    if (tj < 9) {
        sx_ju = 9 - tj;
        sx_is_yin = true;
    } else {
        sx_ju = tj - 8;
        sx_is_yin = false;
    }

    const int v = duu % 3;
    sx_ju += sx_is_yin ? v * 3 : 9 - v * 3;
    if (sx_ju > 9) sx_ju -= 9;

    const int deg_start = deg / 5 * 5;
    const int deg_end = deg_start + 4;

    const int c_y = fold_sixty(sx_year - 1864);
    int h_gan = c_y % 10;
    if (h_gan > 4) h_gan -= 5;

    const int h_cyl = h_gan * 12 + names::kMountainBranchIndex[static_cast<std::size_t>(du)];
    const int jiang = (13 - c_y % 12) % 12;
    const bool is_yin = sx_is_yin;

    const int xun_shou = h_cyl / 10 * 10;
    const int xun_kong1 = (xun_shou + 10) % 12;
    const int xun_kong2 = (xun_shou + 11) % 12;
    const int ma_zhi_index = names::kHorseStart[static_cast<std::size_t>(h_cyl % 4)];

    const int dg = xun_shou / 10 + 1;
    std::map<int, std::string> di_gan;
    int dgg = 0;
    int sgg = 0;

    for (int i = 0; i < 9; ++i) {
        const int g = fold_nine(is_yin ? sx_ju - i : sx_ju + i);
        di_gan[g] = std::string(names::kSixYiAndThreeQi[static_cast<std::size_t>(i)]);

        if (i + 1 == dg) dgg = g;
        if (names::kSixYiAndThreeQi[static_cast<std::size_t>(i)] ==
            names::kHeavenStems[static_cast<std::size_t>(h_cyl % 10)]) {
            sgg = g;
        }
    }
    if (sgg == 0) sgg = dgg;

    const auto c5 = di_gan.find(5);
    const auto c2 = di_gan.find(2);
    if (c5 != di_gan.end() && c2 != di_gan.end() && !c5->second.empty() && !c2->second.empty()) {
        c2->second = c2->second + c5->second;
    }

    const std::string zhi_fu =
        dgg == 5 ? "禽"
                 : std::string(names::kStarAbbr[static_cast<std::size_t>(
                       names::kPalaceToRingIndex[static_cast<std::size_t>(dgg)])]);
    const std::string zhi_shi{std::string(names::kGateAbbr[static_cast<std::size_t>(
        names::kPalaceToRingIndex[static_cast<std::size_t>(dgg)])])};

    int mgg = is_yin ? dgg - h_cyl % 10 : h_cyl % 10 + dgg;
    mgg = fold_nine(mgg);

    std::map<int, std::string> xin_pan;
    std::map<int, std::string> tian_gan;
    const int v1 = names::kPalaceToRingIndex[static_cast<std::size_t>(sgg)] -
                   names::kPalaceToRingIndex[static_cast<std::size_t>(dgg)];
    for (int j = 1; j <= 8; ++j) {
        const int k = ring_offset(j - v1);
        const int g = names::kRingToPalaceIndex[static_cast<std::size_t>(j)];
        xin_pan[g] = std::string(names::kStarAbbr[static_cast<std::size_t>(k)]);
        const int src = names::kRingToPalaceIndex[static_cast<std::size_t>(k)];
        const auto it = di_gan.find(src);
        tian_gan[g] = it == di_gan.end() ? std::string() : it->second;
    }

    std::map<int, std::string> men_pan;
    const int v2 = names::kPalaceToRingIndex[static_cast<std::size_t>(mgg)] -
                   names::kPalaceToRingIndex[static_cast<std::size_t>(dgg)];
    for (int j = 1; j <= 8; ++j) {
        const int k = ring_offset(j - v2);
        men_pan[names::kRingToPalaceIndex[static_cast<std::size_t>(j)]] =
            std::string(names::kGateAbbr[static_cast<std::size_t>(k)]);
    }

    std::map<int, std::string> shen_pan;
    const int v3 = names::kPalaceToRingIndex[static_cast<std::size_t>(sgg)] - 1;
    const auto& deity_source = is_yin ? names::kDeityAbbrYin : names::kDeityAbbrYang;
    for (int j = 1; j <= 8; ++j) {
        const int k = ring_offset(j - v3);
        shen_pan[names::kRingToPalaceIndex[static_cast<std::size_t>(j)]] =
            std::string(deity_source[static_cast<std::size_t>(k)]);
    }

    std::map<int, std::string> an_gan;
    const int v4 = names::kPalaceToRingIndex[static_cast<std::size_t>(sgg)] -
                   names::kPalaceToRingIndex[static_cast<std::size_t>(mgg)];
    for (int j = 1; j <= 8; ++j) {
        const int k = ring_offset(j + v4);
        const int src = names::kRingToPalaceIndex[static_cast<std::size_t>(k)];
        const auto it = di_gan.find(src);
        an_gan[names::kRingToPalaceIndex[static_cast<std::size_t>(j)]] =
            it == di_gan.end() ? std::string() : it->second;
    }

    const auto an1 = an_gan.find(1);
    const auto t1 = tian_gan.find(1);
    const auto di1 = di_gan.find(1);
    const bool is_fu_yin = an1 != an_gan.end() && t1 != tian_gan.end() && di1 != di_gan.end() &&
                           an1->second == t1->second && an1->second == di1->second;
    if (is_fu_yin) lay_fu_yin_shanxiang(an_gan, h_cyl, is_yin, tian_gan);

    ShanXiangItem item;
    item.deg = deg;
    item.deg_start = deg_start;
    item.deg_end = deg_end;

    for (int g = 1; g <= 9; ++g) {
        if (g == 5) continue;
        const std::string shen = shen_pan.count(g) ? shen_pan[g] : std::string();
        const std::string tian = tian_gan.count(g) ? tian_gan[g] : std::string();
        const std::string di = di_gan.count(g) ? di_gan[g] : std::string();
        const std::string xing = xin_pan.count(g) ? xin_pan[g] : std::string();
        const std::string men = men_pan.count(g) ? men_pan[g] : std::string();

        ShanXiangPalace p;
        p.shen = shen;
        p.tian = tian;
        p.di = di;
        p.xing = xing;
        p.men = men;
        p.an_gan = an_gan.count(g) ? an_gan[g] : std::string();
        p.is_men_po = false;
        item.pals_t["gong" + std::to_string(g)] = p;

        item.exp[g] = ShanXiangExpect{shen, tian, di, xing, men};
    }

    item.xun_shou_gz = std::string(names::kHeavenStems[0]) +
                       std::string(names::kEarthBranches[static_cast<std::size_t>(xun_shou % 12)]);
    item.kong_wang_str = std::string(names::kEarthBranches[static_cast<std::size_t>(xun_kong1)]) +
                         std::string(names::kEarthBranches[static_cast<std::size_t>(xun_kong2)]);
    item.ma_str = std::string(names::kEarthBranches[static_cast<std::size_t>(ma_zhi_index)]);

    const int kong_palace1 =
        names::palace_of_branch(names::kEarthBranches[static_cast<std::size_t>(xun_kong1)]);
    const int kong_palace2 =
        names::palace_of_branch(names::kEarthBranches[static_cast<std::size_t>(xun_kong2)]);
    item.kong_gongs_t[std::to_string(kong_palace1)] = true;
    item.kong_gongs_t[std::to_string(kong_palace2)] = true;

    item.ma_gong = names::palace_of_branch(item.ma_str);
    item.ma_pos_id = names::ma_marker_id(item.ma_gong);
    item.zhi_fu = zhi_fu;
    item.zhi_shi = zhi_shi;

    const int du_sub = deg % 360 / 5 / 3;
    const int h_cyl_sub = 2 * 12 + names::kMountainBranchIndex[static_cast<std::size_t>(du_sub)];
    const int v_sub = jiang - h_cyl_sub % 12;
    const int sha_branch = names::kMountainSha[static_cast<std::size_t>(du_sub)];
    const int sha_offset = ((sha_branch - v_sub) % 12 + 12) % 12;
    item.sx_hq = std::string(names::kEarthBranches[static_cast<std::size_t>(sha_branch)]) +
                 std::to_string(names::kBranchToPalaceByIndex[static_cast<std::size_t>(sha_offset)]);

    item.sx_year_gan =
        std::string(names::kHeavenStems[static_cast<std::size_t>(fold_sixty(sx_year - 4) % 10)]);
    item.sx_year_zhi =
        std::string(names::kEarthBranches[static_cast<std::size_t>(fold_sixty(sx_year - 4) % 12)]);
    item.sx_shi_zhu = std::string(names::kHeavenStems[static_cast<std::size_t>(c_y % 10)]) +
                      std::string(names::kEarthBranches[static_cast<std::size_t>(c_y % 12)]) + " " +
                      std::string(names::kHeavenStems[static_cast<std::size_t>(h_cyl % 10)]) +
                      std::string(names::kEarthBranches[static_cast<std::size_t>(h_cyl % 12)]);
    item.sx_shi_zhu_parts = {std::string(names::kHeavenStems[static_cast<std::size_t>(c_y % 10)]) +
                                 std::string(names::kEarthBranches[static_cast<std::size_t>(c_y % 12)]),
                             std::string(names::kHeavenStems[static_cast<std::size_t>(h_cyl % 10)]) +
                                 std::string(names::kEarthBranches[static_cast<std::size_t>(h_cyl % 12)])};
    item.ju_label = std::string(sx_is_yin ? "阴遁" : "阳遁") + std::to_string(sx_ju) + "局";
    item.sx_name = std::string(names::kTwentyFourMountains[static_cast<std::size_t>(deg / 15)]);

    return item;
}

}  // namespace

std::vector<ShanXiangItem> compute_shanxiang(int degree, int year) {
    std::vector<ShanXiangItem> items;
    items.reserve(13);
    for (int offset = -30; offset <= 30; offset += 5) {
        items.push_back(compute_one(degree, year, offset));
    }
    return items;
}

}  // namespace qimen
