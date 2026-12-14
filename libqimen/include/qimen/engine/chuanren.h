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
    int year = 2000;  ///< 年
    int month = 1;  ///< 月
    int day = 1;  ///< 日
    int hour = 0;  ///< 时
    int minute = 0;  ///< 分
    std::string shi_ke = "时家";   // 时家 / 刻家
    std::string zi_ju = "自动";    // 自动 / 阴3 / 阳5…
    std::optional<std::string> yong_shen;  ///< 用神：空 / 单天干 / 单地支 / 干支组合
    std::string gui_ren = "自动";  // 自动（按昼夜）/ 阳贵 / 阴贵；后两者为手动覆盖
    std::optional<std::string> nian_ming;  ///< 年命
};

struct MoonGeneralInfo {
    int idx = 0;  ///< 索引
    std::string name;  ///< 名称
    std::string zhi;  ///< 地支
};

struct NobleInfo {
    std::string zhi;  ///< 地支
    int pos = 0;  ///< 贵人所在的 1–12 地支位置
    bool sun = false;  ///< 是否昼贵（由占时决定，不是天将顺逆）
};

struct ChuanRenCustomJu {
    std::string yin_yang;  ///< 阴阳遁
    int number = 0;  ///< 局数
};

struct ShiYunMing {
    std::string shi;  ///< 时
    std::string yun;  ///< 运
    std::string ming;  ///< 命
};

struct ChuanRenResult {
    std::string gongli;  ///< 公历文本
    std::string nongli;  ///< 农历文本（历史字段：十二月月名可能为空；准确文本用 time::lunar_texts）
    std::string sizhu;       // 四柱
    std::string jieqi;  ///< 节气区间
    std::string ju_label;  ///< 局名
    std::string zhi_fu;  ///< 值符
    std::string zhi_shi;  ///< 值使
    std::string xun_shou;  ///< 旬首
    std::string kong_wang;  ///< 空亡
    std::string ma_xing;  ///< 驿马
    std::string ri_gz;  ///< 日干支
    MoonGeneralInfo yue_jiang;  ///< 月将

    std::array<std::optional<std::string>, 13> tian_pan;   // 下标 1–12
    std::array<std::optional<std::string>, 13> tian_gans;  // 下标 1–12

    NobleInfo gui_ren;  ///< 贵人
    std::array<std::optional<std::string>, 13> tian_jiangs;  ///< 十二天将
    /// 建除十二神，按地支索引 0–11；与 tian_pan 的地支对应。
    std::array<std::string, 12> duty_by_branch{};

    int shi_zhi = 0;  ///< 时支索引
    std::string shi_zhi_name;  ///< 时支名
    std::string shi_ke;  ///< 时/刻家
    std::string ke_gz_str;  ///< 刻干支
    std::array<std::string, 5> tgsz;  // 下标 1–4
    std::array<std::string, 5> dzsz;  ///< 地支十神
    bool is_fu_yin = false;  ///< 是否伏吟
    ShiYunMing shi_yun_ming;  ///< 时运命
    std::optional<ChuanRenCustomJu> custom_ju;  ///< 自选局
};

/// 计算穿壬盘。
///
/// @param request 民用时间、时家/刻家、贵神/用神等选项。
/// @return 成功返回 ChuanRenResult；时间或参数失败返回错误。
/// @note 穿壬刻意不做晚子时进位，使用专用时间桥。
std::expected<ChuanRenResult, std::string> compute_chuanren(const ChuanRenRequest& request);

}  // namespace qimen
