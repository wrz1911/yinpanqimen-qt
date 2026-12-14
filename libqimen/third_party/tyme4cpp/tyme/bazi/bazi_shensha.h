// 通用八字神煞规则与判定。
//
// 归属：tyme 通用八字库，不依赖 qimen/app。
// 说明：规则由奇门项目的八字神煞表迁入；金口诀课体神煞不在本模块。
#pragma once

#include <array>
#include <functional>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace tyme::bazi::shensha {

/// 判定输入的一柱；只需神煞查法用到的四个字段。
struct Pillar {
    std::string gan;
    std::string zhi;
    std::string gz;
    std::string na_yin;
};

struct Rule {
    std::string_view name;
    std::vector<int> m;
    std::vector<int> t;
    int x = 0;
    std::map<std::string, std::string, std::less<>> d;
};

/// 规则表；只读，顺序不代表 UI。
const std::vector<Rule>& rules();
/// 输出排序用的神煞顺序。
const std::vector<std::string_view>& order();

/// 计算神煞。
/// @param pillars 四柱；可选追加第 5/6 槽（大运/流年）由 yun_gz/ln_gz 提供。
/// @param gender "男"/"女"；非男按女处理。
/// @param yun_gz 可选大运干支。
/// @param ln_gz 可选流年干支。
/// @return 6 个槽位：0–3 四柱，4 大运，5 流年。
std::array<std::vector<std::string>, 6> compute(
    std::span<const Pillar> pillars, std::string_view gender,
    std::optional<std::string_view> yun_gz = std::nullopt,
    std::optional<std::string_view> ln_gz = std::nullopt);

}  // namespace tyme::bazi::shensha
