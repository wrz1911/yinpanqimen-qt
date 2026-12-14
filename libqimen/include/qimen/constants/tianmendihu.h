// 阴盘奇门遁甲 · libqimen
// 外圈「天门地户」：月将加时 + 建除十二神
#pragma once

#include <array>
#include <string>
#include <string_view>

namespace qimen::tianmendihu {

struct Seat {
    std::string moon_general;  // 月将全名，如「神后子」
    std::string duty;          // 建除，如「建」
};

/// 计算外圈 12 位；下标 0–11 对应外圈位置 1–12（子=1）。
std::array<Seat, 12> compute(std::string_view shi_zhi, std::string_view yue_jiang);

/// 该外圈位置是否竖排（左右列 3/4/5、9/10/11）。
constexpr bool is_vertical(int position) {
    return position == 3 || position == 4 || position == 5 || position == 9 ||
           position == 10 || position == 11;
}

}  // namespace qimen::tianmendihu
