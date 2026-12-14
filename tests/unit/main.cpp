#include <cstdlib>
#include <iostream>
#include <string>

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <random>
#include <string_view>
#include <thread>
#include <vector>

#if __cpp_lib_flat_map
#include <flat_map>
#endif
#if __cpp_lib_generator
#include <generator>
#endif
#if __cpp_lib_inplace_vector
#include <inplace_vector>
#endif
#if __cpp_lib_mdspan
#include <mdspan>
#endif
#if __cpp_lib_print
#include <print>
#endif

#include "qimen/analysis/mingli_view.h"
#include "qimen/constants/changsheng.h"
#include "qimen/features.h"
#include "qimen/constants/names.h"
#include "qimen/constants/sihai.h"
#include "qimen/content/data.h"
#include "qimen/content/detail_formatter.h"
#include "qimen/engine/bazi.h"
#include "qimen/engine/chart_data_factory.h"
#include "qimen/engine/chart_engine.h"
#include "qimen/engine/chuanren.h"
#include "qimen/engine/shanxiang.h"
#include "qimen/engine/xinpan.h"
#include "qimen/time/tyme_bridge.h"
#include "qimen/reflect.h"
#include "qimen/utf8.h"
#include "tyme/core/util.h"
#include "tyme/calendar/tables.h"
#include "tyme/tyme.h"

namespace {

int failures = 0;
void expect(bool condition, const char* message);

int stress_value(const char* name, int fallback, long maximum) {
    const char* raw = std::getenv(name);
    if (!raw || !*raw) return fallback;
    char* end = nullptr;
    const long value = std::strtol(raw, &end, 10);
    if (end == raw || *end != '\0' || value < 1 || value > maximum) return fallback;
    return static_cast<int>(value);
}

thread_local std::uint64_t golden_hash = 1469598103934665603ULL;

void golden_mix(std::string_view text) {
    for (const unsigned char byte : text) {
        golden_hash ^= byte;
        golden_hash *= 1099511628211ULL;
    }
    golden_hash ^= 0xFF;
    golden_hash *= 1099511628211ULL;
}

void golden_mix(int value) { golden_mix(std::to_string(value)); }
void golden_mix(bool value) { golden_mix(value ? 1 : 0); }
void golden_mix_optional(const std::optional<std::string>& value) {
    golden_mix(value ? std::string_view(*value) : std::string_view{});
}

void golden_chart(const qimen::ChartData& data) {
    using qimen::PanType;
    golden_mix(qimen::pan_type_value(data.pan_type));
    golden_mix(data.solar_text);
    golden_mix(data.effective_solar_text);
    golden_mix(data.lunar_text);
    golden_mix(data.lunar_text_full);
    golden_mix(data.yin_yang);
    golden_mix(data.ju_number);
    golden_mix(data.is_custom_ju);
    golden_mix(data.jie_qi_text);
    golden_mix(data.moon_general);
    for (const auto& value : data.pillar_labels) golden_mix(value);
    for (const auto& value : data.pillars) golden_mix(value);
    golden_mix(data.xun_shou);
    golden_mix(data.zhi_fu);
    golden_mix(data.zhi_shi);
    golden_mix(data.ma_xing);
    golden_mix(data.kong_wang);
    golden_mix(data.pillars_text());
    golden_mix(data.to_accessible_summary());
    for (const auto& palace : data.palaces) {
        golden_mix(palace.to_accessible_name());
        golden_mix(palace.is_kong);
        golden_mix(palace.is_ma);
        golden_mix(palace.is_gate_po());
        golden_mix(static_cast<int>(palace.heaven_state));
        golden_mix(static_cast<int>(palace.earth_state));
        golden_mix_optional(palace.deity);
        golden_mix_optional(palace.heaven_stem);
        golden_mix_optional(palace.earth_stem);
        golden_mix_optional(palace.star);
        golden_mix_optional(palace.gate);
        golden_mix_optional(palace.hidden_stem);
    }
    for (const auto& value : data.outer_ring) golden_mix(value);
    for (const auto& value : data.hidden_stems) golden_mix(value);
    for (const auto& value : data.ma_markers) golden_mix(value);
    golden_mix(data.outer_ring_mode);
    if (data.chuan_ren) {
        for (const auto& value : data.chuan_ren->ring_branches) golden_mix(value);
        for (const auto& value : data.chuan_ren->ring_stems) golden_mix(value);
        for (const auto& value : data.chuan_ren->ring_generals) golden_mix(value);
        for (const auto& value : data.chuan_ren->ring_duty) golden_mix(value);
        for (const auto& value : data.chuan_ren->san_chuan_stems) golden_mix(value);
        for (const auto& value : data.chuan_ren->san_chuan_branches) golden_mix(value);
        golden_mix(data.chuan_ren->gui_ren);
        golden_mix(data.chuan_ren->yong_shen);
        golden_mix(data.chuan_ren->nian_ming);
    }
    if (data.ming_li) {
        const auto& m = *data.ming_li;
        golden_mix(m.name); golden_mix(m.gender); golden_mix(m.zodiac);
        for (const auto& value : m.ten_gods) golden_mix(value);
        for (const auto& value : m.hidden_stems) golden_mix(value);
        for (const auto& value : m.na_yin) golden_mix(value);
        for (const auto& value : m.stage) golden_mix(value);
        for (const auto& value : m.self_sit) golden_mix(value);
        for (const auto& value : m.kong) golden_mix(value);
        for (const auto& value : m.shen_sha) { golden_mix(value.first); golden_mix(value.second); }
        golden_mix(m.tai_yuan); golden_mix(m.tai_yuan_na_yin);
        golden_mix(m.ming_gong); golden_mix(m.ming_gong_na_yin);
        golden_mix(m.shen_gong); golden_mix(m.shen_gong_na_yin);
        golden_mix(m.wang_xiang); golden_mix(m.si_ling); golden_mix(m.birth_year);
        golden_mix(m.qi_yun_desc);
        for (const auto& d : m.da_yun) { golden_mix(d.start_year); golden_mix(d.gan_zhi); golden_mix(d.ten_god); }
        for (const auto& n : m.liu_nian) { golden_mix(n.year); golden_mix(n.gan_zhi); golden_mix(n.age); }
    }
    if (data.shan_xiang) {
        golden_mix(data.shan_xiang->degree); golden_mix(data.shan_xiang->year);
        golden_mix(data.shan_xiang->mountain_name); golden_mix(data.shan_xiang->huang_quan);
    }
    if (data.jin_kou) {
        const auto& j = *data.jin_kou;
        for (const auto& value : j.si_zhu) golden_mix(value);
        for (const auto& value : j.kong4) golden_mix(value);
        golden_mix(j.yue_jiang); golden_mix(j.yue_jiang_name); golden_mix(j.day_night);
        golden_mix(j.current_index); golden_mix(j.wang_wu_xing);
        for (const auto& value : j.wu_dong) golden_mix(value);
        for (const auto& value : j.san_dong) golden_mix(value);
        golden_mix(j.current().ren_yuan); golden_mix(j.current().gui_shen);
        golden_mix(j.current().jiang_shen); golden_mix(j.current().di_fen_zhi);
    }
    (void)sizeof(PanType);
}

void test_manual_examples() {
    const auto make = [](int y, int m, int d, int h, int mi) {
        qimen::ChartRequest r;
        r.year = y;
        r.month = m;
        r.day = d;
        r.hour = h;
        r.minute = mi;
        return qimen::compute_chart(r);
    };

    {
        const auto c = make(2026, 5, 23, 15, 0);
        expect(c.has_value(), "manual A computes");
        if (c) {
            expect(c->ju_label == "阳遁9局", "manual A ju");
            expect(c->xs.gz == "甲辰" && c->kw.gz == "寅卯" && c->ma.zhi == "寅",
                   "manual A xun/kong/ma");
            expect(c->zf.name == "天辅星" && c->zf.palace == 9 &&
                       c->zs.name == "杜门" && c->zs.palace == 8,
                   "manual A zhi fu/zhi shi");
            expect(c->dgg == 4 && c->sgg == 9 && c->mg == 8, "manual A dgg/sgg/mg");
            expect(c->palaces[9] && c->palaces[9]->xing == "辅" &&
                       c->palaces[9]->shen == "符",
                   "manual A palace 9");
            expect(c->palaces[2] && c->palaces[2]->di == "庚癸",
                   "manual A qian earth");
            expect(c->palaces[3] && c->palaces[3]->an_gan == "庚癸",
                   "manual A hidden stem");
            expect(c->hidden_stems[9] == "丁", "manual A hidden stems palace 9");
        }
    }
    {
        const auto c = make(2026, 7, 23, 19, 0);
        expect(c.has_value(), "manual B computes");
        if (c) {
            expect(c->ju_label == "阴遁7局", "manual B ju");
            expect(c->zf.name == "天芮星" && c->zf.palace == 3 &&
                       c->zs.name == "死门" && c->zs.palace == 3,
                   "manual B zhi fu/zhi shi");
            expect(c->dgg == 2 && c->sgg == 3 && c->mg == 3, "manual B dgg/sgg/mg");
        }
    }
    {
        const auto c = make(2026, 5, 23, 7, 30);
        expect(c.has_value(), "manual C computes");
        if (c) {
            expect(c->ju_label == "阳遁5局" && c->is_fu_all, "manual C full fu");
            expect(c->zf.name == "天英星" && c->zs.name == "景门", "manual C names");
            expect(c->dgg == 9 && c->sgg == 9 && c->mg == 9, "manual C dgg/sgg/mg");
            expect(c->palaces[1] && c->palaces[1]->an_gan == "戊" &&
                       c->palaces[2] && c->palaces[2]->an_gan == "己壬",
                   "manual C fu hidden stems");
        }
    }
    {
        const auto c = make(2026, 5, 23, 13, 0);
        expect(c.has_value(), "manual D computes");
        if (c) {
            expect(c->ju_label == "阳遁8局", "manual D ju");
            expect(c->zf.name == "天冲星" && c->zf.palace == 5 &&
                       c->zs.name == "伤门" && c->zs.palace == 6,
                   "manual D center rule");
            expect(c->dgg == 3 && c->sgg == 5 && c->mg == 6, "manual D dgg/sgg/mg");
            expect(c->palaces[2] && c->palaces[2]->shen == "符" &&
                       c->palaces[2]->xing == "冲",
                   "manual D center displayed at kun 2");
        }
    }
}

void test_other_pan_examples() {
    // 刻盘：15:10 的刻柱与定局。
    {
        qimen::ChartRequest r;
        r.year = 2026; r.month = 5; r.day = 23; r.hour = 15; r.minute = 10;
        r.pan_type = qimen::PanType::Ke;
        const auto c = qimen::compute_chart(r);
        expect(c.has_value(), "ke example computes");
        if (c) {
            expect(c->ju_label == "阳遁2局", "ke example ju");
            expect(c->si_zhu.minute && *c->si_zhu.minute == "癸丑", "ke pillar");
            expect(c->dgg == 6 && c->sgg == 7 && c->mg == 6, "ke dgg/sgg/mg");
            expect(c->zf.name == "天心星" && c->zs.name == "开门", "ke names");
        }
    }
    // 心盘：从标准 13:00 阳八局锚点反推，要求九宫与外盘干都还原。
    {
        qimen::XinPanFillInput in;
        in.is_yin = false;
        in.anchor_palace = 4;
        in.si_zhu = {"丙午", "癸巳", "丁酉", "丁未"};
        in.anchor.deity = "地";
        in.anchor.heaven_stem = "庚";
        in.anchor.earth_stem = "癸";
        in.anchor.star = "蓬";
        in.anchor.gate = "惊";
        const auto fill = qimen::compute_xinpan_fill(in);
        expect(fill.error.empty() && fill.ju_gong == 8, "xin fill ju");
        expect(fill.cells[3].deity == "地" && fill.cells[3].heaven_stem == "庚" &&
                   fill.cells[3].earth_stem == "癸" && fill.cells[3].star == "蓬" &&
                   fill.cells[3].gate == "惊",
               "xin anchor cell");
        const std::array<std::string, 9> expected = {
            "乙", "癸", "庚", "戊", "", "辛丁", "己", "丙", "壬"};
        bool an_ok = true;
        for (std::size_t i = 0; i < expected.size(); ++i) {
            if (fill.an_gan[i] != expected[i]) an_ok = false;
        }
        expect(an_ok, "xin automatic outer stems");
    }
    // 山向：0° 的 13 副盘与中心副盘。
    {
        const auto sx = qimen::compute_shanxiang(0, 2026);
        expect(sx.size() == 13, "shanxiang 13 subcharts");
        if (sx.size() == 13) {
            expect(sx[6].deg == 0 && sx[6].sx_name == "丁山癸向" &&
                       sx[6].ju_label == "阴遁7局" && sx[6].sx_shi_zhu == "丙午 己丑",
                   "shanxiang 0 degree");
        }
    }
    // 穿壬：外圈四层 + 昼夜/顺逆分开 + 单地支用神。
    {
        qimen::ChuanRenRequest r;
        r.year = 2026; r.month = 5; r.day = 23; r.hour = 15; r.minute = 0;
        const auto c = qimen::compute_chuanren(r);
        expect(c.has_value(), "chuanren example computes");
        if (c) {
            expect(c->ju_label == "阳遁9局" && c->yue_jiang.zhi == "申",
                   "chuanren base/month general");
            expect(c->tian_pan[1] && *c->tian_pan[1] == "子" &&
                       c->tian_gans[1] && *c->tian_gans[1] == "庚" &&
                       c->tian_jiangs[12] && *c->tian_jiangs[12] == "贵",
                   "chuanren three outer layers");
            expect(c->duty_by_branch[8] == "建", "chuanren duty");
            expect(c->is_fu_yin, "chuanren fuyin");
            expect(c->gui_ren.sun, "chuanren day noble flag");
        }
        r.gui_ren = "阴贵";
        const auto night_selected = qimen::compute_chuanren(r);
        if (night_selected) {
            expect(night_selected->gui_ren.zhi == "酉" &&
                       night_selected->gui_ren.pos == 10 &&
                       night_selected->gui_ren.sun,
                   "chuanren day flag independent of direction position");
            expect(night_selected->tian_jiangs[10] &&
                       *night_selected->tian_jiangs[10] == "贵" &&
                       night_selected->tian_jiangs[11] &&
                       *night_selected->tian_jiangs[11] == "后",
                   "chuanren reverse generals");
        }
        r.yong_shen = "午";
        const auto branch_only = qimen::compute_chuanren(r);
        if (branch_only) {
            expect(branch_only->tgsz[1] == "丁" && branch_only->dzsz[1] == "午",
                   "chuanren branch-only yong shen");
        }
    }
    // 贵人默认按昼夜：23:30 子时属夜，自动应取阴贵；显式阳/阴贵仍可覆盖。
    {
        qimen::ChuanRenRequest r;
        r.year = 2026; r.month = 5; r.day = 23; r.hour = 23; r.minute = 30;
        const auto auto_gui = qimen::compute_chuanren(r);
        r.gui_ren = "阴贵";
        const auto yin_gui = qimen::compute_chuanren(r);
        r.gui_ren = "阳贵";
        const auto yang_gui = qimen::compute_chuanren(r);
        expect(auto_gui && yin_gui && yang_gui, "chuanren auto gui computes");
        if (auto_gui && yin_gui && yang_gui) {
            expect(!auto_gui->gui_ren.sun, "chuanren auto night flag");
            expect(auto_gui->gui_ren.zhi == yin_gui->gui_ren.zhi,
                   "chuanren auto night uses yin noble");
            expect(auto_gui->gui_ren.zhi != yang_gui->gui_ren.zhi,
                   "chuanren auto night differs from yang noble");
        }
    }
    // 建除必须按时支起建：19:00 戌时，月支未、月将午；只有时支能令戌位为建。
    {
        qimen::ChuanRenRequest r;
        r.year = 2026; r.month = 7; r.day = 23; r.hour = 19; r.minute = 0;
        const auto c = qimen::compute_chuanren(r);
        expect(c.has_value(), "chuanren duty example computes");
        if (c) {
            expect(c->shi_zhi == 10 && c->duty_by_branch[10] == "建",
                   "chuanren duty starts at hour branch");
        }
    }
}

void test_compute_chart_pan_scope() {
    qimen::ChartRequest request;
    request.year = 2026; request.month = 5; request.day = 23;
    request.hour = 15; request.minute = 0;
    for (const auto type : {qimen::PanType::ShanXiang, qimen::PanType::ChuanRen,
                            qimen::PanType::MingLi}) {
        request.pan_type = type;
        const auto result = qimen::compute_chart(request);
        expect(!result.has_value(), "compute_chart rejects non-main pan type");
        if (!result) {
            expect(result.error().find("仅支持") != std::string::npos,
                   "compute_chart pan scope error");
        }
    }
    for (const auto type : {qimen::PanType::Shi, qimen::PanType::Ke,
                            qimen::PanType::Xin}) {
        request.pan_type = type;
        expect(qimen::compute_chart(request).has_value(),
               "compute_chart accepts main pan types");
    }
}

void test_parse_gongli_properties() {
    std::mt19937 rng(20261214U);
    const std::string valid = "2026年9月23日0时06分";

    for (int i = 0; i < 500; ++i) {
        const int y = static_cast<int>(rng() % 10000);
        const int m = 1 + static_cast<int>(rng() % 12);
        const int d = 1 + static_cast<int>(rng() % 31);
        const int h = static_cast<int>(rng() % 24);
        const int mi = static_cast<int>(rng() % 60);
        const std::string raw = std::format("{}年{}月{}日{}时{}分", y, m, d, h, mi);
        const auto parsed = qimen::parse_gongli(raw);
        const std::string expected =
            std::format("{:04}-{:02}-{:02} {:02}:{:02}:00", y, m, d, h, mi);
        expect(parsed.has_value() && *parsed == expected, "parse_gongli valid round trip");
    }

    const std::string alphabet = "0123456789年月日时分-:+ abcXYZ";
    for (int i = 0; i < 4000; ++i) {
        std::string input = valid;
        const int edits = 1 + static_cast<int>(rng() % 4);
        for (int edit = 0; edit < edits; ++edit) {
            const int op = static_cast<int>(rng() % 3);
            if (op == 0 && !input.empty()) {
                input.erase(rng() % input.size(), 1);
            } else if (op == 1) {
                input.insert(input.begin() + static_cast<std::ptrdiff_t>(rng() % (input.size() + 1)),
                             alphabet[rng() % alphabet.size()]);
            } else if (!input.empty()) {
                input[rng() % input.size()] = alphabet[rng() % alphabet.size()];
            }
        }
        const auto first = qimen::parse_gongli(input);
        const auto second = qimen::parse_gongli(input);
        expect(first.has_value() == second.has_value() && (!first || *first == *second),
               "parse_gongli deterministic under mutation");
        if (first) {
            expect(first->ends_with(":00") && first->size() >= 19,
                   "parse_gongli mutated output shape");
        }
    }

    const std::string huge(200000, '9');
    expect(!qimen::parse_gongli(huge).has_value(), "parse_gongli huge digits rejected");
    expect(!qimen::parse_gongli("").has_value(), "parse_gongli empty rejected");
    expect(!qimen::parse_gongli("2026年9月23日0时06").has_value(),
           "parse_gongli missing token rejected");
    for (int i = 0; i < 500; ++i) {
        std::string bytes;
        const std::size_t size = rng() % 64;
        bytes.reserve(size);
        for (std::size_t j = 0; j < size; ++j) {
            bytes.push_back(static_cast<char>(rng() % 256));
        }
        const auto first = qimen::parse_gongli(bytes);
        const auto second = qimen::parse_gongli(bytes);
        expect(first.has_value() == second.has_value() && (!first || *first == *second),
               "parse_gongli deterministic on random bytes");
    }
}

void test_concurrency_consistency() {
    const std::array<qimen::CivilTime, 4> times = {{
        {1900, 1, 1, 0, 0, 0},
        {2026, 9, 23, 0, 6, 0},
        {2033, 12, 22, 23, 59, 0},
        {2100, 12, 31, 23, 59, 0},
    }};
    std::vector<qimen::ChartDataOptions> cases;
    for (const auto& time : times) {
        for (const auto type : {qimen::PanType::Shi, qimen::PanType::Ke,
                                qimen::PanType::Xin, qimen::PanType::ShanXiang,
                                qimen::PanType::ChuanRen, qimen::PanType::MingLi}) {
            qimen::ChartDataOptions options;
            options.time = time;
            options.pan_type = type;
            options.degree = (time.day * 7) % 360;
            options.shanxiang_year = time.year;
            options.gender = "乾造";
            options.now_year = 2026;
            cases.push_back(options);
        }
    }

    const auto digest = [&cases]() -> std::uint64_t {
        golden_hash = 1469598103934665603ULL;
        for (const auto& options : cases) {
            qimen::ChartRequest request;
            request.year = options.time.year;
            request.month = options.time.month;
            request.day = options.time.day;
            request.hour = options.time.hour;
            request.minute = options.time.minute;
            const auto context = qimen::time::resolve_time(request);
            golden_mix(context.has_value());
            if (context) {
                golden_mix(context->gongli);
                golden_mix(context->nongli);
                golden_mix(context->year_gz);
                golden_mix(context->month_gz);
                golden_mix(context->day_gz);
                golden_mix(context->hour_gz);
                golden_mix(context->year_index);
                golden_mix(context->hour_index);
                golden_mix(context->hour_branch_index);
                golden_mix(context->lunar_year);
                golden_mix(context->lunar_month);
                golden_mix(context->lunar_day);
                golden_mix(context->is_leap);
                golden_mix(qimen::term_index_value(context->term_index));
                golden_mix(context->yue_jiang);
                golden_mix(context->yue_jiang_index);
            }
            const auto chart = qimen::create_chart_data(options);
            golden_mix(chart.has_value());
            if (chart) {
                golden_chart(*chart);
            } else {
                golden_mix(chart.error());
            }
        }
        return golden_hash;
    };

    const auto saved = golden_hash;
    const std::uint64_t baseline = digest();
    expect(digest() == baseline, "concurrency baseline is deterministic");

    const int kThreads = stress_value("QIMEN_STRESS_THREADS", 6, 64);
    const int kIterations = stress_value("QIMEN_STRESS_ITERS", 20, 100000);
    std::vector<int> mismatches(static_cast<std::size_t>(kThreads), 0);
    std::vector<int> exceptions(static_cast<std::size_t>(kThreads), 0);
    std::atomic<int> ready{0};
    std::atomic<bool> start{false};
    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&, t] {
            ready.fetch_add(1);
            while (!start.load()) std::this_thread::yield();
            try {
                for (int iteration = 0; iteration < kIterations; ++iteration) {
                    if (digest() != baseline) ++mismatches[static_cast<std::size_t>(t)];
                }
            } catch (...) {
                exceptions[static_cast<std::size_t>(t)] = 1;
            }
        });
    }
    while (ready.load() < kThreads) std::this_thread::yield();
    start.store(true);
    for (auto& thread : threads) thread.join();

    for (int t = 0; t < kThreads; ++t) {
        expect(mismatches[static_cast<std::size_t>(t)] == 0,
               "concurrent chart digest stable");
        expect(exceptions[static_cast<std::size_t>(t)] == 0,
               "concurrent chart computation does not throw");
    }
    golden_hash = saved;
}

void test_public_api_golden() {
    const std::array<qimen::CivilTime, 7> times = {{
        {1900, 1, 1, 0, 0, 0}, {1950, 6, 15, 23, 59, 0},
        {2000, 2, 29, 23, 59, 0}, {2023, 3, 22, 12, 30, 0},
        {2033, 12, 22, 0, 0, 0}, {2050, 6, 1, 12, 0, 0},
        {2100, 12, 31, 23, 59, 0},
    }};
    for (const auto& time : times) {
        qimen::ChartRequest request;
        request.year = time.year;
        request.month = time.month;
        request.day = time.day;
        request.hour = time.hour;
        request.minute = time.minute;
        const auto context = qimen::time::resolve_time(request);
        golden_mix(context.has_value());
        if (context) {
            golden_mix(context->gongli);
            golden_mix(context->nongli);
            golden_mix(context->year_gz);
            golden_mix(context->month_gz);
            golden_mix(context->day_gz);
            golden_mix(context->hour_gz);
            golden_mix(context->lunar_year);
            golden_mix(context->lunar_month);
            golden_mix(context->lunar_day);
            golden_mix(context->is_leap);
            golden_mix(qimen::term_index_value(context->term_index));
            golden_mix(context->yue_jiang);
        }
        for (const auto type : {qimen::PanType::Shi, qimen::PanType::Ke,
                                qimen::PanType::Xin, qimen::PanType::ShanXiang,
                                qimen::PanType::ChuanRen, qimen::PanType::MingLi}) {
            qimen::ChartDataOptions options;
            options.time = time;
            options.pan_type = type;
            options.degree = (time.day * 7) % 360;
            options.shanxiang_year = time.year;
            options.gender = "乾造";
            options.now_year = 2026;
            const auto chart = qimen::create_chart_data(options);
            golden_mix(chart.has_value());
            if (chart) golden_chart(*chart);
            else golden_mix(chart.error());
        }
        qimen::ChartDataOptions options;
        options.time = time;
        const auto jinkou = qimen::create_jinkou_panel(options);
        golden_mix(jinkou.has_value());
        if (jinkou) {
            golden_mix(jinkou->to_accessible_summary());
            golden_mix(jinkou->jin_kou.has_value());
        }
        const auto liu_yue = qimen::compute_liu_yue(2026);
        golden_mix(liu_yue.has_value());
        if (liu_yue) {
            for (const auto& item : *liu_yue) {
                golden_mix(item.gan); golden_mix(item.zhi); golden_mix(item.gz);
                golden_mix(item.jie); golden_mix(item.jie_y); golden_mix(item.jie_m);
                golden_mix(item.jie_d); golden_mix(item.solar_y); golden_mix(item.solar_m);
            }
        }
        const auto liu_ri = qimen::compute_liu_ri(2026, 9, "");
        golden_mix(liu_ri.has_value());
        if (liu_ri) {
            for (const auto& item : *liu_ri) {
                golden_mix(item.gan); golden_mix(item.zhi); golden_mix(item.gz);
                golden_mix(item.y); golden_mix(item.m); golden_mix(item.d);
            }
        }
        const auto liu_shi = qimen::compute_liu_shi(2026, 9, 15);
        golden_mix(liu_shi.has_value());
        if (liu_shi) {
            for (const auto& item : *liu_shi) {
                golden_mix(item.gan); golden_mix(item.zhi); golden_mix(item.gz);
                golden_mix(item.hour);
            }
        }
    }
    if (golden_hash != 1261282922915940287ULL) {
        std::cerr << "golden hash: " << golden_hash << "\n";
    }
    expect(golden_hash == 1261282922915940287ULL, "public API golden hash");
}
void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << "\n";
        ++failures;
    }
}

}  // namespace

#if QIMEN_CXX26_HAS_PACK_INDEXING
template <auto... Vs>
constexpr auto first_pack_value() {
    return Vs...[0];
}
static_assert(first_pack_value<1, 2, 3>() == 1, "pack indexing");
#endif

void test_tyme_regression() {
    const auto resolve = [](int y, int m, int d, int h, int min) {
        qimen::ChartRequest request;
        request.year = y;
        request.month = m;
        request.day = d;
        request.hour = h;
        request.minute = min;
        return qimen::time::resolve_time(request);
    };

    const auto y2000 = resolve(2000, 2, 29, 23, 59);
    expect(y2000.has_value(), "tyme 2000 resolves");
    if (y2000) {
        expect(y2000->effective.year == 2000 && y2000->effective.month == 3 &&
                   y2000->effective.day == 1 && y2000->effective.hour == 0 &&
                   y2000->effective.minute == 59,
               "tyme late-zi rollover");
        expect(y2000->year_gz == "庚辰" && y2000->month_gz == "戊寅" &&
                   y2000->day_gz == "戊午" && y2000->hour_gz == "壬子",
               "tyme 2000 pillars");
        expect(y2000->lunar_year == 2000 && y2000->lunar_month == 1 &&
                   y2000->lunar_day == 26 && !y2000->is_leap,
               "tyme 2000 lunar");
        expect(qimen::term_index_value(y2000->term_index) == 4, "tyme 2000 term");
        expect(y2000->gongli == "2000年3月1日0时59分", "tyme 2000 gongli");
        expect(y2000->nongli == "2000年正月廿六日", "tyme 2000 nongli");
    }

    const auto y2023 = resolve(2023, 3, 22, 12, 30);
    expect(y2023.has_value(), "tyme 2023 resolves");
    if (y2023) {
        expect(y2023->is_leap && y2023->lunar_month == 2 && y2023->lunar_day == 1,
               "tyme 2023 leap month");
        expect(qimen::term_index_value(y2023->term_index) == 6, "tyme 2023 term");
        expect(y2023->nongli == "2023年闰二月初一日", "tyme 2023 nongli");
        expect(qimen::time::lunar_short(y2023->effective).find("闰二月") != std::string::npos,
               "tyme lunar short");
        expect(qimen::time::lunar_full(y2023->effective).find("农历癸卯年") != std::string::npos,
               "tyme lunar full");
        const auto texts = qimen::time::lunar_texts(y2023->effective);
        expect(texts.short_text == qimen::time::lunar_short(y2023->effective),
               "tyme lunar texts short agrees");
        expect(texts.full_text == qimen::time::lunar_full(y2023->effective),
               "tyme lunar texts full agrees");
    }

    const auto y2030 = resolve(2030, 12, 31, 23, 59);
    expect(y2030.has_value(), "tyme 2030 resolves");
    if (y2030) {
        expect(y2030->effective.year == 2031 && y2030->effective.month == 1 &&
                   y2030->effective.day == 1 && y2030->effective.hour == 0,
               "tyme 2030 late-zi rollover");
        expect(y2030->lunar_year == 2030 && y2030->lunar_month == 12 &&
                   y2030->lunar_day == 8,
               "tyme 2030 lunar");
        expect(qimen::term_index_value(y2030->term_index) == 0, "tyme 2030 term");
        expect(y2030->hour_gz == "戊子", "tyme 2030 hour");
    }

    qimen::ChartRequest cr;
    cr.year = 2000; cr.month = 2; cr.day = 29; cr.hour = 23; cr.minute = 59;
    const auto chuanren = qimen::time::resolve_chuanren_time(cr);
    expect(chuanren.has_value(), "chuanren time resolves");
    if (chuanren) {
        expect(chuanren->day_stem == "戊" && chuanren->day_branch == "午",
               "chuanren day pillar");
        expect(chuanren->lunar_day == 25 && qimen::term_index_value(chuanren->term_index) == 4,
               "chuanren no late-zi rollover");
        expect(chuanren->jieqi_short == "雨水~惊蛰", "chuanren jieqi");
    }
}

void test_tyme_lunar_year_months() {
    for (const int year : {1901, 2023, 2033, 2100}) {
        const tyme::LunarYear lunar_year = tyme::LunarYear::from_year(year);
        const auto months = lunar_year.get_months();
        const int leap = lunar_year.get_leap_month();
        expect(months.size() == static_cast<std::size_t>(leap > 0 ? 13 : 12),
               "tyme lunar year month count");
        int total = 0;
        for (const auto& month : months) {
            expect(month.get_day_count() == 29 || month.get_day_count() == 30,
                   "tyme lunar month days");
            total += month.get_day_count();
        }
        expect(lunar_year.get_day_count() == total, "tyme lunar year day sum");
        expect(months.front().get_month() == 1, "tyme lunar year starts month 1");
        expect(months.back().get_month() == 12, "tyme lunar year ends month 12");
    }
}

void test_delta_t_model() {
    using tyme::util::ShouXingUtil;
    constexpr double eps = 1e-6;
    for (const double year : {2012.0, 2016.0, 2020.0, 2024.0, 2025.0, 2028.0,
                              2032.0, 2036.0, 2040.0, 2044.0, 2048.0, 2050.0}) {
        expect(std::abs(ShouXingUtil::dt_calc(year - eps) - ShouXingUtil::dt_calc(year)) < 0.01,
               "dt_calc continuous at node");
    }
    expect(std::abs(ShouXingUtil::dt_calc(2016.0) - 68.1024) < 1e-9,
           "dt_calc 2016 observed node");
    expect(std::abs(ShouXingUtil::dt_calc(2020.0) - 69.3612) < 1e-9,
           "dt_calc 2020 observed node");
    expect(std::abs(ShouXingUtil::dt_calc(2024.0) - 69.1752) < 1e-9,
           "dt_calc 2024 observed node");
    expect(std::abs(ShouXingUtil::dt_calc(2036.0) -
                    (64.0 + 36.0 * 521.0 / 3000.0 + 36.0 * 36.0 / 1250.0 +
                     36.0 * 36.0 * 36.0 * 121.0 / 30000000.0)) < 1e-9,
           "dt_calc 2036 SHM 2016 transition");
    expect(std::abs(ShouXingUtil::dt_calc(2100.0) - 93.4) < 1e-9,
           "dt_calc 2100 SHM 2016");
}

void test_nutation_2000b() {
    // 取自 ERFA eraNut00b() 的 Δψ 参考值（弧度），J2000 与 J2100。
    const auto nutation = [](double t) {
        return tyme::util::ShouXingUtil::nutation_lon2(t);
    };
    expect(std::abs(nutation(0.0) - (-0.000067542612540)) < 1e-12,
           "IAU 2000B nutation J2000");
    expect(std::abs(nutation(1.0) - 0.000015866778139) < 1e-12,
           "IAU 2000B nutation J2100");
}

void test_calendar_table_fingerprint() {
    using tyme::calendar_table::kTableFingerprint;
    using tyme::calendar_table::table_fingerprint;
    expect(table_fingerprint() == kTableFingerprint, "calendar table fingerprint");
    expect(kTableFingerprint != 0, "calendar table fingerprint nonzero");
}

int main() {
    using namespace qimen;
    using namespace qimen::utf8;

#if __cpp_lib_flat_map
    const std::flat_map<int, int> flat{{1, 10}, {2, 20}};
    expect(flat.at(2) == 20, "std::flat_map");
#endif
#if __cpp_lib_generator
    auto numbers = []() -> std::generator<int> {
        co_yield 1;
        co_yield 2;
        co_yield 3;
    };
    int generated = 0;
    for (int value : numbers()) generated += value;
    expect(generated == 6, "std::generator");
#endif
#if __cpp_lib_mdspan
    std::array<int, 6> grid{1, 2, 3, 4, 5, 6};
    std::mdspan<int, std::extents<std::size_t, 2, 3>> view(grid.data());
    expect(view[1, 2] == 6, "std::mdspan");
#endif
#if __cpp_lib_inplace_vector
    std::inplace_vector<int, 4> inplace{1, 2, 3};
    inplace.push_back(4);
    expect(inplace.size() == 4 && inplace.back() == 4, "std::inplace_vector");
#endif
#if __cpp_lib_submdspan
    std::array<int, 12> subdata{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
    std::mdspan<int, std::extents<std::size_t, 3, 4>> matrix(subdata.data());
    auto sub = std::submdspan(matrix, std::pair{0, 2}, std::full_extent);
    expect(sub.extent(0) == 2 && sub[1, 2] == 7, "std::submdspan");
#endif
#if __cpp_lib_print
    std::print("latest libraries: flat_map/generator/mdspan/print\n");
#endif

    expect(count("") == 0, "empty count");
    expect(count("abc") == 3, "ascii count");
    expect(count("甲乙丙") == 3, "CJK count");
    expect(first("甲乙") == "甲", "first CJK");
    expect(slice("甲乙丙", 1, 1) == "乙", "slice CJK");
    expect(slice("戊丁", 0, 2) == "戊丁", "slice two CJK");
    expect(first_cp("甲") == U'甲', "first_cp");
    expect(is_valid("甲乙"), "valid UTF-8");
    expect(!is_valid(std::string("\xFF", 1)), "invalid UTF-8");

    std::cout << "C++ version: " << QIMEN_CXX_VERSION
              << " pack_indexing: " << QIMEN_CXX26_HAS_PACK_INDEXING
              << " contracts: " << QIMEN_CXX26_HAS_CONTRACTS << "\n";
    expect(names::gan_index("甲") == 0, "gan 甲");
    expect(names::zhi_index("亥") == 11, "zhi 亥");
    expect(names::palace_of_branch("子") == 1, "branch 子 -> 1");
    expect(names::kPalaceToRingIndex[5] == 6, "center 5 -> ring 6");
    expect(names::kPalaceToRingIndex[2] == 6, "kun 2 -> ring 6");
    expect(names::is_gate_po("休", 9), "休门克离9");
    expect(!names::is_gate_po("休", 1), "休门落本宫不按门克宫");
    // ChangShengTable：固定表抽样。
    expect(changsheng::for_palace(4, "甲") == "衰病", "changsheng 甲巽4");
    expect(changsheng::for_palace(6, "甲") == "养长", "changsheng 甲乾6");
    expect(changsheng::for_palace(9, "癸") == "绝", "changsheng 癸离9");
    expect(changsheng::for_palace(5, "甲").empty(), "changsheng center empty");
    expect(changsheng::for_stem(4, "壬己") == "墓绝、旺衰", "changsheng Rebu two stems");
    expect(sihai::for_hidden_stem(8, "壬") == SiHai::None, "hidden 壬 in 艮8 none");
    expect(sihai::for_hidden_stem(8, "己") == SiHai::Mu, "hidden 己 in 艮8 mu");

#if defined(QIMEN_HAS_REFLECTION) && QIMEN_HAS_REFLECTION
    expect(!qimen::reflect::type_name<qimen::PanType>().empty(), "reflection type name");
    expect(qimen::reflect::enum_name(qimen::PanType::Shi) == "Shi", "reflection enum name");
    std::cout << "reflection: " << qimen::reflect::type_name<qimen::PanType>() << " / "
              << qimen::reflect::enum_name(qimen::PanType::Shi) << "\n";
#endif

    expect(qimen::content::gong_full().size() == 8, "content gong count");
    expect(qimen::content::ge_ju81().size() == 100, "content geju count");
    expect(qimen::content::shen_sha_tips().size() == 63, "content shensha count");
    expect(!qimen::content::shen_sha_nature("天乙贵人").empty(), "shensha nature");
    const auto blocks = qimen::content::format_detail("概念：测试\n\n1、标题 说明");
    expect(blocks.size() == 3, "detail blocks");
    expect(qimen::content::detail_to_plain(blocks).find("概念：测试") != std::string::npos,
           "detail roundtrip");

    {
        qimen::ChartDataOptions bad;
        bad.time = {2026, 13, 1, 0, 0, 0};
        expect(!qimen::create_chart_data(bad).has_value(), "invalid time returns error");
    }

    {
        const auto ri = qimen::compute_liu_ri(2026, 9, "丙午");
        expect(!ri.has_value(), "invalid liu-ri month returns error");
    }
    {
        const auto parsed = qimen::parse_gongli(
            "999999999999999999999999999999999999999999年1月1日0时0分");
        expect(!parsed.has_value(), "parse_gongli overflow returns nullopt");
    }
    {
        const auto parsed = qimen::parse_gongli("2026年9月23日0时06分");
        expect(parsed.has_value() && *parsed == "2026-09-23 00:06:00",
               "parse_gongli valid input");
    }
    {
        std::vector<qimen::BaziPillar> empty(4);
        expect(qimen::compute_xiaoyun(empty, "男", 3).empty(),
               "compute_xiaoyun invalid input returns empty");
    }
    {
        std::vector<qimen::BaziPillar> pillars(4);
        pillars[0].gan = "甲";
        pillars[3].gan = "丙";
        pillars[3].zhi = "子";
        const auto xiaoyun = qimen::compute_xiaoyun(pillars, "男", 3);
        expect(xiaoyun.size() == 3 && xiaoyun[0] == "丁丑" &&
                   xiaoyun[1] == "戊寅" && xiaoyun[2] == "己卯",
               "compute_xiaoyun tyme result");
    }
    {
        qimen::ChartData chart;
        qimen::XinPanCell cell;
        cell.deity = "符";
        cell.heaven_stem = "戊";
        cell.earth_stem = "己";
        cell.star = "蓬";
        cell.gate = "休";
        expect(qimen::apply_xinpan_cell(chart, 2, cell), "apply_xinpan_cell");
        expect(chart[2].heaven_stem && *chart[2].heaven_stem == "戊", "xinpan cell heaven");
        expect(chart[2].heaven_state ==
                   qimen::sihai::for_palace_stem(2, cell.heaven_text()),
               "xinpan cell sihai");
        expect(!qimen::apply_xinpan_cell(chart, 5, cell), "xinpan center rejected");
    }
    {
        qimen::ChartData chart;
        qimen::XinPanFillResult fill;
        fill.cells[0].heaven_stem = "戊";
        fill.cells[0].earth_stem = "己";
        fill.an_gan[0] = "庚";
        expect(qimen::apply_xinpan_fill(chart, fill), "apply_xinpan_fill");
        expect(chart.hidden_stems[0] == "庚", "xinpan fill hidden stem");
        fill.error = "bad";
        expect(!qimen::apply_xinpan_fill(chart, fill), "xinpan fill rejects error");
    }
    {
        qimen::BaZiRequest req;
        req.now_year = 2026;
        qimen::BaziChart empty;
        expect(qimen::compute_dayun_from_chart(empty, req).dayun.empty(),
               "compute_dayun_from_chart rejects empty chart");
    }
    {
        const auto saved = tyme::EventManager::DATA;
        tyme::EventManager::DATA.clear();
        tyme::EventManager::update_data("回归测试", "@00000000");
        const auto event = tyme::Event::from_name("回归测试");
        expect(event.has_value(), "EventManager update_data keeps name");
        if (event) expect(event->get_data() == "@00000000", "EventManager event data");
        tyme::EventManager::DATA = saved;
    }

    qimen::ChartDataOptions sx;
    sx.time = {2026, 10, 18, 14, 58, 0};
    sx.pan_type = qimen::PanType::ShanXiang;
    sx.degree = 0;
    const auto sx_result = qimen::create_chart_data(sx);
    expect(sx_result.has_value(), "shanxiang factory");
    const auto& sx_chart = *sx_result;
    expect(sx_chart.shan_xiang.has_value(), "shanxiang factory");
    expect(sx_chart.pillars.size() == 2, "shanxiang pillars");

    qimen::ChartDataOptions ke;
    ke.time = {2026, 10, 18, 14, 58, 0};
    ke.pan_type = qimen::PanType::Ke;
    const auto ke_result = qimen::create_chart_data(ke);
    expect(ke_result.has_value(), "ke factory");
    const auto& ke_chart = *ke_result;
    expect(ke_chart.pillar_count() == 5, "ke pillar count");
    if (ke_chart.pillars.size() == 5) {
        const std::string& ke_pillar = ke_chart.pillars.back();
        expect(qimen::utf8::count(ke_pillar) == 2, "ke pillar two chars");
        expect(ke_pillar.find('<') == std::string::npos, "ke pillar plain text");
        expect(ke_chart.pillar_labels.back() == "刻柱", "ke pillar label");
    }

    qimen::ChartDataOptions cr;
    cr.time = {2026, 10, 18, 14, 58, 0};
    cr.pan_type = qimen::PanType::ChuanRen;
    const auto cr_result = qimen::create_chart_data(cr);
    expect(cr_result.has_value(), "chuanren factory");
    const auto& cr_chart = *cr_result;
    expect(cr_chart.chuan_ren.has_value(), "chuanren factory");
    expect(cr_chart.outer_ring_mode == "十二位", "chuanren ring");

    qimen::ChartDataOptions ml;
    ml.time = {1986, 12, 11, 14, 0, 0};
    ml.pan_type = qimen::PanType::MingLi;
    ml.gender = "乾造";
    const auto ml_result = qimen::create_chart_data(ml);
    expect(ml_result.has_value(), "mingli factory");
    const auto& ml_chart = *ml_result;
    expect(ml_chart.ming_li.has_value(), "mingli factory");
    expect(ml_chart.ming_li && ml_chart.ming_li->da_yun.size() == 10, "mingli dayun");
    expect(names::ten_god_full("食") == "食神", "ten god abbr -> full");
    expect(names::ten_god_full("食神") == "食神", "ten god full stays full");
    expect(names::ten_god_full("未知") == "未知", "ten god unknown passthrough");
    {
        const auto view = analysis::build_mingli_view(ml_chart, 1, 0, 0, 0, 2026);
        expect(view.dayun.visual_yun == 1, "mingli view dayun select");
        expect(!view.dayun.years.empty(), "mingli view years");
        expect(view.month.has_value(), "mingli view month");
        expect(view.qi_yun_note.find('<') == std::string::npos, "mingli view note plain");
        expect(view.qi_yun_note.find("span") == std::string::npos, "mingli view note no markup");
    }

    qimen::ChartDataOptions jk;
    jk.time = {2026, 10, 18, 14, 58, 0};
    const auto jk_result = qimen::create_jinkou_panel(jk);
    expect(jk_result.has_value(), "jinkou panel");
    const auto& jk_chart = *jk_result;
    expect(jk_chart.jin_kou.has_value(), "jinkou panel");

    {
        const auto holiday = tyme::LegalHoliday::from_ymd(2026, 1, 1);
        expect(holiday.has_value(), "legal holiday 2026-01-01");
        if (holiday) expect(holiday->get_name() == "元旦", "legal holiday name");
    }

    test_manual_examples();
    test_other_pan_examples();
    test_compute_chart_pan_scope();
    test_parse_gongli_properties();
    test_public_api_golden();
    test_concurrency_consistency();
    {
        qimen::ChartData data;
        data.palaces[0].palace_number = 1;
        expect(data[qimen::PalaceNumber::One].palace_number == 1,
               "strong palace accessor");
    }
    test_tyme_lunar_year_months();
    test_tyme_regression();
    test_delta_t_model();
    test_nutation_2000b();
    test_calendar_table_fingerprint();

    if (failures == 0) {
        std::cout << "qimen_unit_tests: all passed\n";
        return 0;
    }
    std::cerr << "qimen_unit_tests: " << failures << " failure(s)\n";
    return 1;
}
