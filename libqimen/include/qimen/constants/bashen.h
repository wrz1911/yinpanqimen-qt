// 阴盘奇门遁甲 · libqimen
// 地八神 / 人八神排布（BaShenTable）
#pragma once

#include <array>
#include <string>

namespace qimen::bashen {

/// 从 start_palace 起「符」，沿八宫环阳顺阴逆铺满八宫。
/// 返回下标 1–9 的宫位数组（下标 0 与中宫 5 为空）。
std::array<std::string, 10> lay(int start_palace, bool is_yin);

}  // namespace qimen::bashen
