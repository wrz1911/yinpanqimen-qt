#include "qimen/engine/bazi.h"

#include <utility>

#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "qimen/constants/names.h"
#include "qimen/constants/wuxing.h"
#include "qimen/engine/shensha.h"
#include "qimen/time/bazi_bridge.h"
#include "qimen/utf8.h"

namespace qimen {

namespace {

BaziPillar to_pillar(const time::RawBaziPillar& src) {
    BaziPillar p;
    p.gz = src.gz;
    p.gan = src.gan;
    p.zhi = src.zhi;
    p.shi_shen = src.shi_shen;
    for (const auto& c : src.cang) p.cang.push_back({c.gan, c.shen});
    p.na_yin = src.na_yin;
    p.di_shi = src.di_shi;
    p.zi_zuo = src.zi_zuo;
    p.kong = src.kong;
    return p;
}

std::pair<std::string, std::string> split_gz(std::string_view gz) {
    return {utf8::first(gz), utf8::at_str(gz, 1)};
}

std::string next_gz(std::string_view gz, int step) {
    const auto [g, z] = split_gz(gz);
    const int gi = (names::gan_index(g) + step + 10) % 10;
    const int zi = (names::zhi_index(z) + step + 12) % 12;
    return std::string(names::kHeavenStems[static_cast<std::size_t>(gi)]) +
           std::string(names::kEarthBranches[static_cast<std::size_t>(zi)]);
}

std::string wx_span(std::string_view text) {
    std::string out;
    for (std::size_t i = 0; i < utf8::count(text); ++i) {
        const std::string ch = utf8::at_str(text, i);
        const auto wx = wuxing::of_first(ch);
        const char* key = nullptr;
        switch (wx) {
            case WuXing::Wood: key = "mu"; break;
            case WuXing::Fire: key = "huo"; break;
            case WuXing::Earth: key = "tu"; break;
            case WuXing::Metal: key = "jin"; break;
            case WuXing::Water: key = "shui"; break;
            default: break;
        }
        if (key == nullptr) {
            out += ch;
        } else {
            out += "<span class=\"wx-";
            out += key;
            out += "\">";
            out += ch;
            out += "</span>";
        }
    }
    return out;
}

// 日干 → 目标天干的十神简称（与 tyme 的 TenStar 同口径）。
std::string ten_god_of(int day_index, std::string_view target_gan) {
    const int target = names::gan_index(target_gan);
    if (day_index < 0 || target < 0) return {};
    const auto wx = [](int i) {
        switch (i) {
            case 0:
            case 1: return 0;  // 木
            case 2:
            case 3: return 1;  // 火
            case 4:
            case 5: return 2;  // 土
            case 6:
            case 7: return 3;  // 金
            default: return 4; // 水
        }
    };
    const int dw = wx(day_index);
    const int tw = wx(target);
    const bool same = (day_index % 2) == (target % 2);
    if (dw == tw) return same ? "比" : "劫";
    if ((dw + 1) % 5 == tw) return same ? "食" : "伤";
    if ((tw + 1) % 5 == dw) return same ? "枭" : "印";
    if ((dw + 2) % 5 == tw) return same ? "才" : "财";
    return same ? "杀" : "官";
}

}  // namespace

std::expected<BaziChart, std::string> compute_bazi(const BaZiRequest& request) {
    const auto raw = time::compute_bazi_raw(request.year, request.month, request.day, request.hour,
                                            request.minute, request.gender, request.name,
                                            request.now_year);
    if (!raw) return std::unexpected(raw.error());

    BaziChart out;
    out.name = raw->name;
    out.gender = raw->gender;
    out.zodiac = raw->zodiac;
    out.sy = raw->sy;
    out.sm = raw->sm;
    out.sd = raw->sd;
    out.sh = raw->sh;
    out.smin = raw->smin;
    out.date_text = raw->date_text;
    out.jie_qi = raw->jie_qi;
    for (const auto& p : raw->pillars) out.pillars.push_back(to_pillar(p));
    out.zao = raw->zao;
    out.tai_yuan = raw->tai_yuan;
    out.tai_yuan_na_yin = raw->tai_yuan_na_yin;
    out.ming_gong = raw->ming_gong;
    out.ming_gong_na_yin = raw->ming_gong_na_yin;
    out.shen_gong = raw->shen_gong;
    out.shen_gong_na_yin = raw->shen_gong_na_yin;
    out.wang_xiang = raw->wang_xiang;
    out.si_ling = raw->si_ling;
    out.birth_gz_year = raw->birth_gz_year;
    out.jiao_yun = BaziJiaoYun{raw->jiao_yun.y,     raw->jiao_yun.m,
                               raw->jiao_yun.d,     raw->jiao_yun.year,
                               raw->jiao_yun.gan,   raw->jiao_yun.month,
                               raw->jiao_yun.day};
    for (const auto& d : raw->da_yun) {
        BaziDaYunStep step;
        step.gz = d.gz;
        step.gan = d.gan;
        step.zhi = d.zhi;
        step.year = d.year;
        step.si_shen = d.si_shen;
        step.liu_nian = d.liu_nian;
        out.da_yun.push_back(std::move(step));
    }
    out.cur_yun = raw->cur_yun;
    for (const auto& n : raw->cur_fortune) {
        out.cur_fortune.push_back(BaziLiuNian{n.year, n.gz, n.age, n.gan, n.zhi, n.si_shen});
    }
    out.shun = raw->shun;
    out.qi_yun_year = raw->qi_yun_year;
    const auto sha = compute_shensha(out.pillars, out.gender);
    for (std::size_t i = 0; i < 4 && i < out.pillars.size(); ++i) out.pillars[i].sha = sha[i];
    return out;
}

std::expected<BaZiDaYunResult, std::string> compute_dayun(const BaZiRequest& request) {
    const auto chart = compute_bazi(request);
    if (!chart) return std::unexpected(chart.error());

    BaZiDaYunResult out;
    for (const auto& p : chart->pillars) {
        out.bz.push_back(BaZiDaYunPillar{p.gz, p.gan, p.zhi, names::gan_index(p.gan),
                                         names::zhi_index(p.zhi)});
    }
    const int day_index = out.bz[2].g_idx;
    out.shun = chart->shun;
    for (const auto& p : chart->pillars) {
        out.nayin.push_back(p.na_yin);
        std::string cg;
        for (const auto& c : p.cang) cg += c.gan;
        out.cang_gan.push_back(cg);
        out.shi_shen.push_back(ten_god_of(day_index, p.gan));
        for (std::size_t j = 0; j < 3; ++j) {
            out.cg_ss.push_back(j < p.cang.size() ? p.cang[j].shen : std::string());
        }
        out.di_shi.push_back(p.di_shi);
        out.zi_zuo.push_back(p.zi_zuo);
        out.xun_kong.push_back(p.kong);
    }
    out.qi_yun_sui = chart->jiao_yun.y;
    out.qi_yun_month = chart->jiao_yun.m;
    out.qi_yun_year = chart->da_yun.size() > 1 ? chart->da_yun[1].year : chart->jiao_yun.year;

    const int step = chart->shun == "顺" ? 1 : -1;
    const std::string last_gz = chart->da_yun.empty() ? std::string() : chart->da_yun.back().gz;
    for (int i = 0; i < 10; ++i) {
        std::string gz;
        if (i < 9) {
            gz = chart->da_yun[static_cast<std::size_t>(i + 1)].gz;
        } else {
            gz = next_gz(last_gz, step);
        }
        const auto [g, z] = split_gz(gz);
        out.dayun.push_back(BaZiDaYunEntry{gz, g, z, out.qi_yun_sui + i * 10,
                                           out.qi_yun_year + i * 10});
        out.dayun_ss.push_back(ten_god_of(day_index, g));
    }

    for (int ln = 0; ln < 100; ++ln) {
        const int y = out.qi_yun_year + ln;
        const int idx = ((y - 4) % 60 + 60) % 60;
        const std::string gz(names::sixty_jia_zi()[static_cast<std::size_t>(idx)]);
        const auto [g, z] = split_gz(gz);
        out.liu_nian.push_back(BaZiLiuNianEntry{y, gz, g, z});
    }

    out.cur_year = request.now_year;
    for (int i = 0; i < static_cast<int>(out.dayun.size()); ++i) {
        if (out.cur_year >= out.dayun[static_cast<std::size_t>(i)].year) out.cur_dy = i;
    }
    out.qi_yun_desc = "出生后" + std::to_string(out.qi_yun_sui) + "年" +
                      (out.qi_yun_month > 0 ? std::to_string(out.qi_yun_month) + "个月" : "") +
                      (chart->jiao_yun.d > 0 ? std::to_string(chart->jiao_yun.d) + "日" : "") +
                      "起大运，每逢" + wx_span(chart->jiao_yun.gan) + "年" +
                      std::to_string(chart->jiao_yun.month) + "月" +
                      std::to_string(chart->jiao_yun.day) + "日前后交运";
    return out;
}


std::vector<std::string> compute_xiaoyun(const std::vector<BaziPillar>& pillars,
                                         const std::string& gender, int count) {
    std::vector<std::string> result;
    if (pillars.size() < 4) return result;

    const bool yang = !pillars[0].gan.empty() &&
                      std::string_view("甲丙戊庚壬").find(pillars[0].gan) != std::string_view::npos;
    const bool forward = yang == (gender == "男");
    const int g0 = names::gan_index(pillars[3].gan);
    const int z0 = names::zhi_index(pillars[3].zhi);
    const int n = count > 0 ? count : 10;
    for (int i = 1; i <= n; ++i) {
        const int k = forward ? i : -i;
        const int g = ((g0 + k) % 10 + 10) % 10;
        const int z = ((z0 + k) % 12 + 12) % 12;
        result.push_back(std::string(names::kHeavenStems[static_cast<std::size_t>(g)]) +
                         std::string(names::kEarthBranches[static_cast<std::size_t>(z)]));
    }
    return result;
}

std::pair<std::vector<std::string>, std::vector<std::string>> compute_yun_shensha(
    const std::vector<BaziPillar>& pillars, const std::string& gender,
    const std::string& yun_gz, const std::string& ln_gz) {
    const auto all = compute_shensha(pillars, gender, yun_gz, ln_gz);
    return {all[4], all[5]};
}

std::expected<std::vector<LiuYueItem>, std::string> compute_liu_yue(int year) {
    const auto raw = time::compute_liu_yue(year);
    if (!raw) return std::unexpected(raw.error());
    std::vector<LiuYueItem> out;
    for (const auto& r : *raw) {
        out.push_back(LiuYueItem{r.gan, r.zhi, r.gz, r.jie, r.jie_y, r.jie_m, r.jie_d, r.solar_y,
                                 r.solar_m});
    }
    return out;
}

std::expected<std::vector<LiuRiItem>, std::string> compute_liu_ri(int year, int month,
                                                                  const std::string& month_gz) {
    const auto raw = time::compute_liu_ri(year, month, month_gz);
    if (!raw) return std::unexpected(raw.error());
    std::vector<LiuRiItem> out;
    for (const auto& r : *raw) out.push_back(LiuRiItem{r.gan, r.zhi, r.gz, r.y, r.m, r.d});
    return out;
}

std::expected<std::vector<LiuShiItem>, std::string> compute_liu_shi(int year, int month, int day) {
    const auto raw = time::compute_liu_shi(year, month, day);
    if (!raw) return std::unexpected(raw.error());
    std::vector<LiuShiItem> out;
    for (const auto& r : *raw) out.push_back(LiuShiItem{r.gan, r.zhi, r.gz, r.hour});
    return out;
}

}  // namespace qimen
