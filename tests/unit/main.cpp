#include <cstdlib>
#include <iostream>
#include <string>

#include <array>
#include <cstddef>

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
#include "qimen/engine/chart_data_factory.h"
#include "qimen/reflect.h"
#include "qimen/utf8.h"

namespace {

int failures = 0;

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

    qimen::ChartDataOptions sx;
    sx.time = {2026, 10, 18, 14, 58, 0};
    sx.pan_type = qimen::PanType::ShanXiang;
    sx.degree = 0;
    const auto sx_chart = qimen::create_chart_data(sx);
    expect(sx_chart.shan_xiang.has_value(), "shanxiang factory");
    expect(sx_chart.pillars.size() == 2, "shanxiang pillars");

    qimen::ChartDataOptions ke;
    ke.time = {2026, 10, 18, 14, 58, 0};
    ke.pan_type = qimen::PanType::Ke;
    const auto ke_chart = qimen::create_chart_data(ke);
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
    const auto cr_chart = qimen::create_chart_data(cr);
    expect(cr_chart.chuan_ren.has_value(), "chuanren factory");
    expect(cr_chart.outer_ring_mode == "十二位", "chuanren ring");

    qimen::ChartDataOptions ml;
    ml.time = {1986, 12, 11, 14, 0, 0};
    ml.pan_type = qimen::PanType::MingLi;
    ml.gender = "乾造";
    const auto ml_chart = qimen::create_chart_data(ml);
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
    const auto jk_chart = qimen::create_jinkou_panel(jk);
    expect(jk_chart.jin_kou.has_value(), "jinkou panel");

    if (failures == 0) {
        std::cout << "qimen_unit_tests: all passed\n";
        return 0;
    }
    std::cerr << "qimen_unit_tests: " << failures << " failure(s)\n";
    return 1;
}
