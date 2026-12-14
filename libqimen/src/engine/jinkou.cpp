#include "qimen/engine/jinkou.h"

#include <iterator>
#include <algorithm>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "qimen/constants/names.h"
#include "qimen/utf8.h"

namespace qimen {

namespace {

constexpr std::array<std::string_view, 12> kGuiShenNames = {
    "贵人", "腾蛇", "朱雀", "六合", "勾陈", "青龙",
    "天空", "白虎", "太常", "玄武", "太阴", "天后"};
constexpr std::array<int, 12> kGuiShenBranches = {1, 5, 6, 3, 4, 2, 10, 8, 7, 0, 9, 11};
constexpr std::array<std::string_view, 12> kJiangShenNames = {
    "神后", "大吉", "功曹", "太冲", "天罡", "太乙",
    "胜光", "小吉", "传送", "从魁", "河魁", "登明"};
constexpr std::array<int, 12> kBranchWuXing = {1, 4, 2, 2, 4, 3, 3, 4, 5, 5, 4, 1};
constexpr std::array<int, 5> kDunBase = {0, 2, 4, 6, 8};
constexpr std::array<int, 10> kGanToBranch = {2, 3, 6, 5, 4, 7, 8, 9, 0, 11};
constexpr std::array<std::string_view, 6> kWuXingNames = {"", "水", "木", "火", "土", "金"};
constexpr std::array<int, 10> kGanHe = {5, 6, 7, 8, 9, 0, 1, 2, 3, 4};

int mod12(int v) { return ((v % 12) + 12) % 12; }

std::string first(const std::string& s) { return utf8::first(s); }
std::string second(const std::string& s) { return utf8::at_str(s, 1); }

int wu_xing_of_gan(std::string_view gan) {
    if (gan == "甲" || gan == "乙") return 2;
    if (gan == "丙" || gan == "丁") return 3;
    if (gan == "戊" || gan == "己") return 4;
    if (gan == "庚" || gan == "辛") return 5;
    return 1;
}

bool ke(int a, int b) {
    return (a == 2 && b == 4) || (a == 4 && b == 1) || (a == 1 && b == 3) ||
           (a == 3 && b == 5) || (a == 5 && b == 2);
}
bool sheng(int a, int b) {
    return (a == 2 && b == 3) || (a == 3 && b == 4) || (a == 4 && b == 5) ||
           (a == 5 && b == 1) || (a == 1 && b == 2);
}

int dun(int day_gan_index, int branch) {
    return (kDunBase[static_cast<std::size_t>(day_gan_index % 5)] + branch) % 10;
}

int yong_wei(const std::array<int, 5>& k4) {
    int yang_count = 0;
    int yin_pos = 0;
    int yang_pos = 0;
    for (int i = 1; i < 5; ++i) {
        if (k4[static_cast<std::size_t>(i)] % 2 == 0) {
            ++yang_count;
            yang_pos = i;
        } else {
            yin_pos = i;
        }
    }
    if (yang_count == 4) return 2;
    if (yang_count == 3) return yin_pos == 2 ? 2 : 3;
    if (yang_count == 1) return yang_pos == 2 ? 2 : 3;
    return 3;
}

int wang_wu_xing(const std::array<int, 6>& count) {
    std::vector<int> candidates;
    for (int w = 1; w < 6; ++w) {
        if (count[static_cast<std::size_t>(w)] == 0) continue;
        int ke_me = 0;
        for (int k = 1; k < 6; ++k) {
            if (count[static_cast<std::size_t>(k)] > 0 && ke(k, w)) {
                ke_me += count[static_cast<std::size_t>(k)];
            }
        }
        if (ke_me == 0) candidates.push_back(w);
    }
    if (candidates.empty()) {
        int best = 1;
        int best_count = -1;
        for (int w = 1; w < 6; ++w) {
            if (count[static_cast<std::size_t>(w)] > best_count) {
                best_count = count[static_cast<std::size_t>(w)];
                best = w;
            }
        }
        return best;
    }
    int max = 0;
    for (int w : candidates) max = std::max(max, count[static_cast<std::size_t>(w)]);
    std::vector<int> top;
    for (int w : candidates) {
        if (count[static_cast<std::size_t>(w)] == max) top.push_back(w);
    }
    if (top.size() == 1) return top[0];
    for (int w : top) {
        for (int k = 1; k < 6; ++k) {
            if (count[static_cast<std::size_t>(k)] > 0 && ke(w, k)) return w;
        }
    }
    for (int w : top) {
        for (int o : top) {
            if (o != w && sheng(o, w)) return w;
        }
    }
    return top[0];
}

std::array<std::string, 6> build_wang_shuai(int wang) {
    std::array<std::string, 6> result;
    constexpr std::array<int, 6> sheng_map = {0, 2, 3, 4, 5, 1};
    constexpr std::array<int, 6> ke_map = {0, 3, 4, 5, 1, 2};
    result[static_cast<std::size_t>(wang)] = "旺";
    result[static_cast<std::size_t>(sheng_map[static_cast<std::size_t>(wang)])] = "相";
    for (int k = 1; k < 6; ++k) {
        if (sheng_map[static_cast<std::size_t>(k)] == wang) result[static_cast<std::size_t>(k)] = "休";
        if (ke_map[static_cast<std::size_t>(k)] == wang) result[static_cast<std::size_t>(k)] = "囚";
    }
    result[static_cast<std::size_t>(ke_map[static_cast<std::size_t>(wang)])] = "死";
    return result;
}

std::string xun_kong(const std::string& gz) {
    const auto& jiazi = names::sixty_jia_zi();
    int index = -1;
    for (std::size_t i = 0; i < jiazi.size(); ++i) {
        if (jiazi[i] == gz) {
            index = static_cast<int>(i);
            break;
        }
    }
    if (index < 0) return {};
    const int start = index - index % 10;
    return std::string(names::kEarthBranches[static_cast<std::size_t>((start + 10) % 12)]) +
           std::string(names::kEarthBranches[static_cast<std::size_t>((start + 11) % 12)]);
}

int auto_yue_jiang(const ChartResult& chart, int month_branch, int mode) {
    if (mode == 0) {
        const int from_chart = names::zhi_index(chart.yue_jiang);
        if (from_chart >= 0) return from_chart;
    }
    return month_branch >= 0 ? names::kSixHarmony[static_cast<std::size_t>(month_branch)] : -1;
}

int locate_dun(int from_idx, int target_idx, std::vector<int>& all) {
    all.clear();
    if (from_idx < 0 || target_idx < 0) return -1;
    for (int z = 0; z < 12; ++z) {
        if ((kDunBase[static_cast<std::size_t>(from_idx % 5)] + z) % 10 == target_idx) all.push_back(z);
    }
    return all.empty() ? -1 : all.front();
}

std::string he_gan(std::string_view gan) {
    const int index = names::gan_index(gan);
    if (index < 0) return {};
    return std::string(names::kHeavenStems[static_cast<std::size_t>(kGanHe[static_cast<std::size_t>(index)])]);
}

}  // namespace

const JinKouCourse& JinKouPan::current() const {
    return houses[static_cast<std::size_t>(std::clamp(current_index, 0, 11))];
}

std::string JinKouDunItem::zhi() const {
    return branch_index >= 0 ? std::string(names::kEarthBranches[static_cast<std::size_t>(branch_index)]) : std::string();
}

std::expected<JinKouPan, std::string> compute_jinkou(const ChartResult& chart,
                                                      const JinKouParams& params,
                                                      std::optional<int> difen) {
    const std::string& y = chart.si_zhu.year.gan_zhi;
    const std::string& m = chart.si_zhu.month.gan_zhi;
    const std::string& d = chart.si_zhu.day.gan_zhi;
    const std::string& h = chart.si_zhu.hour.gan_zhi;
    const std::string day_gan = first(d);
    const int hour_branch = names::zhi_index(second(h));
    const int day_gan_index = names::gan_index(day_gan);
    const int month_branch = names::zhi_index(second(m));
    if (hour_branch < 0 || day_gan_index < 0) return std::unexpected("四柱解析失败");

    const int jiang_zhi = params.yue_jiang_zhi.value_or(
        auto_yue_jiang(chart, month_branch, params.yue_jiang_mode));
    if (jiang_zhi < 0) return std::unexpected("月将解析失败");

    const bool is_day = params.day_time.value_or(hour_branch >= 3 && hour_branch <= 9);

    std::array<int, 2> pair{1, 7};
    if (day_gan == "甲" || day_gan == "戊" || day_gan == "庚") pair = {1, 7};
    else if (day_gan == "乙" || day_gan == "己") pair = {0, 8};
    else if (day_gan == "丙" || day_gan == "丁") pair = {11, 9};
    else if (day_gan == "辛") pair = {6, 2};
    else if (day_gan == "壬" || day_gan == "癸") pair = {5, 3};
    if (params.gui_ren == 2 && day_gan == "甲") pair = {7, 1};

    const int gui_ren_branch = pair[is_day ? 0 : 1];
    const bool gui_forward = gui_ren_branch == 11 || (gui_ren_branch >= 0 && gui_ren_branch <= 4);
    const int direction = gui_forward ? 1 : -1;

    JinKouPan out;
    out.si_zhu = {y, m, d, h};
    out.kong4 = {xun_kong(y), xun_kong(m), xun_kong(d), xun_kong(h)};
    out.yue_jiang = std::string(names::kEarthBranches[static_cast<std::size_t>(jiang_zhi)]);
    out.yue_jiang_name = std::string(kJiangShenNames[static_cast<std::size_t>(jiang_zhi)]);
    out.day_night = is_day ? "昼" : "夜";
    out.gui_ren_zhi = std::string(names::kEarthBranches[static_cast<std::size_t>(gui_ren_branch)]);
    out.gui_ren_dir = direction == 1 ? "顺" : "逆";

    for (int i = 0; i < 12; ++i) {
        const int jiang_branch = mod12(jiang_zhi + i - hour_branch);
        const int steps = mod12(i - gui_ren_branch);
        const int gui_index = direction == 1 ? steps : mod12(12 - steps);
        const int gui_branch = mod12(gui_ren_branch + direction * gui_index);
        const int ren_gan_index = (kDunBase[static_cast<std::size_t>(day_gan_index % 5)] + i) % 10;
        const int jiang_gan_index = dun(day_gan_index, jiang_branch);
        const int gui_own_branch = kGuiShenBranches[static_cast<std::size_t>(gui_index)];
        const int gui_gan_index = dun(day_gan_index, gui_own_branch);

        const std::array<int, 5> k4 = {0, kGanToBranch[static_cast<std::size_t>(ren_gan_index)],
                                       gui_own_branch, jiang_branch, i};

        JinKouCourse house;
        house.di_fen_index = i;
        house.di_fen_zhi = std::string(names::kEarthBranches[static_cast<std::size_t>(i)]);
        house.di_fen_gan = std::string(names::kHeavenStems[static_cast<std::size_t>(dun(day_gan_index, i))]);
        house.jiang_zhi_index = jiang_branch;
        house.ren_yuan = std::string(names::kHeavenStems[static_cast<std::size_t>(ren_gan_index)]);
        house.ren_wu_xing = std::string(kWuXingNames[static_cast<std::size_t>(wu_xing_of_gan(house.ren_yuan))]);
        house.gui_shen = std::string(kGuiShenNames[static_cast<std::size_t>(gui_index)]);
        house.gui_gan_zhi = std::string(names::kHeavenStems[static_cast<std::size_t>(gui_gan_index)]) +
                            std::string(names::kEarthBranches[static_cast<std::size_t>(gui_own_branch)]);
        house.gui_cheng_zhi = std::string(names::kEarthBranches[static_cast<std::size_t>(gui_branch)]);
        house.gui_wu_xing = std::string(kWuXingNames[static_cast<std::size_t>(kBranchWuXing[static_cast<std::size_t>(gui_own_branch)])]);
        house.jiang_shen = std::string(kJiangShenNames[static_cast<std::size_t>(jiang_branch)]);
        house.jiang_gan_zhi = std::string(names::kHeavenStems[static_cast<std::size_t>(jiang_gan_index)]) +
                              std::string(names::kEarthBranches[static_cast<std::size_t>(jiang_branch)]);
        house.jiang_wu_xing = std::string(kWuXingNames[static_cast<std::size_t>(kBranchWuXing[static_cast<std::size_t>(jiang_branch)])]);
        house.yong_wei = yong_wei(k4);
        out.houses[static_cast<std::size_t>(i)] = house;
    }

    const int current_idx = mod12(difen.value_or(hour_branch));
    out.current_index = current_idx;
    const JinKouCourse& wang_base = out.houses[static_cast<std::size_t>(hour_branch)];
    std::array<int, 6> wx_count{};
    const std::array<int, 5> wxs = {
        0, wu_xing_of_gan(wang_base.ren_yuan),
        kBranchWuXing[static_cast<std::size_t>(names::zhi_index(second(wang_base.gui_gan_zhi)))],
        kBranchWuXing[static_cast<std::size_t>(wang_base.jiang_zhi_index)],
        kBranchWuXing[static_cast<std::size_t>(wang_base.di_fen_index)]};
    for (int i = 1; i < 5; ++i) ++wx_count[static_cast<std::size_t>(wxs[static_cast<std::size_t>(i)])];
    const int wang = wang_wu_xing(wx_count);
    out.wang_wu_xing = std::string(kWuXingNames[static_cast<std::size_t>(wang)]);
    const auto ws = build_wang_shuai(wang);
    for (auto& house : out.houses) {
        house.ren_wang_shuai = ws[static_cast<std::size_t>(wu_xing_of_gan(house.ren_yuan))];
        house.gui_wang_shuai = ws[static_cast<std::size_t>(kBranchWuXing[static_cast<std::size_t>(
            names::zhi_index(second(house.gui_gan_zhi)))])];
        house.jiang_wang_shuai = ws[static_cast<std::size_t>(kBranchWuXing[static_cast<std::size_t>(house.jiang_zhi_index)])];
        house.di_fen_wang_shuai = ws[static_cast<std::size_t>(kBranchWuXing[static_cast<std::size_t>(house.di_fen_index)])];
    }

    const auto& cur = out.current();
    const int ren_wx = wu_xing_of_gan(cur.ren_yuan);
    const int gui_wx = kBranchWuXing[static_cast<std::size_t>(names::zhi_index(second(cur.gui_gan_zhi)))];
    const int jiang_wx = kBranchWuXing[static_cast<std::size_t>(cur.jiang_zhi_index)];
    const int di_wx = kBranchWuXing[static_cast<std::size_t>(cur.di_fen_index)];
    if (ke(ren_wx, di_wx)) out.wu_dong.push_back("妻动");
    if (ke(gui_wx, ren_wx)) out.wu_dong.push_back("官动");
    if (ke(gui_wx, jiang_wx)) out.wu_dong.push_back("贼动");
    if (ke(jiang_wx, gui_wx)) out.wu_dong.push_back("财动");
    if (ke(di_wx, ren_wx)) out.wu_dong.push_back("鬼动");
    if (sheng(ren_wx, di_wx)) out.san_dong.push_back("子孙动");
    if (sheng(di_wx, ren_wx)) out.san_dong.push_back("父母动");
    if (ren_wx == di_wx) out.san_dong.push_back("兄弟动");

    const auto& cur0 = out.current();
    std::array<int, 5> gan_idx = {0, names::gan_index(first(y)), names::gan_index(first(m)),
                                  names::gan_index(first(d)), names::gan_index(first(h))};
    std::array<int, 5> zhi_idx = {0, names::zhi_index(second(y)), names::zhi_index(second(m)),
                                  names::zhi_index(second(d)), names::zhi_index(second(h))};
    std::array<int, 5> kg = {0, names::gan_index(first(cur0.ren_yuan)),
                             names::gan_index(first(cur0.gui_gan_zhi)),
                             names::gan_index(first(cur0.jiang_gan_zhi)),
                             names::gan_index(first(cur0.di_fen_gan))};
    std::array<int, 5> kz = {0, cur0.di_fen_index,
                             names::zhi_index(second(cur0.gui_gan_zhi)),
                             cur0.jiang_zhi_index, cur0.di_fen_index};
    int gz_day = -1;
    for (std::size_t i = 0; i < names::sixty_jia_zi().size(); ++i) {
        if (names::sixty_jia_zi()[i] == d) {
            gz_day = static_cast<int>(i);
            break;
        }
    }
    out.shen_sha = compute_jinkou_shensha(month_branch, gz_day, gan_idx, zhi_idx, kg, kz, first(y),
                                          first(m), first(d), first(h));

    return out;
}

std::optional<JinKouDunResult> compute_jinkou_dun(const JinKouPan& data) {
    const auto& cur = data.current();
    const std::string gui_gan = first(cur.gui_gan_zhi);
    const std::string jiang_gan = first(cur.jiang_gan_zhi);
    if (gui_gan.empty() || jiang_gan.empty()) return std::nullopt;

    const bool use_gui = cur.yong_wei == 2;
    const std::string use_gan = use_gui ? gui_gan : jiang_gan;
    const std::string use_branch = use_gui ? second(cur.gui_gan_zhi) : second(cur.jiang_gan_zhi);

    auto build = [](const std::string& label, const std::string& from, const std::string& target,
                    const std::string& note) {
        JinKouDunItem item;
        item.label = label;
        item.note = note;
        item.from_gan = from;
        item.target_gan = target;
        const int from_idx = names::gan_index(from);
        const int target_idx = names::gan_index(target);
        item.branch_index = locate_dun(from_idx, target_idx, item.all_branches);
        return item;
    };

    JinKouDunResult out;
    out.use_wei_name = use_gui ? "用爻(贵神)" : "用爻(将神)";
    out.use_gan = use_gan;
    out.use_branch = use_branch;
    out.old_ren_yuan = cur.ren_yuan;
    out.items.push_back(build("干合遁", use_gan, use_gan, "环境物象"));
    out.items.push_back(build("干合处", use_gan, he_gan(use_gan), ""));
    out.items.push_back(build("走失方", jiang_gan, he_gan(jiang_gan), ""));
    out.items.push_back(build("工作方", gui_gan, gui_gan, ""));

    const int ren_idx = names::gan_index(cur.ren_yuan);
    out.new_ren_yuan = ren_idx >= 0
                           ? std::string(names::kHeavenStems[static_cast<std::size_t>(
                                 (kDunBase[static_cast<std::size_t>(ren_idx % 5)] + cur.di_fen_index) % 10)])
                           : std::string();
    return out;
}

std::vector<JinKouLiuQinItem> compute_jinkou_liu_qin(const ChartResult& chart,
                                                      const JinKouParams& params,
                                                      const JinKouPan& data) {
    (void)chart;
    (void)params;
    std::vector<JinKouLiuQinItem> result;
    const auto& cur = data.current();
    const int my_index = cur.yong_wei == 2 ? names::zhi_index(second(cur.gui_gan_zhi))
                                           : cur.jiang_zhi_index;
    if (my_index < 0) return result;
    const int my_wx = kBranchWuXing[static_cast<std::size_t>(my_index)];
    const bool my_yin = my_index % 2 == 1;

    struct Row { const char* name; const char* rel; };
    static const Row rows[] = {{"父母", "shengWo"}, {"兄弟", "tongWo"}, {"子孙", "woSheng"},
                               {"妻财", "woKe"}, {"官鬼", "keWo"}};
    for (const auto& row : rows) {
        int target_wx = 0;
        for (int w = 1; w <= 5; ++w) {
            bool hit = false;
            if (std::string_view(row.rel) == "shengWo") hit = sheng(w, my_wx);
            else if (std::string_view(row.rel) == "woSheng") hit = sheng(my_wx, w);
            else if (std::string_view(row.rel) == "woKe") hit = ke(my_wx, w);
            else if (std::string_view(row.rel) == "keWo") hit = ke(w, my_wx);
            else if (std::string_view(row.rel) == "tongWo") hit = w == my_wx;
            if (hit) {
                target_wx = w;
                break;
            }
        }
        if (target_wx <= 0) continue;
        std::vector<int> cands;
        for (int z = 0; z < 12; ++z) {
            if (kBranchWuXing[static_cast<std::size_t>(z)] == target_wx) cands.push_back(z);
        }
        if (cands.empty()) continue;
        int pick = -1;
        for (int z : cands) {
            if ((z % 2 == 1) != my_yin) {
                pick = z;
                break;
            }
        }
        if (pick < 0) pick = cands.front();
        result.push_back(JinKouLiuQinItem{
            row.name, std::string(names::kEarthBranches[static_cast<std::size_t>(pick)]), pick,
            std::string(kWuXingNames[static_cast<std::size_t>(target_wx)]),
            std::string(names::kEarthBranches[static_cast<std::size_t>(my_index)])});
    }
    return result;
}

std::optional<JinKouYinKeResult> compute_jinkou_yin_ke(const ChartResult& chart,
                                                       const JinKouParams& params,
                                                       const JinKouPan& data) {
    const auto& cur = data.current();
    const bool use_gui = cur.yong_wei == 2;
    const int new_df = use_gui ? names::zhi_index(second(cur.gui_gan_zhi)) : cur.jiang_zhi_index;
    if (new_df < 0) return std::nullopt;
    const auto sub = compute_jinkou(chart, params, new_df);
    if (!sub) return std::nullopt;
    const auto& sc = sub->current();
    JinKouYinKeResult out;
    out.yong_wei_name = use_gui ? "贵神" : "将神";
    out.yong_zhi = std::string(names::kEarthBranches[static_cast<std::size_t>(new_df)]);
    out.new_difen_index = new_df;
    out.new_course_text = sc.ren_yuan + " " + sc.gui_gan_zhi + " " + sc.jiang_gan_zhi + " " + sc.di_fen_zhi;
    return out;
}

std::optional<JinKouXianQiResult> compute_jinkou_xianqi_ren_yuan(const ChartResult& chart,
                                                                const JinKouParams& params,
                                                                int number) {
    (void)params;
    if (number < 1) return std::nullopt;
    const std::string day_gan = first(chart.si_zhu.day.gan_zhi);
    const int gan_index = ((number - 1) % 10 + 10) % 10;
    const int day_gan_index = names::gan_index(day_gan);
    std::vector<int> all;
    const int df = locate_dun(day_gan_index, gan_index, all);
    JinKouXianQiResult out;
    out.number = number;
    out.formula = "人元法";
    out.derived_text = std::string(names::kHeavenStems[static_cast<std::size_t>(gan_index)]);
    out.difen_index = df;
    out.difen_zhi = df >= 0 ? std::string(names::kEarthBranches[static_cast<std::size_t>(df)]) : std::string();
    return out;
}

std::optional<JinKouXianQiResult> compute_jinkou_xianqi_gui_shen(const ChartResult& chart,
                                                                 const JinKouParams& params,
                                                                 int number) {
    (void)params;
    if (number < 1) return std::nullopt;
    const std::string day_gan = first(chart.si_zhu.day.gan_zhi);
    const int hour_branch = names::zhi_index(second(chart.si_zhu.hour.gan_zhi));
    const int zhi = ((number - 1) % 12 + 12) % 12;
    int shen_index = -1;
    for (int i = 0; i < 12; ++i) {
        if (kGuiShenBranches[static_cast<std::size_t>(i)] == zhi) {
            shen_index = i;
            break;
        }
    }
    if (shen_index < 0) return std::nullopt;
    const bool is_day = hour_branch >= 3 && hour_branch <= 9;
    std::array<int, 2> pair{1, 7};
    if (day_gan == "甲" || day_gan == "戊" || day_gan == "庚") pair = {1, 7};
    else if (day_gan == "乙" || day_gan == "己") pair = {0, 8};
    else if (day_gan == "丙" || day_gan == "丁") pair = {11, 9};
    else if (day_gan == "辛") pair = {6, 2};
    else if (day_gan == "壬" || day_gan == "癸") pair = {5, 3};
    const int gui_ren_branch = pair[is_day ? 0 : 1];
    const bool forward = gui_ren_branch == 11 || (gui_ren_branch >= 0 && gui_ren_branch <= 4);
    const int df = mod12(gui_ren_branch + (forward ? 1 : -1) * shen_index);

    JinKouXianQiResult out;
    out.number = number;
    out.formula = "贵神法";
    out.derived_zhi = std::string(names::kEarthBranches[static_cast<std::size_t>(zhi)]);
    out.derived_shen = std::string(kGuiShenNames[static_cast<std::size_t>(shen_index)]);
    out.derived_text = out.derived_zhi + out.derived_shen;
    out.difen_index = df;
    out.difen_zhi = std::string(names::kEarthBranches[static_cast<std::size_t>(df)]);
    return out;
}

}  // namespace qimen
