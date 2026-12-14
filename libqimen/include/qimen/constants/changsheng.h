// 阴盘奇门遁甲 · libqimen
// 十二长生状态表（ChangShengTable）
#pragma once

#include <string_view>

#include <string>

namespace qimen::changsheng {

/// 取某天干在指定宫位的长生状态标签（如「衰病」）；中宫或未知返回空串。
std::string_view for_palace(int palace, std::string_view stem);

/// Rebu `state()` 口径：对（可能寄宫的）两字天干逐字查表，以「、」连接。
/// 例如天盘「壬己」在巽4 → 「墓绝、旺衰」。
std::string for_stem(int palace, std::string_view stem);

}  // namespace qimen::changsheng
