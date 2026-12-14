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
    int year = 2000;  ///< 年
    int month = 1;  ///< 月
    int day = 1;  ///< 日
    int hour = 0;  ///< 时
    int minute = 0;  ///< 分
    std::string gender = "男";  ///< 性别
    std::string name;  ///< 名称
    int now_year = 2026;  ///< 当前年份
};

struct BaziHideStem {
    std::string gan;  ///< 天干
    std::string shen;  ///< 八神
};

struct BaziPillar {
    std::string gz;  ///< 干支
    std::string gan;  ///< 天干
    std::string zhi;  ///< 地支
    std::string shi_shen;  ///< 十神
    std::vector<BaziHideStem> cang;  ///< 藏干
    std::string na_yin;  ///< 纳音
    std::string di_shi;  ///< 地势
    std::string zi_zuo;  ///< 自坐
    std::string kong;  ///< 是否空亡
    std::vector<std::string> sha;  ///< 神煞
};

struct BaziJiaoYun {
    int y = 0;  ///< 年数
    int m = 0;  ///< 月数
    int d = 0;  ///< 日数
    int year = 0;  ///< 年
    std::string gan;  ///< 天干
    int month = 0;  ///< 月
    int day = 0;  ///< 日
};

struct BaziDaYunStep {
    std::string gz;  ///< 干支
    std::string gan;  ///< 天干
    std::string zhi;  ///< 地支
    int year = 0;  ///< 年
    std::string si_shen;  ///< 十神
    std::vector<std::string> liu_nian;  ///< 流年列表
};

struct BaziLiuNian {
    int year = 0;  ///< 年
    std::string gz;  ///< 干支
    int age = 0;  ///< 年龄
    std::string gan;  ///< 天干
    std::string zhi;  ///< 地支
    std::string si_shen;  ///< 十神
};

struct BaziChart {
    std::string name;  ///< 名称
    std::string gender;  ///< 性别
    std::string zodiac;  ///< 生肖
    int sy = 0;  ///< 公历出生年
    int sm = 1;  ///< 公历出生月
    int sd = 1;  ///< 公历出生日
    int sh = 0;  ///< 公历出生时
    int smin = 0;  ///< 公历出生分
    std::string date_text;  ///< 日期文本
    std::string jie_qi;  ///< 节气
    std::vector<BaziPillar> pillars;  ///< 四柱/刻柱文本
    std::string zao;  ///< 造
    std::string tai_yuan;  ///< 胎元
    std::string tai_yuan_na_yin;  ///< 胎元纳音
    std::string ming_gong;  ///< 命宫
    std::string ming_gong_na_yin;  ///< 命宫纳音
    std::string shen_gong;  ///< 身宫
    std::string shen_gong_na_yin;  ///< 身宫纳音
    std::string wang_xiang;  ///< 旺相休囚死
    std::string si_ling;  ///< 人元司令
    int birth_gz_year = 0;  ///< 出生干支年
    BaziJiaoYun jiao_yun;  ///< 交运信息
    std::vector<BaziDaYunStep> da_yun;  ///< 大运列表
    int cur_yun = 0;  ///< 当前大运
    std::vector<BaziLiuNian> cur_fortune;  ///< 当前流年
    std::string shun;  ///< 顺逆
    int qi_yun_year = 0;  ///< 起运年
};

/// 计算八字四柱、藏干、十神、纳音与大运上下文。
/// @param request 出生时间、性别、当前年份。
/// @return 成功返回 BaziChart；非法时间或参数返回错误。
std::expected<BaziChart, std::string> compute_bazi(const BaZiRequest& request);

struct BaZiDaYunPillar {
    std::string gz;  ///< 干支
    std::string g;  ///< 天干
    std::string z;  ///< 地支
    int g_idx = 0;  ///< 天干索引
    int z_idx = 0;  ///< 地支索引
};

struct BaZiDaYunEntry {
    std::string gz;  ///< 干支
    std::string g;  ///< 天干
    std::string z;  ///< 地支
    int age = 0;  ///< 年龄
    int year = 0;  ///< 年
};

struct BaZiLiuNianEntry {
    int year = 0;  ///< 年
    std::string gz;  ///< 干支
    std::string g;  ///< 天干
    std::string z;  ///< 地支
};

struct BaZiDaYunResult {
    std::vector<BaZiDaYunPillar> bz;  ///< 大运结果
    std::string shun;  ///< 顺逆
    std::vector<std::string> nayin;  ///< 纳音
    std::vector<std::string> cang_gan;  ///< 藏干
    std::vector<std::string> shi_shen;  ///< 十神
    std::vector<std::string> cg_ss;  ///< 藏干十神
    std::vector<std::string> di_shi;  ///< 地势
    std::vector<std::string> zi_zuo;  ///< 自坐
    std::vector<std::string> xun_kong;  ///< 旬空
    int qi_yun_sui = 0;  ///< 起运岁数
    int qi_yun_month = 0;  ///< 起运月数
    int qi_yun_day = 0;  ///< 起运日数
    int qi_yun_year = 0;  ///< 起运年
    std::vector<BaZiDaYunEntry> dayun;  ///< 大运视图
    std::vector<std::string> dayun_ss;  ///< 大运十神
    std::vector<BaZiLiuNianEntry> liu_nian;  ///< 流年列表
    int cur_dy = 0;  ///< 当前大运索引
    int cur_year = 0;  ///< 当前年份
    std::string qi_yun_desc;  ///< 起运描述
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
    std::string gan;  ///< 天干
    std::string zhi;  ///< 地支
    std::string gz;  ///< 干支
    std::string jie;  ///< 节气名
    int jie_y = 0;  ///< 节令年
    int jie_m = 0;  ///< 节令月
    int jie_d = 0;  ///< 节令日
    int solar_y = 0;  ///< 公历年
    int solar_m = 0;  ///< 公历月
};
struct LiuRiItem {
    std::string gan;  ///< 天干
    std::string zhi;  ///< 地支
    std::string gz;  ///< 干支
    int y = 0;  ///< 公历年
    int m = 0;  ///< 公历月
    int d = 0;  ///< 公历日
};
struct LiuShiItem {
    std::string gan;  ///< 天干
    std::string zhi;  ///< 地支
    std::string gz;  ///< 干支
    int hour = 0;  ///< 时
};

/// 流月列表；失败返回 expected 错误。
std::expected<std::vector<LiuYueItem>, std::string> compute_liu_yue(int year);
/// 流日列表；`month_gz` 非空且不匹配时返回错误，不静默返回空列表。
std::expected<std::vector<LiuRiItem>, std::string> compute_liu_ri(int year, int month,
                                                                  const std::string& month_gz);
/// 流时列表（12 个时辰）；失败返回 expected 错误。
std::expected<std::vector<LiuShiItem>, std::string> compute_liu_shi(int year, int month, int day);

}  // namespace qimen
