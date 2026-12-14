// 阴盘奇门遁甲 · libqimen
// 穿壬：奇门九宫 + 大六壬十二天盘/天将/三传四课
#pragma once

#include <array>
#include <expected>
#include <map>
#include <optional>
#include <string>

namespace qimen {

struct ChuanRenRequest {
    int year = 2000;
    int month = 1;
    int day = 1;
    int hour = 0;
    int minute = 0;
    std::string shi_ke = "时家";   // 时家 / 刻家
    std::string zi_ju = "自动";    // 自动 / 阴3 / 阳5…
    std::optional<std::string> yong_shen;
    std::string gui_ren = "阳贵";  // 阳贵 / 阴贵
    std::optional<std::string> nian_ming;
};

struct MoonGeneralInfo {
    int idx = 0;
    std::string name;
    std::string zhi;
};

struct NobleInfo {
    std::string zhi;
    int pos = 0;
    bool sun = false;
};

struct ChuanRenCustomJu {
    std::string yin_yang;
    int number = 0;
};

struct ShiYunMing {
    std::string shi;
    std::string yun;
    std::string ming;
};

struct ChuanRenResult {
    std::string gongli;
    std::string nongli;
    std::string sizhu;       // 四柱
    std::string jieqi;
    std::string ju_label;
    std::string zhi_fu;
    std::string zhi_shi;
    std::string xun_shou;
    std::string kong_wang;
    std::string ma_xing;
    std::string ri_gz;
    MoonGeneralInfo yue_jiang;

    std::array<std::optional<std::string>, 13> tian_pan;   // 下标 1–12
    std::array<std::optional<std::string>, 13> tian_gans;  // 下标 1–12

    /// 以下 map 以地支为键，供 UI/外部按名称查找；新代码优先用上面的数组。
    std::map<std::string, std::string> tian_gans_map;
    NobleInfo gui_ren;
    std::array<std::optional<std::string>, 13> tian_jiangs;
    std::map<std::string, std::string> tian_jiangs_map;
    std::map<std::string, std::string> tian_jiangs_char;
    std::map<std::string, bool> kong_wang_map;
    std::map<std::string, std::string> duty_map;

    int shi_zhi = 0;
    std::string shi_zhi_name;
    std::string shi_ke;
    std::string ke_gz_str;
    std::array<std::string, 5> tgsz;  // 下标 1–4
    std::array<std::string, 5> dzsz;
    bool is_fu_yin = false;
    ShiYunMing shi_yun_ming;
    std::optional<ChuanRenCustomJu> custom_ju;
};

std::expected<ChuanRenResult, std::string> compute_chuanren(const ChuanRenRequest& request);

}  // namespace qimen
