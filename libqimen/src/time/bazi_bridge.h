// 阴盘奇门遁甲 · libqimen
// libqimen 内部适配头：Raw* -> 公共 Bazi* 结果。
// 仅供 src/time/bazi_bridge.cpp 与 src/engine/bazi.cpp 使用。
#pragma once

#include <expected>
#include <string>
#include <vector>

namespace qimen::time {

struct RawCangStem {
    std::string gan;
    std::string shen;
};

struct RawBaziPillar {
    std::string gz;
    std::string gan;
    std::string zhi;
    std::string shi_shen;
    std::vector<RawCangStem> cang;
    std::string na_yin;
    std::string di_shi;
    std::string zi_zuo;
    std::string kong;
};

struct RawJiaoYun {
    int y = 0;
    int m = 0;
    int d = 0;
    int year = 0;
    std::string gan;
    int month = 0;
    int day = 0;
};

struct RawDaYunStep {
    std::string gz;
    std::string gan;
    std::string zhi;
    int year = 0;
    std::string si_shen;
    std::vector<std::string> liu_nian;
};

struct RawLiuNian {
    int year = 0;
    std::string gz;
    int age = 0;
    std::string gan;
    std::string zhi;
    std::string si_shen;
};

struct RawBaziChart {
    std::string name;
    std::string gender;
    std::string zodiac;
    int sy = 0, sm = 1, sd = 1, sh = 0, smin = 0;
    std::string date_text;
    std::string jie_qi;
    std::vector<RawBaziPillar> pillars;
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
    RawJiaoYun jiao_yun;
    std::vector<RawDaYunStep> da_yun;
    int cur_yun = 0;
    std::vector<RawLiuNian> cur_fortune;
    std::string shun;
    int qi_yun_year = 0;
};

std::expected<RawBaziChart, std::string> compute_bazi_raw(int year, int month, int day, int hour,
                                                          int minute, const std::string& gender,
                                                          const std::string& name, int now_year);

struct RawLiuYueItem {
    std::string gan;
    std::string zhi;
    std::string gz;
    std::string jie;
    int jie_y = 0;
    int jie_m = 0;
    int jie_d = 0;
    int solar_y = 0;
    int solar_m = 0;
};

struct RawLiuRiItem {
    std::string gan;
    std::string zhi;
    std::string gz;
    int y = 0;
    int m = 0;
    int d = 0;
};

struct RawLiuShiItem {
    std::string gan;
    std::string zhi;
    std::string gz;
    int hour = 0;
};

std::expected<std::vector<RawLiuYueItem>, std::string> compute_liu_yue(int year);
std::expected<std::vector<RawLiuRiItem>, std::string> compute_liu_ri(int year, int month,
                                                                     const std::string& month_gz);
std::expected<std::vector<RawLiuShiItem>, std::string> compute_liu_shi(int year, int month, int day);
std::vector<std::string> compute_xiaoyun(std::string_view year_gan, std::string_view hour_gan,
                                         std::string_view hour_zhi, std::string_view gender,
                                         int count);

}  // namespace qimen::time
