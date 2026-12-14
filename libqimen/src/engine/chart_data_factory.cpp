#include "qimen/engine/chart_data_factory.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <format>
#include <optional>
#include <string>
#include <string_view>

#include "qimen/constants/names.h"
#include "qimen/constants/sihai.h"
#include "qimen/content/data.h"
#include "qimen/engine/auxiliary.h"
#include "qimen/engine/chart_engine.h"
#include "qimen/engine/chuanren.h"
#include "qimen/engine/jinkou.h"
#include "qimen/engine/mingli.h"
#include "qimen/engine/shensha.h"
#include "qimen/engine/shanxiang.h"
#include "qimen/format.h"
#include "qimen/time/tyme_bridge.h"
#include "qimen/utf8.h"

namespace qimen {

namespace {

std::string solar_text(const CivilTime& t) {
    return std::format("{:04}-{:02}-{:02} {:02}:{:02}:{:02}", t.year, t.month, t.day, t.hour,
                       t.minute, t.second);
}

std::optional<std::string> null_if_empty(std::string_view s) {
    if (s.empty()) return std::nullopt;
    return std::string(s);
}

std::string first_of(std::string_view s) { return utf8::first(s); }
std::string second_of(std::string_view s) { return utf8::slice(s, 1, 1); }

void build_pillars(ChartData& chart, const ChartResult& r, bool is_ke) {
    std::vector<std::string> pillars = {r.si_zhu.year.gan_zhi, r.si_zhu.month.gan_zhi,
                                        r.si_zhu.day.gan_zhi, r.si_zhu.hour.gan_zhi};
    std::vector<std::string> labels = {"年柱", "月柱", "日柱", "时柱"};

    if (is_ke && r.si_zhu.minute && !r.si_zhu.minute->empty()) {
        const std::string ke = strip_markup(*r.si_zhu.minute);
        if (!ke.empty()) {
            pillars.push_back(ke);
            labels.push_back("刻柱");
        }
    }

    chart.pillars = std::move(pillars);
    chart.pillar_labels = std::move(labels);
}

void build_palaces(ChartData& chart, const ChartResult& r) {
    for (int g = 1; g <= 9; ++g) {
        PalaceData& palace = chart.palaces[static_cast<std::size_t>(g - 1)];
        const auto it = r.pals.find(g);
        if (it == r.pals.end() || !it->second) {
            palace = PalaceData::empty(g);
            continue;
        }

        const PalaceResult& src = *it->second;
        palace.palace_number = g;
        palace.deity = null_if_empty(src.shen);
        palace.heaven_stem = null_if_empty(src.tian);
        palace.earth_stem = null_if_empty(src.di);
        palace.star = null_if_empty(src.xing);
        palace.gate = null_if_empty(src.men);
        palace.hidden_stem = null_if_empty(src.an_gan);
        palace.is_kong = src.kong;
        palace.is_ma = src.ma;
        palace.heaven_state = sihai::for_palace_stem(g, first_of(src.tian));
        palace.heaven_state2 = sihai::for_palace_stem(g, second_of(src.tian));
        palace.earth_state = sihai::for_palace_stem(g, first_of(src.di));
        palace.earth_state2 = sihai::for_palace_stem(g, second_of(src.di));
    }

    for (int g = 1; g <= 9; ++g) {
        const auto it = r.ag_m.find(g);
        chart.hidden_stems[static_cast<std::size_t>(g - 1)] =
            it == r.ag_m.end() ? std::string() : it->second;
    }

    std::array<std::string, 4> markers{};
    int slot = -1;
    if (r.ma.position_id == "ma1") slot = 0;
    else if (r.ma.position_id == "ma2") slot = 1;
    else if (r.ma.position_id == "ma3") slot = 2;
    else if (r.ma.position_id == "ma4") slot = 3;
    if (slot >= 0) markers[static_cast<std::size_t>(slot)] = r.ma.zhi;
    chart.ma_markers = markers;
}

void build_outer_ring(ChartData& chart, const ChartResult& r) {
    if (r.tian_men.empty() && r.di_hu.empty()) return;

    for (int i = 0; i < 12; ++i) {
        const auto jt = r.tian_men.find(i);
        const auto dt = r.di_hu.find(i);
        const std::string jiang = jt == r.tian_men.end() ? std::string() : jt->second;
        const std::string duty = dt == r.di_hu.end() ? std::string() : dt->second;
        chart.outer_ring[static_cast<std::size_t>(i)] =
            jiang.empty() || duty.empty() ? (jiang + duty) : (jiang + "·" + duty);
    }
    chart.outer_ring_mode = "天门地户";
}

void build_auxiliary(ChartData& chart) {
    chart.earth_deities = auxiliary::earth_deities(chart);
    chart.human_deities = auxiliary::human_deities(chart);
    chart.xuan_nv_ring = auxiliary::xuan_nv_ring(chart);
    chart.xuan_nv_corners = auxiliary::xuan_nv_corners(chart);
}

}  // namespace


int extract_ju_number(std::string_view label) {
    int n = 0;
    for (char c : label) {
        if (c >= '0' && c <= '9') n = n * 10 + (c - '0');
    }
    return n > 0 ? n : 1;
}

ChartData create_shanxiang(const ChartDataOptions& options) {
    const int year = options.shanxiang_year > 0 ? options.shanxiang_year : options.time.year;
    const auto items = compute_shanxiang(options.degree, year);
    const int idx = std::clamp(options.shanxiang_variant, 0, static_cast<int>(items.size()) - 1);
    const ShanXiangItem& item = items[static_cast<std::size_t>(idx)];

    ChartData chart;
    chart.pan_type = PanType::ShanXiang;
    chart.solar_text = solar_text(options.time);
    chart.effective_solar_text = chart.solar_text;
    chart.lunar_text = time::lunar_short(options.time);
    chart.lunar_text_full = time::lunar_full(options.time);
    chart.yin_yang = item.ju_label.rfind("阴", 0) == 0 ? "阴" : "阳";
    chart.ju_number = extract_ju_number(item.ju_label);
    chart.jie_qi_text.clear();
    chart.moon_general.clear();
    chart.xun_shou = item.xun_shou_gz;
    chart.zhi_fu = item.zhi_fu;
    chart.zhi_shi = item.zhi_shi;
    chart.ma_xing = item.ma_str;
    chart.kong_wang = item.kong_wang_str;
    chart.pillar_labels = {"年柱", "时柱"};
    chart.pillars = item.sx_shi_zhu_parts;

    for (int g = 1; g <= 9; ++g) {
        PalaceData& palace = chart.palaces[static_cast<std::size_t>(g - 1)];
        palace = PalaceData::empty(g);
        const auto it = item.pals_t.find("gong" + std::to_string(g));
        if (it == item.pals_t.end()) continue;
        const auto& src = it->second;
        palace.deity = null_if_empty(src.shen);
        palace.heaven_stem = null_if_empty(src.tian);
        palace.earth_stem = null_if_empty(src.di);
        palace.star = null_if_empty(src.xing);
        palace.gate = null_if_empty(src.men);
        palace.hidden_stem = null_if_empty(src.an_gan);
        palace.heaven_state = sihai::for_palace_stem(g, first_of(src.tian));
        palace.heaven_state2 = sihai::for_palace_stem(g, second_of(src.tian));
        palace.earth_state = sihai::for_palace_stem(g, first_of(src.di));
        palace.earth_state2 = sihai::for_palace_stem(g, second_of(src.di));
    }

    for (int g = 1; g <= 9; ++g) {
        const auto it = item.pals_t.find("gong" + std::to_string(g));
        chart.hidden_stems[static_cast<std::size_t>(g - 1)] =
            it == item.pals_t.end() ? std::string() : it->second.an_gan;
    }

    std::array<std::string, 4> markers{};
    int slot = -1;
    if (item.ma_pos_id == "ma1") slot = 0;
    else if (item.ma_pos_id == "ma2") slot = 1;
    else if (item.ma_pos_id == "ma3") slot = 2;
    else if (item.ma_pos_id == "ma4") slot = 3;
    if (slot >= 0) markers[static_cast<std::size_t>(slot)] = item.ma_str;
    chart.ma_markers = markers;

    chart.shan_xiang = ShanXiangData{};
    chart.shan_xiang->degree = item.deg;
    chart.shan_xiang->year = year;
    chart.shan_xiang->mountain_name = item.sx_name;
    chart.shan_xiang->huang_quan = item.sx_hq;
    return chart;
}


ChartData create_chuanren(const ChartDataOptions& options) {
    ChuanRenRequest cr_req;
    cr_req.year = options.time.year;
    cr_req.month = options.time.month;
    cr_req.day = options.time.day;
    cr_req.hour = options.time.hour;
    cr_req.minute = options.time.minute;
    cr_req.shi_ke = options.shi_ke;
    cr_req.zi_ju = "自动";
    cr_req.yong_shen = options.yong_shen;
    cr_req.gui_ren = options.gui_ren;
    cr_req.nian_ming = options.nian_ming;

    int zi_ju_num = 0;
    std::optional<std::string> zi_ju_yin_yang;
    if (options.zi_ju != "自动" && utf8::count(options.zi_ju) >= 2) {
        zi_ju_yin_yang = utf8::first(options.zi_ju);
        const std::string rest = utf8::slice(options.zi_ju, 1);
        int n = 0;
        const auto res = std::from_chars(rest.data(), rest.data() + rest.size(), n);
        if (res.ec == std::errc{} && n >= 1 && n <= 9) zi_ju_num = n;
    }
    cr_req.zi_ju = options.zi_ju;

    const auto cr = compute_chuanren(cr_req);
    if (!cr) return ChartData{};

    ChartRequest base_req;
    base_req.year = options.time.year;
    base_req.month = options.time.month;
    base_req.day = options.time.day;
    base_req.hour = options.time.hour;
    base_req.minute = options.time.minute;
    base_req.pan_type = options.shi_ke == "刻家" ? PanType::Ke : PanType::Shi;
    base_req.custom_ju = zi_ju_num;
    base_req.custom_ju_yinyang = zi_ju_yin_yang;
    const auto base = compute_chart(base_req);
    if (!base) return ChartData{};

    ChartDataOptions base_options = options;
    base_options.pan_type = PanType::Shi;
    ChartData chart = create_chart_data_from_result(*base, base_options);
    chart.pan_type = PanType::ChuanRen;

    ChuanRenData data;
    for (int i = 1; i <= 12; ++i) {
        data.ring_branches[static_cast<std::size_t>(i - 1)] =
            cr->tian_pan[static_cast<std::size_t>(i)].value_or("");
        data.ring_stems[static_cast<std::size_t>(i - 1)] =
            cr->tian_gans[static_cast<std::size_t>(i)].value_or("");
        data.ring_generals[static_cast<std::size_t>(i - 1)] =
            cr->tian_jiangs[static_cast<std::size_t>(i)].value_or("");
        const std::string zhi = cr->tian_pan[static_cast<std::size_t>(i)].value_or("");
        const auto it = cr->duty_map.find(zhi);
        data.ring_duty[static_cast<std::size_t>(i - 1)] =
            it == cr->duty_map.end() ? std::string() : it->second;
    }
    for (int i = 1; i <= 4; ++i) {
        data.san_chuan_stems[static_cast<std::size_t>(i)] =
            cr->tgsz[static_cast<std::size_t>(i)];
        data.san_chuan_branches[static_cast<std::size_t>(i)] =
            cr->dzsz[static_cast<std::size_t>(i)];
    }
    data.gui_ren = cr->gui_ren.zhi + "（" + (cr->gui_ren.sun ? "昼" : "夜") + "贵·" +
                   (options.gui_ren == "阴贵" ? "阴" : "阳") + "）";
    data.yong_shen = options.yong_shen.value_or("");
    data.nian_ming = cr->shi_yun_ming.ming;
    chart.chuan_ren = data;
    chart.outer_ring = data.ring_branches;
    chart.outer_ring_mode = "十二位";
    return chart;
}


ChartData create_mingli(const ChartDataOptions& options) {
    const CivilTime birth = options.mingli_time.value_or(options.time);
    MingLiRequest req;
    req.year = birth.year;
    req.month = birth.month;
    req.day = birth.day;
    req.hour = birth.hour;
    req.minute = birth.minute;
    req.gender = options.gender == "坤造" ? "女" : "男";
    req.name = options.name.value_or("未知");
    req.now_year = options.now_year;
    const auto ml = compute_mingli(req);
    if (!ml) return ChartData{};

    ChartDataOptions base_options = options;
    base_options.pan_type = PanType::Shi;
    base_options.time = birth;
    ChartData chart = ml->qr ? create_chart_data_from_result(*ml->qr, base_options) : ChartData{};
    chart.pan_type = PanType::MingLi;
    chart.life_style = options.gender;

    if (!ml->bz_full) return chart;
    const auto& bz = *ml->bz_full;
    MingLiData md;
    md.name = options.name.value_or("未知");
    md.gender = options.gender;
    md.zodiac = ml->sheng_xiao;
    md.birth_year = birth.year;

    for (std::size_t i = 0; i < 4 && i < bz.pillars.size(); ++i) {
        const auto& p = bz.pillars[i];
        md.ten_gods[i] = p.shi_shen;
        md.na_yin[i] = p.na_yin;
        md.stage[i] = p.di_shi;
        md.self_sit[i] = p.zi_zuo;
        md.kong[i] = p.kong;

        std::string hidden;
        for (const auto& c : p.cang) {
            if (!hidden.empty()) hidden += " ";
            hidden += c.gan + "·" + c.shen;
        }
        md.hidden_stems[i] = hidden;

        for (const auto& name : p.sha) {
            const auto nature = std::string(content::shen_sha_nature(name));
            md.shen_sha.emplace_back(name, nature);
            md.pillar_shen_sha[i].emplace_back(name, nature);
        }
    }

    md.tai_yuan = bz.tai_yuan;
    md.tai_yuan_na_yin = bz.tai_yuan_na_yin;
    md.ming_gong = bz.ming_gong;
    md.ming_gong_na_yin = bz.ming_gong_na_yin;
    md.shen_gong = bz.shen_gong;
    md.shen_gong_na_yin = bz.shen_gong_na_yin;
    md.wang_xiang = bz.wang_xiang;
    md.si_ling = bz.si_ling;

    if (ml->bz) {
        const auto& dy = *ml->bz;
        md.qi_yun_desc = dy.qi_yun_desc;
        for (std::size_t i = 0; i < dy.dayun.size(); ++i) {
            const auto& d = dy.dayun[i];
            md.da_yun.push_back(DaYunItem{d.year, d.gz, i < dy.dayun_ss.size() ? dy.dayun_ss[i] : std::string()});
        }
        for (std::size_t i = 0; i < dy.liu_nian.size(); ++i) {
            const auto& ln = dy.liu_nian[i];
            const std::size_t step = dy.dayun.empty() ? 0 : std::min<std::size_t>(i / 10, dy.dayun.size() - 1);
            const std::string yun_gz = dy.dayun.empty() ? std::string() : dy.dayun[step].gz;
            const auto ss = compute_yun_shensha(bz.pillars, req.gender, yun_gz, ln.gz);
            LiuNianItem item;
            item.year = ln.year;
            item.gan_zhi = ln.gz;
            item.age = dy.dayun.empty() ? 0 : ln.year - dy.dayun.front().year + 1;
            for (const auto& name : ss.second) {
                item.shen_sha.emplace_back(name, std::string(content::shen_sha_nature(name)));
            }
            md.liu_nian.push_back(std::move(item));
        }
    }

    chart.ming_li = std::move(md);
    chart.ming_li->birth_year = birth.year;
    return chart;
}


ChartData create_jinkou_panel(const ChartDataOptions& options, int yue_jiang_mode,
                              std::optional<int> difen) {
    ChartRequest req;
    req.year = options.time.year;
    req.month = options.time.month;
    req.day = options.time.day;
    req.hour = options.time.hour;
    req.minute = options.time.minute;
    req.pan_type = PanType::Shi;
    req.custom_ju = options.custom_ju;
    req.custom_ju_yinyang = options.custom_ju_yinyang;
    const auto result = compute_chart(req);
    if (!result) return ChartData{};
    ChartData chart = create_chart_data_from_result(*result, options);
    JinKouParams params;
    params.yue_jiang_mode = yue_jiang_mode;
    const auto data = compute_jinkou(*result, params, difen);
    if (data) chart.jin_kou = *data;
    return chart;
}

std::optional<std::string> parse_gongli(std::string_view gongli) {
    // 手工解析「2026年9月23日0时06分」，不依赖正则/库。
    int y = 0, m = 0, d = 0, h = 0, mi = 0;
    std::size_t pos = 0;

    auto read_int = [&](int& out) -> bool {
        std::size_t start = pos;
        while (pos < gongli.size() && std::isdigit(static_cast<unsigned char>(gongli[pos]))) ++pos;
        if (pos == start) return false;
        out = std::stoi(std::string(gongli.substr(start, pos - start)));
        return true;
    };
    auto expect = [&](std::string_view token) -> bool {
        if (gongli.substr(pos, token.size()) != token) return false;
        pos += token.size();
        return true;
    };

    if (!read_int(y) || !expect("年")) return std::nullopt;
    if (!read_int(m) || !expect("月")) return std::nullopt;
    if (!read_int(d) || !expect("日")) return std::nullopt;
    if (!read_int(h) || !expect("时")) return std::nullopt;
    if (!read_int(mi) || !expect("分")) return std::nullopt;

    return std::format("{:04}-{:02}-{:02} {:02}:{:02}:00", y, m, d, h, mi);
}

std::string strip_markup(std::string_view html) { return format::strip_markup(html); }

ChartData create_chart_data_from_result(const ChartResult& r, const ChartDataOptions& options) {
    const bool is_ke = options.pan_type == PanType::Ke;

    ChartData chart;
    chart.pan_type = options.pan_type;
    chart.solar_text = solar_text(options.time);
    chart.effective_solar_text = parse_gongli(r.gongli).value_or(chart.solar_text);
    chart.lunar_text = time::lunar_short(options.time);
    chart.lunar_text_full = time::lunar_full(options.time);
    chart.yin_yang = r.yin_yang;
    chart.ju_number = r.ju_num;
    chart.is_custom_ju = options.custom_ju > 0;
    chart.jie_qi_text = time::jie_qi_text(options.time);
    chart.moon_general = r.yue_jiang;
    chart.xun_shou = r.xs.gz;
    chart.zhi_fu = r.zf.name;
    chart.zhi_shi = r.zs.name;
    chart.ma_xing = r.ma.zhi;
    chart.kong_wang = r.kw.gz;

    build_pillars(chart, r, is_ke);
    build_palaces(chart, r);
    build_outer_ring(chart, r);
    build_auxiliary(chart);

    if (options.pan_type == PanType::Xin) {
        chart.background_palaces = chart.palaces;
        chart.palaces = ChartData::create_empty_palaces();
        chart.hidden_stems.fill(std::string());
        if (chart.background_palaces) {
            for (auto& p : *chart.background_palaces) p.hidden_stem.reset();
        }
    }

    return chart;
}

ChartData create_chart_data(const ChartDataOptions& options) {
    switch (options.pan_type) {
        case PanType::Shi:
        case PanType::Ke:
        case PanType::Xin: {
            ChartRequest req;
            req.year = options.time.year;
            req.month = options.time.month;
            req.day = options.time.day;
            req.hour = options.time.hour;
            req.minute = options.time.minute;
            req.pan_type = options.pan_type;
            req.custom_ju = options.custom_ju;
            req.custom_ju_yinyang = options.custom_ju_yinyang;
            const auto result = compute_chart(req);
            if (!result) return ChartData{};
            return create_chart_data_from_result(*result, options);
        }
        case PanType::ShanXiang:
            return create_shanxiang(options);
        case PanType::ChuanRen:
            return create_chuanren(options);
        case PanType::MingLi:
            return create_mingli(options);
        default: {
            // 穿壬 / 命理：引擎移植后接入；先返回带盘型/时间的空盘。
            ChartData chart;
            chart.pan_type = options.pan_type;
            chart.solar_text = solar_text(options.time);
            chart.effective_solar_text = chart.solar_text;
            chart.lunar_text = time::lunar_short(options.time);
            chart.lunar_text_full = time::lunar_full(options.time);
            chart.pillar_labels.clear();
            chart.pillars.clear();
            chart.yin_yang.clear();
            chart.ju_number = 0;
            return chart;
        }
    }
}

}  // namespace qimen
