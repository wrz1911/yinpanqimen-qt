#include "qimen/engine/chart_engine.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "contract.h"

#include "qimen/constants/names.h"
#include "qimen/format.h"
#include "qimen/time/tyme_bridge.h"
#include "qimen/utf8.h"

namespace qimen {

namespace {

int fly_step(int ju, int i, bool is_yin) QIMEN_PRE(ju >= 1 && ju <= 9) {
    int g = is_yin ? ju - i : ju + i;
    if (g > 9) g -= 9;
    if (g < 1) g += 9;
    return g;
}

int ring_offset(int v) {
    if (v < 1) v += 8;
    if (v > 8) v -= 8;
    return v;
}

std::string first_cp(std::string_view s) { return utf8::first(s); }

std::string second_cp(std::string_view s) { return utf8::slice(s, 1, 1); }

void lay_by_anchor(std::map<int, std::string>& hidden, const std::array<int, 10>& liuyi,
                   int anchor, bool is_yin) {
    for (int i = 1; i < 10; ++i) {
        int g = is_yin ? anchor - i + 1 : anchor + i - 1;
        if (g < 1) g += 9;
        if (g > 9) g -= 9;
        hidden[i] = std::string(names::kHeavenStems[static_cast<std::size_t>(liuyi[static_cast<std::size_t>(g)])]);
    }
}

void lay_fu_yin(std::map<int, std::string>& hidden, int cycle_index, bool is_yin,
                std::string_view tian1) {
    static constexpr std::array<int, 10> liuyi = {0, 4, 5, 6, 7, 8, 9, 3, 2, 1};

    int v6 = cycle_index % 10;
    if (v6 == 0) {
        v6 = liuyi[static_cast<std::size_t>(cycle_index / 10 + 1)];
    }

    int j6 = 1;
    for (; j6 < 10; ++j6) {
        if (v6 == liuyi[static_cast<std::size_t>(j6)]) break;
    }

    v6 = is_yin ? j6 + 4 : j6 - 4;
    lay_by_anchor(hidden, liuyi, v6, is_yin);

    if (hidden[1] == tian1) {
        const std::string gan2 = first_cp(hidden[2]);
        for (j6 = 1; j6 < 10; ++j6) {
            if (gan2 == names::kHeavenStems[static_cast<std::size_t>(liuyi[static_cast<std::size_t>(j6)])]) {
                break;
            }
        }
        v6 = is_yin ? j6 + 4 : j6 - 4;
        lay_by_anchor(hidden, liuyi, v6, is_yin);
    }

    if (!hidden[2].empty() && !hidden[5].empty()) {
        hidden[2] += hidden[5];
    }
    hidden[5].clear();
}

}  // namespace

std::expected<ChartResult, std::string> compute_chart(const ChartRequest& request) {
    const auto ctx_opt = time::resolve_time(request);
    if (!ctx_opt) return std::unexpected(ctx_opt.error());
    const auto& t = *ctx_opt;

    const bool is_ke_pan = request.pan_type == PanType::Ke;

    const int lunar_month = t.lunar_month == 0 ? 12 : t.lunar_month;
    int ke_index = 0;
    int ju = 0;

    if (request.custom_ju > 0) {
        ju = request.custom_ju;
    } else if (is_ke_pan) {
        const int t_min = request.hour % 2 == 0 ? 60 + request.minute : request.minute;
        int ke_g = t.hour_index % 10;
        if (ke_g > 4) ke_g -= 5;
        ke_index = ke_g * 12 + t_min / 10;
        ju = lunar_month + t.lunar_day + (t.hour_index % 12 + 1) +
             (ke_index % 12 + 1) + (t.year_index % 12 + 1);
    } else {
        ju = (t.year_index % 12 + 1) + lunar_month + t.lunar_day + (t.hour_index % 12 + 1);
    }

    if (request.custom_ju == 0) {
        ju %= 9;
        if (ju == 0) ju = 9;
    } else {
        const int t_min = request.hour % 2 == 0 ? 60 + request.minute : request.minute;
        int ke_g = t.hour_index % 10;
        if (ke_g > 4) ke_g -= 5;
        ke_index = ke_g * 12 + t_min / 10;
    }

    const bool is_yin = request.custom_ju > 0
                            ? (request.custom_ju_yinyang.has_value() &&
                                       !request.custom_ju_yinyang->empty()
                                   ? *request.custom_ju_yinyang == "阴"
                                   : request.custom_ju > 9)
                            : t.is_yin;

    std::optional<std::string> ke_pillar;
    if (is_ke_pan) {
        const auto gan = names::kHeavenStems[static_cast<std::size_t>(ke_index % 10)];
        const auto zhi = names::kEarthBranches[static_cast<std::size_t>(ke_index % 12)];
        ke_pillar = std::string("\u3000<font style=\"color:var(--c-po)\">") + std::string(gan) +
                    std::string(zhi) + "</font>";
    }

    ChartResult result;
    result.gongli = t.gongli;
    result.nongli = t.nongli;
    result.yin_yang = is_yin ? "阴" : "阳";
    result.ju_num = ju;
    result.ju_label = std::string(is_yin ? "阴遁" : "阳遁") + std::to_string(ju) + "局";
    result.jieqi = std::string(names::kTerms[static_cast<std::size_t>(t.term_index)]) + "～" +
                   std::string(names::kTerms[static_cast<std::size_t>((t.term_index + 1) % 24)]);
    result.yue_jiang = t.yue_jiang;
    result.is_y = is_yin;
    result.si_zhu.year.gan_zhi = t.year_gz;
    result.si_zhu.month.gan_zhi = t.month_gz;
    result.si_zhu.day.gan_zhi = t.day_gz;
    result.si_zhu.hour.gan_zhi = t.hour_gz;
    result.si_zhu.minute = ke_pillar;

    const int cycle_index = is_ke_pan ? ke_index : t.hour_index;
    const int eff_gan_index = is_ke_pan ? ke_index % 10 : t.hour_index % 10;

    const int xun_index = cycle_index / 10 * 10;
    const int kong_branch1 = (xun_index + 10) % 12;
    const int kong_branch2 = (xun_index + 11) % 12;

    const int ma_branch_index = names::kHorseStart[static_cast<std::size_t>(cycle_index % 4)];
    const std::string ma_branch(names::kEarthBranches[static_cast<std::size_t>(ma_branch_index)]);
    const int ma_palace = names::kBranchToPalaceByIndex[static_cast<std::size_t>(ma_branch_index)];

    std::map<int, std::string> earth;
    int dgg = 0;
    int sgg = 0;
    const int hidden_index = xun_index / 10 % 6 + 4;

    for (int i = 0; i < 9; ++i) {
        const int g = fly_step(ju, i, is_yin);
        const auto gan = names::kSixYiAndThreeQi[static_cast<std::size_t>(i)];
        if (g != 5) earth[g] = std::string(gan);
        if (gan == names::kHeavenStems[static_cast<std::size_t>(hidden_index)]) dgg = g;
        if (gan == names::kHeavenStems[static_cast<std::size_t>(eff_gan_index)]) sgg = g;
    }

    if (sgg == 0) sgg = dgg;

    std::string center_instrument;
    for (int i = 0; i < 9; ++i) {
        if (fly_step(ju, i, is_yin) == 5) {
            center_instrument = std::string(names::kSixYiAndThreeQi[static_cast<std::size_t>(i)]);
            break;
        }
    }

    auto kun_it = earth.find(2);
    if (!center_instrument.empty() && kun_it != earth.end() && !kun_it->second.empty()) {
        kun_it->second = first_cp(kun_it->second) + center_instrument;
    }

    const int zf_ring = names::kPalaceToRingIndex[static_cast<std::size_t>(dgg)];
    const std::string zf_name = dgg == 5
                                    ? "禽"
                                    : std::string(names::kStarAbbr[static_cast<std::size_t>(zf_ring)]);
    const std::string zs_name(names::kGateAbbr[static_cast<std::size_t>(zf_ring)]);

    int mg = is_yin ? dgg - eff_gan_index : eff_gan_index + dgg;
    if (mg < 1) mg += 9;
    if (mg > 9) mg -= 9;

    std::map<int, std::string> star_map;
    std::map<int, std::string> heaven;
    const int v_s = names::kPalaceToRingIndex[static_cast<std::size_t>(sgg)] -
                    names::kPalaceToRingIndex[static_cast<std::size_t>(dgg)];
    for (int i = 1; i < 9; ++i) {
        const int j = ring_offset(i - v_s);
        const int g = names::kRingToPalaceIndex[static_cast<std::size_t>(i)];
        star_map[g] = std::string(names::kStarAbbr[static_cast<std::size_t>(j)]);
        const int src = names::kRingToPalaceIndex[static_cast<std::size_t>(j)];
        auto it = earth.find(src);
        const std::string raw = it == earth.end() ? std::string() : it->second;
        heaven[g] = utf8::count(raw) > 2 ? utf8::slice(raw, 0, 2) : raw;
    }

    std::map<int, std::string> gate_map;
    const int v_m = names::kPalaceToRingIndex[static_cast<std::size_t>(mg)] -
                    names::kPalaceToRingIndex[static_cast<std::size_t>(dgg)];
    for (int i = 1; i < 9; ++i) {
        const int j = ring_offset(i - v_m);
        gate_map[names::kRingToPalaceIndex[static_cast<std::size_t>(i)]] =
            std::string(names::kGateAbbr[static_cast<std::size_t>(j)]);
    }

    std::map<int, std::string> deity_map;
    const int v_sh = names::kPalaceToRingIndex[static_cast<std::size_t>(sgg)] - 1;
    const auto& deity_source = is_yin ? names::kDeityAbbrYin : names::kDeityAbbrYang;
    for (int i = 1; i < 9; ++i) {
        const int j = ring_offset(i - v_sh);
        deity_map[names::kRingToPalaceIndex[static_cast<std::size_t>(i)]] =
            std::string(deity_source[static_cast<std::size_t>(j)]);
    }

    std::map<int, std::string> hidden;
    const int v_a = names::kPalaceToRingIndex[static_cast<std::size_t>(sgg)] -
                    names::kPalaceToRingIndex[static_cast<std::size_t>(mg)];
    for (int i = 1; i < 9; ++i) {
        const int j = ring_offset(i + v_a);
        const int src = names::kRingToPalaceIndex[static_cast<std::size_t>(j)];
        auto it = earth.find(src);
        hidden[names::kRingToPalaceIndex[static_cast<std::size_t>(i)]] =
            it == earth.end() ? std::string() : it->second;
    }
    hidden[5].clear();

    const std::string ag1 = hidden[1];
    const std::string tian1 = first_cp(heaven[1]);
    const std::string di1 = first_cp(earth[1]);
    bool is_fu_all = false;
    if (!ag1.empty() && ag1 == tian1 && ag1 == di1) {
        is_fu_all = true;
        lay_fu_yin(hidden, cycle_index, is_yin, tian1);
    }

    for (int g = 1; g < 10; ++g) {
        if (g == 5) {
            result.pals[g] = std::nullopt;
            continue;
        }

        const std::string tian_gan = heaven.count(g) ? heaven[g] : std::string();
        const std::string di_gan = earth.count(g) ? earth[g] : std::string();

        const std::string tg = first_cp(tian_gan);
        const std::string dg1 = first_cp(di_gan);
        const std::string dg2 = second_cp(di_gan);

        bool tx = false, tm = false, dx = false, dm = false;

        if (!tg.empty() && names::xing_palace_of(tg) == g) {
            if (tg == "庚") tm = true;
            else tx = true;
        }
        if (!dg1.empty() && names::xing_palace_of(dg1) == g) {
            if (dg1 == "庚") dm = true;
            else dx = true;
        }
        if (!tg.empty() && names::mu_palace_of(tg) == g) tm = true;
        if (!dg1.empty() && names::mu_palace_of(dg1) == g) dm = true;
        if (!dg2.empty() && names::mu_palace_of(dg2) == g) dm = true;

        const std::string men = gate_map.count(g) ? gate_map[g] : std::string();
        const bool mp = !men.empty() && names::is_gate_conflict(men, g);

        PalaceResult p;
        p.shen = deity_map.count(g) ? deity_map[g] : std::string();
        p.tian = tian_gan;
        p.di = di_gan;
        p.xing = star_map.count(g) ? star_map[g] : std::string();
        p.men = men;
        p.an_gan = hidden.count(g) ? hidden[g] : std::string();
        p.kong = g == names::kBranchToPalaceByIndex[static_cast<std::size_t>(kong_branch1)] ||
                 g == names::kBranchToPalaceByIndex[static_cast<std::size_t>(kong_branch2)];
        p.ma = g == ma_palace;
        p.tx = tx;
        p.tm = tm;
        p.dx = dx;
        p.dm = dm;
        p.mp = mp;
        result.pals[g] = p;
    }

    const int start_pos = t.hour_branch_index;
    for (int i = 0; i < 12; ++i) {
        const int pos = (start_pos + i) % 12;
        result.tian_men[pos] = std::string(
            names::kMoonGeneralFull[static_cast<std::size_t>((t.yue_jiang_index + i) % 12)]);
        result.di_hu[pos] = std::string(names::kTwelveDuty[static_cast<std::size_t>(i)]);
    }

    result.xs.gz = std::string(names::kHeavenStems[static_cast<std::size_t>(xun_index % 10)]) +
                   std::string(names::kEarthBranches[static_cast<std::size_t>(xun_index % 12)]);
    result.kw.gz =
        std::string(names::kEarthBranches[static_cast<std::size_t>(kong_branch1)]) +
        std::string(names::kEarthBranches[static_cast<std::size_t>(kong_branch2)]);
    result.ma.zhi = ma_branch;
    result.ma.palace = ma_palace;
    const auto marker = names::ma_marker_id(ma_palace);
    result.ma.position_id = marker.empty() ? "ma2" : marker;

    result.zf.name = "天" + zf_name + "星";
    result.zf.short_name = zf_name;
    result.zf.palace = sgg;
    result.zs.name = zs_name + "门";
    result.zs.short_name = zs_name;
    result.zs.palace = mg;

    result.ag_m = hidden;
    result.dgg = dgg;
    result.sgg = sgg;
    result.mg = mg;
    result.is_fu_all = is_fu_all;

    return result;
}

}  // namespace qimen
