// 阴盘奇门遁甲 · libqimen
// 四害判定（界面口径：SiHaiTable）
#pragma once

#include <string_view>

#include "qimen/types.h"

namespace qimen::sihai {

/// 天盘干 / 地盘干：击刑 = XING_G 或 XM_G；入墓 = MU_RULES 或 XM_G。
SiHai for_palace_stem(int palace, std::string_view stem) noexcept;

/// 暗干：只查 XING_G 与 MU_RULES，**不含 XM_G**（固定口径）。
SiHai for_hidden_stem(int palace, std::string_view stem) noexcept;

}  // namespace qimen::sihai
