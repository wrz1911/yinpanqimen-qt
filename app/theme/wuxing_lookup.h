// 阴盘奇门遁甲 · Qt Widgets 应用
// 文字/符号到五行的显示分类（仅用于配色，不参与排盘算法）。
#pragma once

#include <string_view>

#include "qimen/types.h"

namespace app::wuxing_lookup {

/// 单字五行（含天干地支本气及八神/天将/建除固定配色）。
qimen::WuXing of(char32_t ch) noexcept;
/// 字符串首字五行。
qimen::WuXing of_first(std::string_view text) noexcept;

}  // namespace app::wuxing_lookup
