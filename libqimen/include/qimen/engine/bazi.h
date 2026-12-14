// 阴盘奇门遁甲 · libqimen
// 八字 / 大运 / 流月日时
/// @file bazi.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

// 八字/大运入口。compute_bazi 和 compute_dayun 返回 std::expected，失败不抛异常。

#include <expected>
#include <string>
#include <vector>

namespace qimen {

struct BaZiRequest {
    int year = 2000;
    int month = 1;
    int day = 1;
    int hour = 0;
    int minute = 0;
    std::string gender = "男";
    std::string name;
    int now_year = 2026;
};

struct BaziHideStem {
    std::string gan;
    std::string shen;
};

struct BaziPillar {
    std::string gz;
    std::string gan;
    std::string zhi;
    std::string shi_shen;
    std::vector<BaziHideStem> cang;
    std::string na_yin;
    std::string di_shi;
    std::string zi_zuo;
    std::string kong;
    std::vector<std::string> sha;
};

struct BaziJiaoYun {
    int y = 0;
    int m = 0;
    int d = 0;
    int year = 0;
    std::string gan;
    int month = 0;
    int day = 0;
};

struct BaziDaYunStep {
    std::string gz;
    std::string gan;
    std::string zhi;
    int year = 0;
    std::string si_shen;
    std::vector<std::string> liu_nian;
};

struct BaziLiuNian {
    int year = 0;
    std::string gz;
    int age = 0;
    std::string gan;
    std::string zhi;
    std::string si_shen;
};

struct BaziChart {
    std::string name;
    std::string gender;
    std::string zodiac;
    int sy = 0, sm = 1, sd = 1, sh = 0, smin = 0;
    std::string date_text;
    std::string jie_qi;
    std::vector<BaziPillar> pillars;
    std::string zao;
    std::string tai_yuan;
    std::string tai_yuan_na_yin;
    std::string ming_gong;
    std::string ming_gong_na_yin;
    std::string shen_gong;
    std::string shen_gong_na_yin;
    std::string wang_xiang;
    std::string si_ling;
    int birth_gz_year = 0;
    BaziJiaoYun jiao_yun;
    std::vector<BaziDaYunStep> da_yun;
    int cur_yun = 0;
    std::vector<BaziLiuNian> cur_fortune;
    std::string shun;
    int qi_yun_year = 0;
};

/// 计算八字四柱、藏干、十神、纳音与大运上下文。
/// @param request 出生时间、性别、当前年份。
/// @return 成功返回 BaziChart；非法时间或参数返回错误。
std::expected<BaziChart, std::string> compute_bazi(const BaZiRequest& request);

struct BaZiDaYunPillar {
    std::string gz, g, z;
    int g_idx = 0;
    int z_idx = 0;
};

struct BaZiDaYunEntry {
    std::string gz, g, z;
    int age = 0;
    int year = 0;
};

struct BaZiLiuNianEntry {
    int year = 0;
    std::string gz, g, z;
};

struct BaZiDaYunResult {
    std::vector<BaZiDaYunPillar> bz;
    std::string shun;
    std::vector<std::string> nayin;
    std::vector<std::string> cang_gan;
    std::vector<std::string> shi_shen;
    std::vector<std::string> cg_ss;
    std::vector<std::string> di_shi;
    std::vector<std::string> zi_zuo;
    std::vector<std::string> xun_kong;
    int qi_yun_sui = 0;
    int qi_yun_month = 0;
    int qi_yun_year = 0;
    std::vector<BaZiDaYunEntry> dayun;
    std::vector<std::string> dayun_ss;
    std::vector<BaZiLiuNianEntry> liu_nian;
    int cur_dy = 0;
    int cur_year = 0;
    std::string qi_yun_desc;
};

/// 计算大运/流年。
/// @param request 出生时间、性别、当前年份。
/// @return 成功返回大运结果；非法时间/参数返回错误。
/// @note 与 `compute_bazi` 使用同一套时间桥规则。
std::expected<BaZiDaYunResult, std::string> compute_dayun(const BaZiRequest& request);

/// 已算出 BaziChart 时复用，避免命理层重复排八字。
BaZiDaYunResult compute_dayun_from_chart(const BaziChart& chart, const BaZiRequest& request);

/// 小运：自时柱起，阳男阴女顺、阴男阳女逆，一年一位。
std::vector<std::string> compute_xiaoyun(const std::vector<BaziPillar>& pillars,
                                         const std::string& gender, int count = 10);

/// 大运/流年神煞：返回第 4 槽（大运）与第 5 槽（流年）。
std::pair<std::vector<std::string>, std::vector<std::string>> compute_yun_shensha(
    const std::vector<BaziPillar>& pillars, const std::string& gender,
    const std::string& yun_gz, const std::string& ln_gz);

struct LiuYueItem {
    std::string gan, zhi, gz, jie;
    int jie_y = 0, jie_m = 0, jie_d = 0;
    int solar_y = 0, solar_m = 0;
};
struct LiuRiItem {
    std::string gan, zhi, gz;
    int y = 0, m = 0, d = 0;
};
struct LiuShiItem {
    std::string gan, zhi, gz;
    int hour = 0;
};

/// 流月列表；失败返回 expected 错误。
std::expected<std::vector<LiuYueItem>, std::string> compute_liu_yue(int year);
/// 流日列表；`month_gz` 非空且不匹配时返回错误，不静默返回空列表。
std::expected<std::vector<LiuRiItem>, std::string> compute_liu_ri(int year, int month,
                                                                  const std::string& month_gz);
/// 流时列表（12 个时辰）；失败返回 expected 错误。
std::expected<std::vector<LiuShiItem>, std::string> compute_liu_shi(int year, int month, int day);

}  // namespace qimen
