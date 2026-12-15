#include "raw_json.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace qimen::headless::raw {

namespace {

using json::Json;
using json::array;
using json::object;

Json opt_string(const std::optional<std::string>& value) {
    return value ? Json(*value) : Json();
}

Json strings(const std::vector<std::string>& values) {
    Json out = Json::array();
    for (const auto& value : values) out.push(value);
    return out;
}

template <std::size_t N>
Json strings(const std::array<std::string, N>& values) {
    Json out = Json::array();
    for (const auto& value : values) out.push(value);
    return out;
}

template <std::size_t N>
Json optional_strings(const std::array<std::optional<std::string>, N>& values) {
    Json out = Json::array();
    for (const auto& value : values) out.push(opt_string(value));
    return out;
}

Json to_json(const PillarResult& pillar) {
    return object({{"gan_zhi", pillar.gan_zhi}});
}

Json to_json(const SiZhuResult& pillars) {
    return object({
        {"year", to_json(pillars.year)},
        {"month", to_json(pillars.month)},
        {"day", to_json(pillars.day)},
        {"hour", to_json(pillars.hour)},
        {"minute", opt_string(pillars.minute)},
    });
}

Json to_json(const LocatedResult& located) {
    return object({
        {"name", located.name},
        {"short_name", located.short_name},
        {"palace", located.palace},
    });
}

Json to_json(const MaResult& ma) {
    return object({
        {"zhi", ma.zhi},
        {"palace", ma.palace},
        {"position_id", ma.position_id},
    });
}

Json to_json(const GzResult& gz) {
    return object({{"gz", gz.gz}});
}

Json to_json(const PalaceResult& palace) {
    return object({
        {"shen", palace.shen},
        {"tian", palace.tian},
        {"di", palace.di},
        {"xing", palace.xing},
        {"men", palace.men},
        {"an_gan", palace.an_gan},
        {"kong", palace.kong},
        {"ma", palace.ma},
        {"tx", palace.tx},
        {"tm", palace.tm},
        {"dx", palace.dx},
        {"dm", palace.dm},
        {"mp", palace.mp},
    });
}

Json to_json(const BaziHideStem& hidden) {
    return object({
        {"gan", hidden.gan},
        {"shen", hidden.shen},
    });
}

Json to_json(const BaziPillar& pillar) {
    Json cang = Json::array();
    for (const auto& item : pillar.cang) cang.push(to_json(item));
    return object({
        {"gz", pillar.gz},
        {"gan", pillar.gan},
        {"zhi", pillar.zhi},
        {"shi_shen", pillar.shi_shen},
        {"cang", std::move(cang)},
        {"na_yin", pillar.na_yin},
        {"di_shi", pillar.di_shi},
        {"zi_zuo", pillar.zi_zuo},
        {"kong", pillar.kong},
        {"sha", strings(pillar.sha)},
    });
}

Json to_json(const BaziJiaoYun& jiao_yun) {
    return object({
        {"y", jiao_yun.y},
        {"m", jiao_yun.m},
        {"d", jiao_yun.d},
        {"year", jiao_yun.year},
        {"gan", jiao_yun.gan},
        {"month", jiao_yun.month},
        {"day", jiao_yun.day},
    });
}

Json to_json(const BaziDaYunStep& step) {
    return object({
        {"gz", step.gz},
        {"gan", step.gan},
        {"zhi", step.zhi},
        {"year", step.year},
        {"si_shen", step.si_shen},
        {"liu_nian", strings(step.liu_nian)},
    });
}

Json to_json(const BaziLiuNian& year) {
    return object({
        {"year", year.year},
        {"gz", year.gz},
        {"age", year.age},
        {"gan", year.gan},
        {"zhi", year.zhi},
        {"si_shen", year.si_shen},
    });
}

Json bazi_chart_json(const BaziChart& chart) {
    Json pillars = Json::array();
    for (const auto& pillar : chart.pillars) pillars.push(to_json(pillar));
    Json da_yun = Json::array();
    for (const auto& step : chart.da_yun) da_yun.push(to_json(step));
    Json cur_fortune = Json::array();
    for (const auto& year : chart.cur_fortune) cur_fortune.push(to_json(year));
    return object({
        {"name", chart.name},
        {"gender", chart.gender},
        {"zodiac", chart.zodiac},
        {"sy", chart.sy},
        {"sm", chart.sm},
        {"sd", chart.sd},
        {"sh", chart.sh},
        {"smin", chart.smin},
        {"date_text", chart.date_text},
        {"jie_qi", chart.jie_qi},
        {"pillars", std::move(pillars)},
        {"zao", chart.zao},
        {"tai_yuan", chart.tai_yuan},
        {"tai_yuan_na_yin", chart.tai_yuan_na_yin},
        {"ming_gong", chart.ming_gong},
        {"ming_gong_na_yin", chart.ming_gong_na_yin},
        {"shen_gong", chart.shen_gong},
        {"shen_gong_na_yin", chart.shen_gong_na_yin},
        {"wang_xiang", chart.wang_xiang},
        {"si_ling", chart.si_ling},
        {"birth_gz_year", chart.birth_gz_year},
        {"jiao_yun", to_json(chart.jiao_yun)},
        {"da_yun", std::move(da_yun)},
        {"cur_yun", chart.cur_yun},
        {"cur_fortune", std::move(cur_fortune)},
        {"shun", chart.shun},
        {"qi_yun_year", chart.qi_yun_year},
    });
}

Json to_json(const BaZiDaYunPillar& pillar) {
    return object({
        {"gz", pillar.gz},
        {"g", pillar.g},
        {"z", pillar.z},
        {"g_idx", pillar.g_idx},
        {"z_idx", pillar.z_idx},
    });
}

Json to_json(const BaZiDaYunEntry& entry) {
    return object({
        {"gz", entry.gz},
        {"g", entry.g},
        {"z", entry.z},
        {"age", entry.age},
        {"year", entry.year},
    });
}

Json to_json(const BaZiLiuNianEntry& entry) {
    return object({
        {"year", entry.year},
        {"gz", entry.gz},
        {"g", entry.g},
        {"z", entry.z},
    });
}

Json bazi_dayun_json(const BaZiDaYunResult& result) {
    Json bz = Json::array();
    for (const auto& pillar : result.bz) bz.push(to_json(pillar));
    Json dayun = Json::array();
    for (const auto& entry : result.dayun) dayun.push(to_json(entry));
    Json liu_nian = Json::array();
    for (const auto& entry : result.liu_nian) liu_nian.push(to_json(entry));
    return object({
        {"bz", std::move(bz)},
        {"shun", result.shun},
        {"nayin", strings(result.nayin)},
        {"cang_gan", strings(result.cang_gan)},
        {"shi_shen", strings(result.shi_shen)},
        {"cg_ss", strings(result.cg_ss)},
        {"di_shi", strings(result.di_shi)},
        {"zi_zuo", strings(result.zi_zuo)},
        {"xun_kong", strings(result.xun_kong)},
        {"qi_yun_sui", result.qi_yun_sui},
        {"qi_yun_month", result.qi_yun_month},
        {"qi_yun_day", result.qi_yun_day},
        {"qi_yun_year", result.qi_yun_year},
        {"dayun", std::move(dayun)},
        {"dayun_ss", strings(result.dayun_ss)},
        {"liu_nian", std::move(liu_nian)},
        {"cur_dy", result.cur_dy},
        {"cur_year", result.cur_year},
        {"qi_yun_desc", result.qi_yun_desc},
    });
}

}  // namespace

Json to_json(const CivilTime& time) {
    return object({
        {"year", time.year},
        {"month", time.month},
        {"day", time.day},
        {"hour", time.hour},
        {"minute", time.minute},
        {"second", time.second},
    });
}

Json to_json(const ChartRequest& request) {
    return object({
        {"year", request.year},
        {"month", request.month},
        {"day", request.day},
        {"hour", request.hour},
        {"minute", request.minute},
        {"pan_type", std::string(pan_type_display_name(request.pan_type))},
        {"pan_type_id", pan_type_value(request.pan_type)},
        {"custom_ju", request.custom_ju},
        {"custom_ju_yinyang", opt_string(request.custom_ju_yinyang)},
    });
}

Json to_json(const time::SolarContext& context) {
    return object({
        {"effective", to_json(context.effective)},
        {"gongli", context.gongli},
        {"nongli", context.nongli},
        {"year_gz", context.year_gz},
        {"month_gz", context.month_gz},
        {"day_gz", context.day_gz},
        {"hour_gz", context.hour_gz},
        {"year_index", context.year_index},
        {"hour_index", context.hour_index},
        {"hour_branch_index", context.hour_branch_index},
        {"lunar_year", context.lunar_year},
        {"lunar_month", context.lunar_month},
        {"lunar_day", context.lunar_day},
        {"is_leap", context.is_leap},
        {"term_index", term_index_value(context.term_index)},
        {"is_yin", context.is_yin},
        {"yue_jiang", context.yue_jiang},
        {"yue_jiang_index", context.yue_jiang_index},
    });
}

Json to_json(const time::ChuanRenContext& context) {
    return object({
        {"effective", to_json(context.effective)},
        {"gongli", context.gongli},
        {"nongli", context.nongli},
        {"year_gz", context.year_gz},
        {"month_gz", context.month_gz},
        {"day_gz", context.day_gz},
        {"hour_gz", context.hour_gz},
        {"day_stem", context.day_stem},
        {"day_branch", context.day_branch},
        {"jieqi_short", context.jieqi_short},
        {"year_index", context.year_index},
        {"hour_index", context.hour_index},
        {"day_stem_index", context.day_stem_index},
        {"day_branch_index", context.day_branch_index},
        {"hour_branch_index", context.hour_branch_index},
        {"lunar_year", context.lunar_year},
        {"lunar_month", context.lunar_month},
        {"lunar_day", context.lunar_day},
        {"is_leap", context.is_leap},
        {"term_index", term_index_value(context.term_index)},
    });
}

Json to_json(const ChartResult& result) {
    Json palaces = Json::array();
    for (const auto& palace : result.palaces) {
        palaces.push(palace ? to_json(*palace) : Json());
    }
    return object({
        {"gongli", result.gongli},
        {"nongli", result.nongli},
        {"yin_yang", result.yin_yang},
        {"ju_num", result.ju_num},
        {"ju_label", result.ju_label},
        {"jieqi", result.jieqi},
        {"yue_jiang", result.yue_jiang},
        {"si_zhu", to_json(result.si_zhu)},
        {"xs", to_json(result.xs)},
        {"kw", to_json(result.kw)},
        {"ma", to_json(result.ma)},
        {"zf", to_json(result.zf)},
        {"zs", to_json(result.zs)},
        {"dgg", result.dgg},
        {"sgg", result.sgg},
        {"mg", result.mg},
        {"hidden_stems", strings(result.hidden_stems)},
        {"tian_men", strings(result.tian_men)},
        {"di_hu", strings(result.di_hu)},
        {"palaces", std::move(palaces)},
        {"is_fu_all", result.is_fu_all},
        {"is_y", result.is_y},
    });
}

Json to_json(const ChuanRenRequest& request) {
    return object({
        {"year", request.year},
        {"month", request.month},
        {"day", request.day},
        {"hour", request.hour},
        {"minute", request.minute},
        {"shi_ke", request.shi_ke},
        {"zi_ju", request.zi_ju},
        {"yong_shen", opt_string(request.yong_shen)},
        {"gui_ren", request.gui_ren},
        {"nian_ming", opt_string(request.nian_ming)},
    });
}

Json to_json(const MoonGeneralInfo& info) {
    return object({
        {"idx", info.idx},
        {"name", info.name},
        {"zhi", info.zhi},
    });
}

Json to_json(const NobleInfo& info) {
    return object({
        {"zhi", info.zhi},
        {"pos", info.pos},
        {"sun", info.sun},
    });
}

Json to_json(const ChuanRenCustomJu& ju) {
    return object({
        {"yin_yang", ju.yin_yang},
        {"number", ju.number},
    });
}

Json to_json(const ShiYunMing& value) {
    return object({
        {"shi", value.shi},
        {"yun", value.yun},
        {"ming", value.ming},
    });
}

Json to_json(const ChuanRenResult& result) {
    return object({
        {"gongli", result.gongli},
        {"nongli", result.nongli},
        {"sizhu", result.sizhu},
        {"jieqi", result.jieqi},
        {"ju_label", result.ju_label},
        {"zhi_fu", result.zhi_fu},
        {"zhi_shi", result.zhi_shi},
        {"xun_shou", result.xun_shou},
        {"kong_wang", result.kong_wang},
        {"ma_xing", result.ma_xing},
        {"ri_gz", result.ri_gz},
        {"yue_jiang", to_json(result.yue_jiang)},
        {"tian_pan", optional_strings(result.tian_pan)},
        {"tian_gans", optional_strings(result.tian_gans)},
        {"gui_ren", to_json(result.gui_ren)},
        {"tian_jiangs", optional_strings(result.tian_jiangs)},
        {"duty_by_branch", strings(result.duty_by_branch)},
        {"shi_zhi", result.shi_zhi},
        {"shi_zhi_name", result.shi_zhi_name},
        {"shi_ke", result.shi_ke},
        {"ke_gz_str", result.ke_gz_str},
        {"tgsz", strings(result.tgsz)},
        {"dzsz", strings(result.dzsz)},
        {"is_fu_yin", result.is_fu_yin},
        {"shi_yun_ming", to_json(result.shi_yun_ming)},
        {"custom_ju", result.custom_ju ? to_json(*result.custom_ju) : Json()},
    });
}

Json to_json(const MingLiRequest& request) {
    return object({
        {"year", request.year},
        {"month", request.month},
        {"day", request.day},
        {"hour", request.hour},
        {"minute", request.minute},
        {"gender", request.gender},
        {"name", request.name},
        {"now_year", request.now_year},
    });
}

Json to_json(const MingLiResult& result) {
    return object({
        {"qr", result.qr ? to_json(*result.qr) : Json()},
        {"bz", result.bz ? bazi_dayun_json(*result.bz) : Json()},
        {"bz_full", result.bz_full ? bazi_chart_json(*result.bz_full) : Json()},
        {"si_zhu", strings(result.si_zhu)},
        {"gender", result.gender},
        {"sheng_xiao", result.sheng_xiao},
        {"name", result.name},
        {"kong", strings(result.kong)},
        {"yue_jiang", result.yue_jiang},
        {"ju_label", result.ju_label},
        {"ring_kind", result.ring_kind},
        {"yun_idx", result.yun_idx},
    });
}

Json to_json(const BaZiRequest& request) {
    return object({
        {"year", request.year},
        {"month", request.month},
        {"day", request.day},
        {"hour", request.hour},
        {"minute", request.minute},
        {"gender", request.gender},
        {"name", request.name},
        {"now_year", request.now_year},
    });
}

Json to_json(const BaziChart& chart) {
    return bazi_chart_json(chart);
}

Json to_json(const BaZiDaYunResult& result) {
    return bazi_dayun_json(result);
}

Json to_json(const ShanXiangPalace& palace) {
    return object({
        {"shen", palace.shen},
        {"tian", palace.tian},
        {"di", palace.di},
        {"xing", palace.xing},
        {"men", palace.men},
        {"an_gan", palace.an_gan},
        {"is_men_po", palace.is_men_po},
    });
}

Json to_json(const ShanXiangExpect& expect) {
    return object({
        {"shen", expect.shen},
        {"tian", expect.tian},
        {"di", expect.di},
        {"xing", expect.xing},
        {"men", expect.men},
    });
}

Json to_json(const ShanXiangItem& item) {
    Json palaces = Json::array();
    for (const auto& palace : item.palaces) palaces.push(to_json(palace));
    Json kong = Json::array();
    for (const bool value : item.kong_palaces) kong.push(value);
    Json expectations = Json::array();
    for (const auto& expectation : item.expectations) {
        expectations.push(to_json(expectation));
    }
    return object({
        {"deg", item.deg},
        {"deg_start", item.deg_start},
        {"deg_end", item.deg_end},
        {"sx_name", item.sx_name},
        {"sx_year_gan", item.sx_year_gan},
        {"sx_year_zhi", item.sx_year_zhi},
        {"sx_shi_zhu", item.sx_shi_zhu},
        {"sx_shi_zhu_parts", strings(item.sx_shi_zhu_parts)},
        {"ju_label", item.ju_label},
        {"xun_shou_gz", item.xun_shou_gz},
        {"kong_wang_str", item.kong_wang_str},
        {"ma_str", item.ma_str},
        {"ma_gong", item.ma_gong},
        {"ma_pos_id", item.ma_pos_id},
        {"zhi_fu", item.zhi_fu},
        {"zhi_shi", item.zhi_shi},
        {"sx_hq", item.sx_hq},
        {"palaces", std::move(palaces)},
        {"kong_palaces", std::move(kong)},
        {"expectations", std::move(expectations)},
    });
}

Json to_json(const XinPanCell& cell) {
    return object({
        {"deity", cell.deity},
        {"heaven_stem", cell.heaven_stem},
        {"heaven_stem2", cell.heaven_stem2},
        {"earth_stem", cell.earth_stem},
        {"earth_stem2", cell.earth_stem2},
        {"star", cell.star},
        {"gate", cell.gate},
    });
}

Json to_json(const XinPanFillInput& input) {
    return object({
        {"anchor_palace", input.anchor_palace},
        {"is_yin", input.is_yin},
        {"si_zhu", strings(input.si_zhu)},
        {"anchor", to_json(input.anchor)},
    });
}

Json to_json(const XinPanFillResult& result) {
    Json cells = Json::array();
    for (const auto& cell : result.cells) cells.push(to_json(cell));
    return object({
        {"ju_gong", result.ju_gong},
        {"cells", std::move(cells)},
        {"an_gan", strings(result.an_gan)},
        {"error", result.error},
    });
}

}  // namespace qimen::headless::raw
