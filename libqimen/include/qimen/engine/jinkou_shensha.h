// 阴盘奇门遁甲 · libqimen
// 金口诀神煞
/// @file jinkou_shensha.h
/// @brief libqimen 公共契约；详细语义见 docs/API-REFERENCE.md。
#pragma once

#include <array>
#include <string>

namespace qimen {

struct JinKouShenShaResult {
    std::array<std::string, 10> shen10;  ///< 十天干神煞
    std::array<std::string, 12> shen12;  ///< 十二地支神煞
    std::array<std::string, 5> shen_shi4;  ///< 四位神煞
    std::string si_sh;  ///< 四大空亡
};

/// 金口诀课体神煞：按四位干支与日旬计算十干/十二支/四位神煞。
JinKouShenShaResult compute_jinkou_shensha(int month_branch, int day_gz_index,
                                           const std::array<int, 5>& gan,
                                           const std::array<int, 5>& zhi,
                                           const std::array<int, 5>& kg,
                                           const std::array<int, 5>& kz,
                                           const std::string& year_gan,
                                           const std::string& month_gan,
                                           const std::string& day_gan,
                                           const std::string& hour_gan);

}  // namespace qimen
