// 阴盘奇门遁甲 · libqimen
// 穿壬：奇门九宫 + 大六壬十二天盘/天将/三传四课
/// @file chuanren.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

// 穿壬入口。tian_pan/tian_gans/tian_jiangs 为 1–12 下标；duty_by_branch 为 0–11 地支下标。

#include <array>
#include <expected>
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

    NobleInfo gui_ren;
    std::array<std::optional<std::string>, 13> tian_jiangs;
    /// 建除十二神，按地支索引 0–11；与 tian_pan 的地支对应。
    std::array<std::string, 12> duty_by_branch{};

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

/// 计算穿壬盘。
///
/// @param request 民用时间、时家/刻家、贵神/用神等选项。
/// @return 成功返回 ChuanRenResult；时间或参数失败返回错误。
/// @note 穿壬刻意不做晚子时进位，使用专用时间桥。
std::expected<ChuanRenResult, std::string> compute_chuanren(const ChuanRenRequest& request);

}  // namespace qimen
