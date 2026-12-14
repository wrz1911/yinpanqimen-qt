// 阴盘奇门遁甲 · libqimen
// 单字五行分类（QimenNames.WX_OF / WuXingTable）
#pragma once

#include <cstdint>
#include <string_view>

#include "qimen/types.h"

namespace qimen::wuxing {

/// 四害资源后缀（Xing/Mu/XingMu/Po/Kong/Ma）。
std::string_view si_hai_resource_suffix(SiHai si_hai) noexcept;

/// 四害中文名。
std::string_view si_hai_display_name(SiHai si_hai) noexcept;

}  // namespace qimen::wuxing
