#include "qimen/engine/chuanren.h"

#include <array>
#include <charconv>
#include <cmath>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "qimen/constants/names.h"
#include "qimen/engine/chart_engine.h"
#include "qimen/time/tyme_bridge.h"
#include "qimen/utf8.h"

namespace qimen {

namespace {

std::string gz(const time::ChuanRenContext& t) {
    return t.year_gz + " " + t.month_gz + " " + t.day_gz + " " + t.hour_gz;
}

bool parse_zi_ju(const std::string& value, ChuanRenCustomJu& out) {
    if (value.size() < 2 || value == "自动") return false;
    out.yin_yang = utf8::first(value);
    const std::string rest = utf8::slice(value, 1);
    int n = 0;
    const auto res = std::from_chars(rest.data(), rest.data() + rest.size(), n);
    if (res.ec != std::errc{} || n < 1 || n > 9) return false;
    out.number = n;
    return out.yin_yang == "阴" || out.yin_yang == "阳";
}

std::string first_or(std::string_view s, std::string_view fallback) {
    return s.empty() ? std::string(fallback) : utf8::first(s);
}

std::string second_or(std::string_view s, std::string_view fallback) {
    return utf8::count(s) < 2 ? std::string(fallback) : utf8::at_str(s, 1);
}

}  // namespace

std::expected<ChuanRenResult, std::string> compute_chuanren(const ChuanRenRequest& request) {
    ChartRequest chart_request;
    chart_request.year = request.year;
    chart_request.month = request.month;
    chart_request.day = request.day;
    chart_request.hour = request.hour;
    chart_request.minute = request.minute;
    const auto t = time::resolve_chuanren_time(chart_request);
    if (!t) return std::unexpected(t.error());

    int h_i = t->hour_index;
    const std::string& ri_gan = t->day_stem;
    const std::string& ri_zhi = t->day_branch;
    int shi_z = t->hour_branch_index;

    std::string ke_gz_str;
    int ke_g = 0;
    int ke_z = 0;

    if (request.shi_ke == "刻家") {
        const int t_min = request.hour % 2 == 0 ? 60 + request.minute : request.minute;
        int ke_g2 = t->hour_index % 10;
        if (ke_g2 > 4) ke_g2 -= 5;
        const int c_min = (ke_g2 * 12 + t_min / 10) % 60;
        ke_g = c_min % 10;
        ke_z = c_min % 12;
        ke_gz_str = std::string(names::kHeavenStems[static_cast<std::size_t>(ke_g)]) +
                    std::string(names::kEarthBranches[static_cast<std::size_t>(ke_z)]);
        shi_z = ke_z;
        h_i = c_min;
    }

    ChuanRenCustomJu custom;
    const bool has_custom = parse_zi_ju(request.zi_ju, custom);

    // 1. 月将
    const int ti = (t->term_index % 24 + 24) % 24;
    const int yj_idx = names::kTermToMoonGeneral[static_cast<std::size_t>(ti)];
    const std::string yj_name{names::kMoonGeneralFull[static_cast<std::size_t>(yj_idx)]};
    const std::string yj_zhi{names::kEarthBranches[static_cast<std::size_t>(yj_idx)]};

    // 2. 天盘十二支：月将加时支顺排
    const int yj_pos = names::zhi_index(yj_zhi);
    const int offset = yj_pos - shi_z;
    std::array<std::optional<std::string>, 13> tp;
    for (int i = 0; i < 12; ++i) {
        int pos = offset + i + 1;
        if (pos < 1) pos += 12;
        if (pos > 12) pos -= 12;
        tp[static_cast<std::size_t>(i + 1)] =
            std::string(names::kEarthBranches[static_cast<std::size_t>(pos - 1)]);
    }

    // 3. 贵人
    const std::string ys_gan = first_or(request.yong_shen.value_or(""), ri_gan);
    const int gr_zhi_idx = names::noble_branch_index(ys_gan, request.gui_ren != "阴贵");
    const std::string gr_zhi{names::kEarthBranches[static_cast<std::size_t>(gr_zhi_idx)]};
    int gr_tp_pos = -1;
    for (int i = 1; i <= 12; ++i) {
        if (tp[static_cast<std::size_t>(i)] && *tp[static_cast<std::size_t>(i)] == gr_zhi) {
            gr_tp_pos = i;
            break;
        }
    }

    // 4. 十二天将
    const bool sun = (gr_tp_pos >= 1 && gr_tp_pos <= 5) || gr_tp_pos == 12;
    std::array<std::optional<std::string>, 13> tjs;
    std::map<std::string, std::string> tjs2;
    std::map<std::string, std::string> tjs_char;
    for (int i = 1; i <= 12; ++i) {
        int di = i - gr_tp_pos;
        if (!sun) di = -di;
        if (di < 0) di += 12;
        const std::string value{names::kHeavenGeneralAbbr[static_cast<std::size_t>(di)]};
        tjs[static_cast<std::size_t>(i)] = value;
        if (tp[static_cast<std::size_t>(i)]) {
            tjs2[*tp[static_cast<std::size_t>(i)]] = value;
            tjs_char[*tp[static_cast<std::size_t>(i)]] = value;
        }
    }

    // 5. 天干分布
    const std::string ys_gan_char = first_or(request.yong_shen.value_or(""), ri_gan);
    const std::string ys_zhi_char = second_or(request.yong_shen.value_or(""), ri_zhi);
    const int gz_cha = names::gan_index(ys_gan_char) - names::zhi_index(ys_zhi_char);
    constexpr std::string_view gan_wheel = "甲乙丙丁戊己庚辛壬癸甲乙";
    std::array<std::optional<std::string>, 13> tgs;
    std::map<std::string, std::string> tgs2;
    for (int i = 1; i <= 12; ++i) {
        const int branch_idx = tp[static_cast<std::size_t>(i)]
                                   ? names::zhi_index(*tp[static_cast<std::size_t>(i)])
                                   : -1;
        int gi = gz_cha + branch_idx + 1;
        if (gi > 12) gi -= 12;
        else if (gi < 1) gi += 12;
        const std::string value = utf8::at_str(gan_wheel, static_cast<std::size_t>(gi - 1));
        tgs[static_cast<std::size_t>(i)] = value;
        if (tp[static_cast<std::size_t>(i)]) tgs2[*tp[static_cast<std::size_t>(i)]] = value;
    }

    // 6. 空亡
    const int kw_diff =
        ((names::zhi_index(ys_zhi_char) - names::gan_index(ys_gan_char)) % 12 + 12) % 12;
    std::pair<std::string, std::string> kw_pair{"子", "丑"};
    switch (kw_diff) {
        case 0: kw_pair = {"戌", "亥"}; break;
        case 2: kw_pair = {"子", "丑"}; break;
        case 4: kw_pair = {"寅", "卯"}; break;
        case 6: kw_pair = {"辰", "巳"}; break;
        case 8: kw_pair = {"午", "未"}; break;
        case 10: kw_pair = {"申", "酉"}; break;
        default: break;
    }
    std::map<std::string, bool> kw{{kw_pair.first, true}, {kw_pair.second, true}};

    // 7. 建除
    std::map<std::string, std::string> duty_map;
    for (int i = 0; i < 12; ++i) {
        const int dp = (shi_z + i) % 12;
        duty_map[std::string(names::kEarthBranches[static_cast<std::size_t>(dp)])] =
            std::string(names::kTwelveDuty[static_cast<std::size_t>(i)]);
    }

    // 8. 天干三传
    std::array<std::string, 5> tgsz;
    tgsz[1] = ys_gan_char;
    const int jg = names::lodge_branch_index(ys_gan_char);
    if (tp[static_cast<std::size_t>(jg)]) tgsz[2] = *tp[static_cast<std::size_t>(jg)];
    const int zt1 = names::zhi_index(tgsz[2]) + 1;
    if (zt1 >= 1 && zt1 <= 12 && tp[static_cast<std::size_t>(zt1)]) tgsz[3] = *tp[static_cast<std::size_t>(zt1)];
    const int zt2 = names::zhi_index(tgsz[3]) + 1;
    if (zt2 >= 1 && zt2 <= 12 && tp[static_cast<std::size_t>(zt2)]) tgsz[4] = *tp[static_cast<std::size_t>(zt2)];

    // 9. 地支三传
    std::array<std::string, 5> dzsz;
    dzsz[1] = ys_zhi_char;
    const int a1 = names::zhi_index(dzsz[1]) + 1;
    if (a1 >= 1 && a1 <= 12 && tp[static_cast<std::size_t>(a1)]) dzsz[2] = *tp[static_cast<std::size_t>(a1)];
    const int a2 = names::zhi_index(dzsz[2]) + 1;
    if (a2 >= 1 && a2 <= 12 && tp[static_cast<std::size_t>(a2)]) dzsz[3] = *tp[static_cast<std::size_t>(a2)];
    const int a3 = names::zhi_index(dzsz[3]) + 1;
    if (a3 >= 1 && a3 <= 12 && tp[static_cast<std::size_t>(a3)]) dzsz[4] = *tp[static_cast<std::size_t>(a3)];

    // 10. 伏吟刑冲
    const bool is_fu_yin = yj_zhi == names::kEarthBranches[static_cast<std::size_t>(shi_z)];
    if (is_fu_yin) {
        const std::string v3{names::fu_yin_xing_of(tgsz[2])};
        tgsz[3] = v3;
        tgsz[4] = std::string(names::fu_yin_xing_of(v3));
        const std::string d3{names::fu_yin_xing_of(dzsz[2])};
        dzsz[3] = d3;
        dzsz[4] = std::string(names::fu_yin_xing_of(d3));
    }

    // 11. 时运命
    ShiYunMing sm;
    sm.shi = std::string(names::kEarthBranches[static_cast<std::size_t>(shi_z)]);
    sm.yun = yj_zhi;
    sm.ming = request.nian_ming.value_or(sm.shi);

    // 12. 盘头
    const int xs_idx_h = h_i / 10 * 10;
    const std::string kong_wang =
        std::string(names::kEarthBranches[static_cast<std::size_t>((xs_idx_h + 10) % 12)]) +
        std::string(names::kEarthBranches[static_cast<std::size_t>((xs_idx_h + 11) % 12)]);
    const std::string ma_xing{
        names::kEarthBranches[static_cast<std::size_t>(names::kHorseStart[static_cast<std::size_t>(h_i % 4)])]};

    ChartRequest qr_req;
    qr_req.year = request.year;
    qr_req.month = request.month;
    qr_req.day = request.day;
    qr_req.hour = request.hour;
    qr_req.minute = request.minute;
    qr_req.pan_type = request.shi_ke == "刻家" ? PanType::Ke : PanType::Shi;
    qr_req.custom_ju = has_custom ? custom.number : 0;
    if (has_custom) qr_req.custom_ju_yinyang = custom.yin_yang;

    const auto qr = compute_chart(qr_req);
    if (!qr) return std::unexpected(qr.error());

    const bool yin = qr->yin_yang == "阴";
    const int ju_num = qr->ju_num;
    const std::string ju_label = qr->ju_label;

    constexpr std::string_view gan9 = "戊己庚辛壬癸丁丙乙";
    std::map<int, std::string> ju_map;
    for (int i = 0; i < 9; ++i) {
        int g = yin ? ju_num - i : ju_num + i;
        if (g > 9) g -= 9;
        if (g < 1) g += 9;
        ju_map[g] = utf8::at_str(gan9, static_cast<std::size_t>(i));
    }

    const std::string hidden_gan = utf8::at_str("戊己庚辛壬癸", static_cast<std::size_t>(xs_idx_h / 10 % 6));
    const std::string xun_shou =
        std::string("甲") + std::string(names::kEarthBranches[static_cast<std::size_t>(xs_idx_h % 12)]) +
        hidden_gan;

    int dg_gong = 0;
    for (int g = 1; g <= 9; ++g) {
        if (ju_map[g] == hidden_gan) {
            dg_gong = g;
            break;
        }
    }

    constexpr std::string_view xn2 = " 蓬任冲辅英芮柱心";
    constexpr std::string_view mn2 = " 休生伤杜景死惊开";
    constexpr std::array<int, 10> fz2 = {0, 1, 6, 3, 4, 6, 8, 7, 2, 5};

    std::string zf_val;
    std::string zs_val;
    if (dg_gong == 5) {
        zf_val = "天禽星";
        zs_val = "死门";
    } else {
        const int zf_i = dg_gong == 0 ? 1 : fz2[static_cast<std::size_t>(dg_gong)];
        zf_val = std::string("天") + utf8::at_str(xn2, static_cast<std::size_t>(zf_i)) + "星";
        zs_val = utf8::at_str(mn2, static_cast<std::size_t>(zf_i)) + "门";
    }

    ChuanRenResult result;
    result.gongli = t->gongli;
    result.nongli = t->nongli;
    result.sizhu = gz(*t);
    if (!ke_gz_str.empty()) result.sizhu += " " + ke_gz_str;
    result.jieqi = t->jieqi_short;
    result.ju_label = ju_label;
    result.zhi_fu = zf_val;
    result.zhi_shi = zs_val;
    result.xun_shou = xun_shou;
    result.kong_wang = kong_wang;
    result.ma_xing = ma_xing;
    result.ri_gz = t->day_gz;
    result.yue_jiang = MoonGeneralInfo{yj_idx, yj_name, yj_zhi};
    result.tian_pan = tp;
    result.tian_gans = tgs;
    result.tian_gans_map = tgs2;
    result.gui_ren = NobleInfo{gr_zhi, gr_tp_pos, sun};
    result.tian_jiangs = tjs;
    result.tian_jiangs_map = tjs2;
    result.tian_jiangs_char = tjs_char;
    result.kong_wang_map = kw;
    result.duty_map = duty_map;
    result.shi_zhi = shi_z;
    result.shi_zhi_name = std::string(names::kEarthBranches[static_cast<std::size_t>(shi_z)]);
    result.shi_ke = request.shi_ke;
    result.ke_gz_str = ke_gz_str;
    result.tgsz = tgsz;
    result.dzsz = dzsz;
    result.is_fu_yin = is_fu_yin;
    result.shi_yun_ming = sm;
    if (has_custom) result.custom_ju = custom;
    return result;
}

}  // namespace qimen
